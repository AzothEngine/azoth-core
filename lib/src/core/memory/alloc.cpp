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

#include "azoth/core/memory/alloc.hpp"

#include "azoth/core/debug/assert.hpp"
#include "azoth/core/profiling.hpp"

#include <algorithm>
#include <bit>
#include <cerrno>
#include <cstddef>
#include <cstdlib>

#ifdef _WIN32
	#define AZOTH_PLATFORM_WINDOWS 1
#else
	#define AZOTH_PLATFORM_WINDOWS 0
#endif

#if !AZOTH_PLATFORM_WINDOWS
	#define AZOTH_PLATFORM_POSIX 1
#else
	#define AZOTH_PLATFORM_POSIX 0
#endif

#if AZOTH_PLATFORM_WINDOWS
	#include <malloc.h>

	#include "azoth/core/platform/win32/windows.hpp"
#elif AZOTH_PLATFORM_POSIX
	#include <sys/mman.h>
	#include <unistd.h>
#else
	#error "Unsupported platform"
#endif

namespace azo
{

#if AZOTH_PLATFORM_WINDOWS

	void memory_guard(void * memory, std::size_t bytes)
	{
		AZO_PROFILE_ZONE("platform::memory_guard");
		AZO_PROFILE_ZONE_VALUE(bytes);
		[[maybe_unused]] DWORD oldProtect = 0;
		BOOL const ok					  = ::VirtualProtect(memory, bytes, PAGE_NOACCESS, &oldProtect);
		AZO_ENFORCE(ok != 0, "VirtualProtect PAGE_NOACCESS failed", ok, memory, bytes);
	}

	void memory_guard_release(void * memory, std::size_t bytes)
	{
		AZO_PROFILE_ZONE("platform::memory_guard_release");
		AZO_PROFILE_ZONE_VALUE(bytes);
		[[maybe_unused]] DWORD oldProtect = 0;
		BOOL const ok					  = ::VirtualProtect(memory, bytes, PAGE_READWRITE, &oldProtect);
		AZO_ENFORCE(ok != 0, "VirtualProtect PAGE_READWRITE failed", ok, memory, bytes);
	}

	std::size_t system_page_size()
	{
		SYSTEM_INFO sysInfo{};
		::GetSystemInfo(&sysInfo);

		return static_cast<std::size_t>(sysInfo.dwPageSize);
	}

	void * AlignedAlloc(std::size_t size, std::size_t alignment)
	{
		AZO_ENFORCE(std::has_single_bit(alignment), "AlignedAlloc alignment must be a power of two", alignment);

		void * ptr = _aligned_malloc(size, alignment);
		AZO_ENFORCE(ptr != nullptr, "_aligned_malloc failed", size, alignment, errno);

		return ptr;
	}

	void aligned_free(void * block)
	{
		_aligned_free(block);
	}

#elif AZOTH_PLATFORM_POSIX

	void memory_guard(void * memory, std::size_t bytes)
	{
		AZO_PROFILE_ZONE("platform::memory_guard");
		AZO_PROFILE_ZONE_VALUE(bytes);
		int const result = mprotect(memory, bytes, PROT_NONE);
		AZO_ENFORCE(result == 0, "mprotect PROT_NONE failed", result, memory, bytes, errno);
	}

	void memory_guard_release(void * memory, std::size_t bytes)
	{
		AZO_PROFILE_ZONE("platform::memory_guard_release");
		AZO_PROFILE_ZONE_VALUE(bytes);
		int const result = mprotect(memory, bytes, PROT_READ | PROT_WRITE);
		AZO_ENFORCE(result == 0, "mprotect PROT_READ|PROT_WRITE failed", result, memory, bytes, errno);
	}

	std::size_t system_page_size()
	{
		return static_cast<std::size_t>(getpagesize());
	}

	void * AlignedAlloc(std::size_t size, std::size_t alignment)
	{
		AZO_ENFORCE(std::has_single_bit(alignment), "AlignedAlloc alignment must be a power of two", alignment);
		void * ptr = nullptr;

		// posix_memalign takes a byte count independent of alignment, which must be a power-of-two multiple of sizeof(void *).
		// https://pubs.opengroup.org/onlinepubs/9799919799/functions/posix_memalign.html
		int const result = posix_memalign(&ptr, std::max(alignment, sizeof(void *)), size);
		AZO_ENFORCE(result == 0, "posix_memalign failed", result, size, alignment, ptr, errno);

		return ptr;
	}

	void aligned_free(void * block)
	{
		// NOLINTNEXTLINE(cppcoreguidelines-owning-memory,cppcoreguidelines-no-malloc): matches AlignedAlloc
		std::free(block);
	}

#else
	#error "Unsupported platform configuration"
#endif

} // namespace azo
