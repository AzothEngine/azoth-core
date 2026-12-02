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

#include "azoth/core/platform/read_file.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/vector.hpp"

#include <algorithm>

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"
#else
	#include <fcntl.h>
	#include <sys/stat.h>
	#include <unistd.h>

	#include <cerrno>
#endif

namespace azo
{
	namespace
	{
#if AZOTH_OS_WINDOWS
		struct shared_file
		{
			HANDLE handle = INVALID_HANDLE_VALUE;

			explicit shared_file(const std::filesystem::path & path) AZO_NOEXCEPT
				: handle(::CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
					  FILE_FLAG_SEQUENTIAL_SCAN, nullptr))
			{
			}

			~shared_file()
			{
				if (is_open())
				{
					::CloseHandle(handle);
				}
			}

			shared_file(const shared_file &)			 = delete;
			shared_file & operator=(const shared_file &) = delete;
			shared_file(shared_file &&)					 = delete;
			shared_file & operator=(shared_file &&)		 = delete;

			[[nodiscard]] bool is_open() const AZO_NOEXCEPT
			{
				return handle != INVALID_HANDLE_VALUE;
			}

			[[nodiscard]] std::error_code size(std::uint64_t & bytes) const AZO_NOEXCEPT
			{
				LARGE_INTEGER large{};
				if (::GetFileSizeEx(handle, &large) == 0)
				{
					return last_error();
				}

				bytes = static_cast<std::uint64_t>(large.QuadPart);

				return {};
			}

			[[nodiscard]] std::error_code read(void * into, std::size_t room, std::size_t & got) const AZO_NOEXCEPT
			{
				DWORD transferred = 0;
				if (::ReadFile(handle, into, static_cast<DWORD>((std::min)(room, std::size_t{ 0x4000'0000U })), &transferred, nullptr) == 0)
				{
					return last_error();
				}

				got = transferred;

				return {};
			}

			[[nodiscard]] static std::error_code last_error() AZO_NOEXCEPT
			{
				return { static_cast<int>(::GetLastError()), std::system_category() };
			}
		};
#else
		struct shared_file
		{
			int handle = -1;

			explicit shared_file(const std::filesystem::path & path) AZO_NOEXCEPT
			{
				do
				{
					handle = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
				} while (handle < 0 && errno == EINTR);
			}

			~shared_file()
			{
				if (is_open())
				{
					::close(handle);
				}
			}

			shared_file(const shared_file &)			 = delete;
			shared_file & operator=(const shared_file &) = delete;
			shared_file(shared_file &&)					 = delete;
			shared_file & operator=(shared_file &&)		 = delete;

			[[nodiscard]] bool is_open() const AZO_NOEXCEPT
			{
				return handle >= 0;
			}

			[[nodiscard]] std::error_code size(std::uint64_t & bytes) const AZO_NOEXCEPT
			{
				struct stat status{};
				if (::fstat(handle, &status) != 0)
				{
					return last_error();
				}

				bytes = status.st_size > 0 ? static_cast<std::uint64_t>(status.st_size) : 0;

				return {};
			}

			[[nodiscard]] std::error_code read(void * into, std::size_t room, std::size_t & got) const AZO_NOEXCEPT
			{
				ssize_t transferred = 0;
				do
				{
					transferred = ::read(handle, into, room);
				} while (transferred < 0 && errno == EINTR);

				if (transferred < 0)
				{
					return last_error();
				}

				got = static_cast<std::size_t>(transferred);

				return {};
			}

			[[nodiscard]] static std::error_code last_error() AZO_NOEXCEPT
			{
				return { errno, std::generic_category() };
			}
		};
#endif

		template <typename Buffer>
		std::error_code read_whole(const shared_file & file, Buffer & out, std::size_t limit)
		{
			AZO_PROFILE_ZONE("platform::read_file read");
			std::uint64_t expected = 0;
			if (const std::error_code error = file.size(expected))
			{
				return error;
			}

			if (expected > limit)
			{
				return std::make_error_code(std::errc::file_too_large);
			}

			out.resize(static_cast<std::size_t>(expected));
			std::size_t filled = 0;
			for (;;)
			{
				std::size_t got = 0;
				if (filled != out.size())
				{
					if (const std::error_code error = file.read(out.data() + filled, out.size() - filled, got))
					{
						return error;
					}

					if (got == 0)
					{
						break;
					}

					filled += got;
					continue;
				}

				typename Buffer::value_type past{};
				if (const std::error_code error = file.read(&past, 1, got))
				{
					return error;
				}

				if (got == 0)
				{
					break;
				}

				if (filled == limit)
				{
					return std::make_error_code(std::errc::file_too_large);
				}

				out.resize((std::min)(limit, (std::max)(std::size_t{ 4096 }, filled * 2)));
				out[filled] = past;
				++filled;
			}

			out.resize(filled);

			return {};
		}

		template <typename Buffer>
		std::error_code read_shared(const std::filesystem::path & path, Buffer & out, std::size_t limit)
		{
			AZO_PROFILE_ZONE("platform::read_file");
			if (AZO_PROFILE_ZONE_IS_ACTIVE)
			// ReSharper disable once CppUnreachableCode
			{
				AZO_PROFILE_ZONE_TEXT_F("%s", path.string().c_str());
			}

			out.clear();
			const shared_file file(path);
			if (!file.is_open())
			{
				return shared_file::last_error();
			}

			const std::error_code error = read_whole(file, out, limit);
			AZO_PROFILE_ZONE_VALUE(out.size());
			if (error)
			{
				out.clear();
			}

			return error;
		}
	} // namespace

	std::error_code read_file(const std::filesystem::path & path, std::string & out, std::size_t limit)
	{
		return read_shared(path, out, limit);
	}

	std::error_code read_file(const std::filesystem::path & path, azo::vector<std::byte> & out, std::size_t limit)
	{
		return read_shared(path, out, limit);
	}
} // namespace azo
