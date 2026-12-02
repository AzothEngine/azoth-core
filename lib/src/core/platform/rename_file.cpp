// Copyright (c) 2026 Ian Pike.
// SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
//
// Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
// not use this file except in compliance with the License. You may obtain a copy
// of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
// file at the root of the repository or package that contains this file.
//
// Unless a Commercial License covers it, copying, modifying, distributing,
// deploying, installing, or running this file, or Training an AI System on it,
// with notice of the License accepts the License as its Section 8 provides. The
// License allows noncommercial use only, requires everything built from this
// file, including trained models and their weights, to be shared under the
// License with its source, and forbids Military Use and License Washing. Text
// and data mining of this file is reserved under Section 11.5 of the License.
//
// This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
// for the terms governing it.
//
// Commercial licensing: ianpike98cs@gmail.com.

#include "azoth/core/platform/rename_file.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/platform/sync_to_storage.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/array.hpp"

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"

	#include <cstddef>
	#include <memory>
	#include <new>
#else
	#include <fcntl.h>
	#include <stdio.h>
	#include <unistd.h>

	#include <cerrno>
	#include <climits>
	#include <cstddef>
	#include <string>
#endif

namespace azo
{
	using detail_platform::rename_route;

#if AZOTH_OS_WINDOWS
	namespace
	{
		std::error_code last_error() AZO_NOEXCEPT
		{
			return { static_cast<int>(::GetLastError()), std::system_category() };
		}

		// FILE_RENAME_IGNORE_READONLY_ATTRIBUTE from ntifs.h. The Win32 headers lack it.
		constexpr DWORD RenameIgnoreReadOnly = 0x00000040;

		struct rename_info_deleter
		{
			void operator()(FILE_RENAME_INFO * info) const AZO_NOEXCEPT
			{
				::operator delete(info, std::nothrow);
			}
		};

		std::error_code rename_by_handle(const std::filesystem::path & from, const std::filesystem::path & to, bool replace, bool durable) AZO_NOEXCEPT
		{
			const DWORD length = ::GetFullPathNameW(to.c_str(), 0, nullptr, nullptr);
			if (length == 0)
			{
				return last_error();
			}

			const std::size_t bytes = sizeof(FILE_RENAME_INFO) + (std::size_t{ length } * sizeof(wchar_t));
			void * const storage	= ::operator new(bytes, std::nothrow);
			if (storage == nullptr)
			{
				return std::make_error_code(std::errc::not_enough_memory);
			}

			const std::unique_ptr<FILE_RENAME_INFO, rename_info_deleter> info(::new (storage) FILE_RENAME_INFO{});
			const DWORD written = ::GetFullPathNameW(to.c_str(), length, info->FileName, nullptr);
			if (written == 0 || written >= length)
			{
				return written == 0 ? last_error() : std::error_code(ERROR_INSUFFICIENT_BUFFER, std::system_category());
			}

			const DWORD replaceFlags = FILE_RENAME_FLAG_REPLACE_IF_EXISTS | RenameIgnoreReadOnly;
			info->Flags				 = FILE_RENAME_FLAG_POSIX_SEMANTICS | (replace ? replaceFlags : 0);
			info->FileNameLength	 = written * sizeof(wchar_t);
			const HANDLE file		 = ::CreateFileW(from.c_str(),
				DELETE,
				FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
				nullptr,
				OPEN_EXISTING,
				FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT | (durable ? FILE_FLAG_WRITE_THROUGH : 0),
				nullptr);
			if (file == INVALID_HANDLE_VALUE)
			{
				return last_error();
			}

			const BOOL renamed			= ::SetFileInformationByHandle(file, FileRenameInfoEx, info.get(), static_cast<DWORD>(bytes));
			const std::error_code error = renamed != 0 ? std::error_code{} : last_error();
			::CloseHandle(file);

			return error;
		}

		std::error_code move_file(const std::filesystem::path & from, const std::filesystem::path & to, bool replace, bool durable) AZO_NOEXCEPT
		{
			// Unlike the rename by handle MoveFileExW refuses a read only destination.
			const DWORD attributes = replace ? ::GetFileAttributesW(to.c_str()) : INVALID_FILE_ATTRIBUTES;
			const bool readOnly	   = attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY) != 0;
			if (readOnly)
			{
				::SetFileAttributesW(to.c_str(), attributes & ~static_cast<DWORD>(FILE_ATTRIBUTE_READONLY));
			}

			if (::MoveFileExW(from.c_str(), to.c_str(), (durable ? MOVEFILE_WRITE_THROUGH : 0) | (replace ? MOVEFILE_REPLACE_EXISTING : 0)) != 0)
			{
				return {};
			}

			const std::error_code error = last_error();

			if (readOnly)
			{
				::SetFileAttributesW(to.c_str(), attributes);
			}

			return error;
		}

		// FAT and exFAT refuse the extended rename class with one of these.
		bool lacks_rename_by_handle(const std::error_code & error) AZO_NOEXCEPT
		{
			return error.value() == ERROR_INVALID_PARAMETER || error.value() == ERROR_NOT_SUPPORTED || error.value() == ERROR_INVALID_FUNCTION;
		}

		bool held_by_another_handle(const std::error_code & error) AZO_NOEXCEPT
		{
			return error.value() == ERROR_SHARING_VIOLATION || error.value() == ERROR_ACCESS_DENIED;
		}

