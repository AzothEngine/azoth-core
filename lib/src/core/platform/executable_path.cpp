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

#include "azoth/core/platform/executable_path.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/array.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"

	#include <string>
#elif AZOTH_OS_APPLE
	#include <mach-o/dyld.h>

	// NOLINTNEXTLINE(misc-include-cleaner): include-cleaner credits PATH_MAX to an ignored Darwin header.
	#include <climits>
	#include <cstdint>
#elif AZOTH_OS_FREEBSD
	#include <sys/sysctl.h>
	#include <sys/types.h>

	#include <climits>
#elif AZOTH_OS_LINUX
	#include <unistd.h>

	#include <climits>
	#include <cstddef>
#endif

#if !AZOTH_OS_WINDOWS
	#include <dlfcn.h>
#endif

#if !AZOTH_OS_WINDOWS && !AZOTH_OS_APPLE
	#include <link.h>
#endif

namespace azo
{
	namespace
	{
		// Empty instead of throwing when the working directory is unavailable.
		std::filesystem::path working_directory()
		{
			std::error_code ec;

			return std::filesystem::current_path(ec);
		}
	} // namespace

	std::filesystem::path executable_path()
	{
		AZO_PROFILE_ZONE("platform::executable_path");
#if AZOTH_OS_WINDOWS
		azo::array<char, MAX_PATH> buffer{};
		DWORD const length = GetModuleFileNameA(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
		if (length > 0 && length < buffer.size())
		{
			return std::filesystem::path(buffer.data());
		}

		return working_directory();
#elif AZOTH_OS_APPLE
		// A path longer than PATH_MAX falls back to the working directory.
		azo::array<char, PATH_MAX> buffer{};
		auto size = static_cast<std::uint32_t>(buffer.size());
		if (_NSGetExecutablePath(buffer.data(), &size) == 0)
		{
			return { buffer.data() };
		}

		return working_directory();
#elif AZOTH_OS_FREEBSD
		azo::array<int, 4> mib{ CTL_KERN, KERN_PROC, KERN_PROC_PATHNAME, -1 };
		azo::array<char, PATH_MAX> buffer{};
		azo::size_t size = buffer.size();
		if (sysctl(mib.data(), static_cast<u_int>(mib.size()), buffer.data(), &size, nullptr, 0) == 0)
		{
			return std::filesystem::path(buffer.data());
		}

		return working_directory();
#elif AZOTH_OS_LINUX
		// readlink leaves the buffer unterminated.
		azo::array<char, PATH_MAX> buffer{};
		ssize_t const length = readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
		if (length != -1)
		{
			buffer[static_cast<std::size_t>(length)] = '\0';
			return std::filesystem::path(buffer.data());
		}

		return working_directory();
#else
		return working_directory();
#endif
	}

	std::filesystem::path loaded_image_path(const void * address)
	{
		AZO_PROFILE_ZONE("platform::loaded_image_path");
#if AZOTH_OS_WINDOWS
		HMODULE image = nullptr;
		if (address == nullptr ||
			GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCWSTR>(address), &image) ==
				0)
		{
			return {};
		}

		// A truncated path returns the full buffer length.
		std::wstring buffer(MAX_PATH, L'\0');
		while (buffer.size() < 65536)
		{
			DWORD const length = GetModuleFileNameW(image, buffer.data(), static_cast<DWORD>(buffer.size()));
			if (length == 0)
			{
				return {};
			}

			if (length < buffer.size())
			{
				buffer.resize(length);
				return { buffer };
			}

			buffer.resize(buffer.size() * 2);
		}

		return {};
#else
		Dl_info info{};
		if (address != nullptr && dladdr(address, &info) != 0 && info.dli_fname != nullptr)
		{
			return { info.dli_fname };
		}

		return {};
#endif
	}

	std::filesystem::path loaded_library_path(std::string_view stem)
	{
		AZO_PROFILE_ZONE("platform::loaded_library_path");
#if AZOTH_OS_WINDOWS
		std::wstring name(stem.begin(), stem.end());
		name += L".dll";
		const HMODULE image = GetModuleHandleW(name.c_str());
		if (image == nullptr)
		{
			return {};
		}

		std::wstring buffer(MAX_PATH, L'\0');
		while (buffer.size() < 65536)
		{
			DWORD const length = GetModuleFileNameW(image, buffer.data(), static_cast<DWORD>(buffer.size()));
			if (length == 0)
			{
				return {};
			}

			if (length < buffer.size())
			{
				buffer.resize(length);
				return { buffer };
			}

			buffer.resize(buffer.size() * 2);
		}

		return {};
#else
		std::string prefix = "lib";
		prefix += stem;
		prefix += '.';
	#if AZOTH_OS_APPLE
		for (std::uint32_t i = 0, count = _dyld_image_count(); i < count; ++i)
		{
			const char * name = _dyld_get_image_name(i);
			if (name != nullptr && std::filesystem::path(name).filename().string().starts_with(prefix))
			{
				return { name };
			}
		}

		return {};
	#else
		struct search
		{
			std::string_view prefix;
			std::filesystem::path found;
		} state{ .prefix = prefix };

		dl_iterate_phdr(
			[](dl_phdr_info * info, std::size_t, void * data) -> int
			{
				auto & found = *static_cast<search *>(data);
				if (info->dlpi_name == nullptr || !std::filesystem::path(info->dlpi_name).filename().string().starts_with(found.prefix))
				{
					return 0;
				}

				found.found = info->dlpi_name;
				return 1;
			},
			&state);

		return state.found;
	#endif
#endif
	}

} // namespace azo
