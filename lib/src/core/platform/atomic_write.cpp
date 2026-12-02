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

#include "azoth/core/platform/atomic_write.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/core/platform/rename_file.hpp"
#include "azoth/core/platform/sync_to_storage.hpp"
#include "azoth/core/platform/utf8_path.hpp"
#include "azoth/core/profiling.hpp"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"

	#include <algorithm>
#else
	#include <fcntl.h>
	#include <unistd.h>

	#include <cerrno>
#endif

namespace azo
{
	namespace
	{
		constexpr std::intptr_t ClosedNative = -1;

#if AZOTH_OS_WINDOWS
		[[nodiscard]] HANDLE as_handle(std::intptr_t native) AZO_NOEXCEPT
		{
			return reinterpret_cast<HANDLE>(native);
		}

		[[nodiscard]] std::error_code last_error() AZO_NOEXCEPT
		{
			return std::error_code(static_cast<int>(::GetLastError()), std::system_category());
		}
#else
		[[nodiscard]] std::error_code errno_error(int value) AZO_NOEXCEPT
		{
			return std::error_code(value, std::generic_category());
		}
#endif
	} // namespace

	atomic_file_writer::~atomic_file_writer()
	{
		discard();
	}

	std::error_code atomic_file_writer::open(const std::filesystem::path & path, [[maybe_unused]] std::filesystem::perms permissions)
	{
		AZO_PROFILE_ZONE("platform::atomic_file_writer open");
		discard();
		static std::atomic<std::uint64_t> s_Sequence{ 0 };
		const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();

		for (unsigned attempt = 0; attempt != 64; ++attempt)
		{
			std::filesystem::path temporary =
				path.parent_path() / (".azoth-" + std::to_string(stamp) + "-" + std::to_string(s_Sequence.fetch_add(1, std::memory_order_relaxed)) + ".tmp");

			#if AZOTH_OS_WINDOWS

			const HANDLE handle = ::CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (handle != INVALID_HANDLE_VALUE)
			{
				m_native = reinterpret_cast<std::intptr_t>(handle);
			}
			else
			{
				const DWORD failure = ::GetLastError();
				if (failure != ERROR_FILE_EXISTS && failure != ERROR_ALREADY_EXISTS)
				{
					return std::error_code(static_cast<int>(failure), std::system_category());
				}
			}

#else

			const int fd = ::open(temporary.c_str(),
				O_CREAT | O_WRONLY | O_EXCL | O_CLOEXEC,
				static_cast<mode_t>(std::to_underlying(permissions & std::filesystem::perms::mask)));
			if (fd >= 0)
			{
				m_native = fd;
			}
			else if (errno != EEXIST && errno != EINTR)
			{
				return errno_error(errno);
			}

#endif

			if (m_native != ClosedNative)
			{
				m_target	= path;
				m_temporary = std::move(temporary);
				return {};
			}
		}

		return std::make_error_code(std::errc::file_exists);
	}

	std::error_code atomic_file_writer::write(std::span<const std::byte> bytes)
	{
		AZO_PROFILE_ZONE("platform::atomic_file_writer write");
		AZO_PROFILE_ZONE_VALUE(bytes.size());
		if (m_native == ClosedNative)
		{
			return std::make_error_code(std::errc::bad_file_descriptor);
		}

		std::size_t offset = 0;
		while (offset < bytes.size())
		{
#if AZOTH_OS_WINDOWS
			const DWORD chunk	 = static_cast<DWORD>(std::min<std::size_t>(bytes.size() - offset, 0x4000'0000U));
			DWORD written		 = 0;
			const bool succeeded = ::WriteFile(as_handle(m_native), bytes.data() + offset, chunk, &written, nullptr) != 0;
			if (!succeeded || written == 0)
			{
				return succeeded ? std::error_code(ERROR_WRITE_FAULT, std::system_category()) : last_error();
			}

			offset += written;
#else
			const std::span<const std::byte> remaining = bytes.subspan(offset);
			const ssize_t written					   = ::write(static_cast<int>(m_native), remaining.data(), remaining.size());
			if (written <= 0)
			{
				if (written < 0 && errno == EINTR)
				{
					continue;
				}

				return errno_error(written == 0 ? EIO : errno);
			}

			offset += static_cast<std::size_t>(written);
#endif
		}

		return {};
	}

	std::error_code atomic_file_writer::commit(rename_mode mode, rename_durability durability)
	{
		AZO_PROFILE_ZONE("platform::atomic_file_writer commit");
		if (m_native == ClosedNative)
		{
			return std::make_error_code(std::errc::bad_file_descriptor);
		}

		const std::intptr_t native = std::exchange(m_native, ClosedNative);
		std::error_code error;
		if (durability == rename_durability::eDurable)
		{
			error = sync_to_storage(native);
		}

#if AZOTH_OS_WINDOWS
		if (error)
		{
			::CloseHandle(as_handle(native));
		}
		else if (::CloseHandle(as_handle(native)) == 0)
		{
			error = last_error();
		}
#else
		if (error)
		{
			close(static_cast<int>(native));
		}
		else if (close(static_cast<int>(native)) != 0)
		{
			error = errno_error(errno);
		}
#endif

		if (!error)
		{
			AZO_PROFILE_ZONE_NAMED(renameZone, "atomic write rename", true);
			error = rename_file(m_temporary, m_target, mode, durability);
		}

		if (error)
		{
			discard();
			return error;
		}

		m_temporary.clear();
		m_target.clear();

		return {};
	}

	void atomic_file_writer::discard() AZO_NOEXCEPT
	{
		if (m_native != ClosedNative)
		{
#if AZOTH_OS_WINDOWS
			CloseHandle(as_handle(m_native));
#else
			close(static_cast<int>(m_native));
#endif
			m_native = ClosedNative;
		}

		if (!m_temporary.empty())
		{
			std::error_code ignored;
			std::filesystem::remove(m_temporary, ignored);
			m_temporary.clear();
		}

		m_target.clear();
	}

	bool write_file_atomic(const std::filesystem::path & path, std::span<const std::byte> bytes)
	{
		std::error_code error;

		return write_file_atomic(path, bytes, error);
	}

	bool write_file_atomic(const std::filesystem::path & path, std::span<const std::byte> bytes, std::error_code & error)
	{
		AZO_PROFILE_ZONE("platform::write_file_atomic");
		AZO_PROFILE_ZONE_TEXT_F("%s", utf8_string(path).c_str());
		AZO_PROFILE_ZONE_VALUE(bytes.size());

		atomic_file_writer writer;
		error = writer.open(path);
		if (!error)
		{
			error = writer.write(bytes);
		}

		if (!error)
		{
			error = writer.commit();
		}

		return !error;
	}
} // namespace azo