		std::error_code rename_once(
			rename_route first, const std::filesystem::path & from, const std::filesystem::path & to, bool replace, bool durable) AZO_NOEXCEPT
		{
			if (first == rename_route::eNative)
			{
				const std::error_code error = rename_by_handle(from, to, replace, durable);
				if (!lacks_rename_by_handle(error))
				{
					return error;
				}
			}

			return move_file(from, to, replace, durable);
		}
	} // namespace

	std::error_code detail_platform::rename_file_from(
		rename_route first, const std::filesystem::path & from, const std::filesystem::path & to, rename_mode mode, rename_durability durability) AZO_NOEXCEPT
	{
		const bool replace	  = mode == rename_mode::eReplace;
		const bool durable	  = durability == rename_durability::eDurable;
		AZO_PROFILE_ZONE("platform::rename_file attempts");
		std::error_code error = rename_once(first, from, to, replace, durable);
		// Scanners and editors open files without sharing delete. Wait up to 511 ms.
		for (DWORD delay = 1; held_by_another_handle(error) && delay <= 256; delay *= 2)
		{
			::Sleep(delay);
			error = rename_once(first, from, to, replace, durable);
		}

		return error;
	}
#else
	namespace
	{
		std::error_code errno_error() AZO_NOEXCEPT
		{
			return { errno, std::generic_category() };
		}

		// Best effort because the rename already happened.
		void sync_parent_directory(const std::string & path) AZO_NOEXCEPT
		{
			AZO_PROFILE_ZONE("platform::rename_file sync directory");
			azo::array<char, PATH_MAX> directory{ '.' };
			const std::size_t slash = path.find_last_of('/');
			if (slash != std::string::npos)
			{
				const std::size_t length = slash == 0 ? 1 : slash;
				if (length >= directory.size())
				{
					return;
				}

				path.copy(directory.data(), length);
			}

			const int fd = ::open(directory.data(), O_RDONLY | O_CLOEXEC);
			if (fd < 0)
			{
				return;
			}

			// A plain fsync would leave the rename in the drive cache.
			AZO_DISCARD(sync_to_storage(fd));
			::close(fd);
		}

		std::error_code rename_exclusive(const char * from, const char * to) AZO_NOEXCEPT
		{
	#if AZOTH_OS_APPLE
			if (::renamex_np(from, to, RENAME_EXCL) == 0)
			{
				return {};
			}
	#elif AZOTH_OS_LINUX && defined(RENAME_NOREPLACE)
			if (::renameat2(AT_FDCWD, from, AT_FDCWD, to, RENAME_NOREPLACE) == 0)
			{
				return {};
			}
	#else
			errno = ENOTSUP;
	#endif

			return errno_error();
		}

		bool lacks_exclusive_rename(const std::error_code & error) AZO_NOEXCEPT
		{
			return error.value() == ENOTSUP || error.value() == EINVAL || error.value() == ENOSYS;
		}

		// A hard link refuses an existing name. The destination is never seen empty.
		std::error_code link_then_unlink(const char * from, const char * to) AZO_NOEXCEPT
		{
			if (::link(from, to) != 0)
			{
				return errno_error();
			}

			if (::unlink(from) == 0)
			{
				return {};
			}

			// Undo the link so both names stay unchanged.
			const std::error_code error = errno_error();
			::unlink(to);

			return error;
		}

		// ENOTSUP is exFAT on macOS. EPERM is Linux without link support or with protected_hardlinks.
		bool lacks_hard_links(const std::error_code & error) AZO_NOEXCEPT
		{
			return error.value() == ENOTSUP || error.value() == EPERM || error.value() == EMLINK;
		}

		// O_EXCL refuses an existing name. The rename then replaces only the empty file.
		std::error_code claim_then_rename(const char * from, const char * to) AZO_NOEXCEPT
		{
			const int claim = ::open(to, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
			if (claim < 0)
			{
				return errno_error();
			}

			::close(claim);

			if (::rename(from, to) == 0)
			{
				return {};
			}

			const std::error_code error = errno_error();
			::unlink(to);

			return error;
		}

		std::error_code rename_no_replace(rename_route first, const char * from, const char * to) AZO_NOEXCEPT
		{
			if (first == rename_route::eNative)
			{
				const std::error_code error = rename_exclusive(from, to);
				if (!lacks_exclusive_rename(error))
				{
					return error;
				}
			}

			if (first != rename_route::eLastResort)
			{
				const std::error_code error = link_then_unlink(from, to);
				if (!lacks_hard_links(error))
				{
					return error;
				}
			}

			return claim_then_rename(from, to);
		}
	} // namespace

	std::error_code detail_platform::rename_file_from(
		rename_route first, const std::filesystem::path & from, const std::filesystem::path & to, rename_mode mode, rename_durability durability) AZO_NOEXCEPT
	{
		std::error_code error;
		if (mode == rename_mode::eReplace)
		{
			error = ::rename(from.c_str(), to.c_str()) == 0 ? std::error_code{} : errno_error();
		}
		else
		{
			error = rename_no_replace(first, from.c_str(), to.c_str());
		}

		if (!error && durability == rename_durability::eDurable)
		{
			sync_parent_directory(to.native());
		}

		return error;
	}
#endif

	std::error_code rename_file(
		const std::filesystem::path & from, const std::filesystem::path & to, rename_mode mode, rename_durability durability) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("platform::rename_file");
		if (AZO_PROFILE_ZONE_IS_ACTIVE)
		// ReSharper disable once CppUnreachableCode
		{
			AZO_PROFILE_ZONE_TEXT_F("%s", to.string().c_str());
		}

		return detail_platform::rename_file_from(rename_route::eNative, from, to, mode, durability);
	}
} // namespace azo
