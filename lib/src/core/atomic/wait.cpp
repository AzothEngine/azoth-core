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

#include "azoth/core/atomic/wait.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/discard.hpp"

#include <cerrno>
#include <climits>
#include <cstdint>

#if AZOTH_OS_APPLE
	#if (defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__) && __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ < 140400) ||                                  \
		(defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__) && __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ < 170400) ||                                \
		(defined(__ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__) && __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ < 170400) ||                                        \
		(defined(__ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__) && __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ < 100400)
		#define INTERNAL_AZOTH_ATOMIC_USE_ULOCK 1
	#else
		#define INTERNAL_AZOTH_ATOMIC_USE_ULOCK 0
	#endif

	#if INTERNAL_AZOTH_ATOMIC_USE_ULOCK
// libsystem_kernel exports that libc++ also uses on systems without os_sync.
extern "C" int __ulock_wait(std::uint32_t operation, void * addr, std::uint64_t value, std::uint32_t timeout);
extern "C" int __ulock_wake(std::uint32_t operation, void * addr, std::uint64_t wakeValue);
	#else
		#include <os/clock.h>
		#include <os/os_sync_wait_on_address.h>
	#endif
#elif AZOTH_OS_LINUX
	#include <linux/futex.h>
	#include <sys/syscall.h>
	#include <unistd.h>

	#include <ctime>
#elif AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"
#else
	#error Timed atomic waits have no implementation for this OS
#endif

namespace azo::detail_atomic
{
#if AZOTH_OS_APPLE && INTERNAL_AZOTH_ATOMIC_USE_ULOCK
	namespace
	{
		// Operation values from xnu bsd/sys/ulock.h.
		constexpr std::uint32_t CompareAndWait	 = 1;
		constexpr std::uint32_t CompareAndWait64 = 5;
		constexpr std::uint32_t WakeAll			 = 0x00000100;

		[[nodiscard]] std::uint32_t ulock_operation(const std::size_t size) AZO_NOEXCEPT
		{
			return size == 8 ? CompareAndWait64 : CompareAndWait;
		}
	} // namespace

	void wait_on_address(const void * address, const std::uint64_t expected, const std::size_t size, const std::int64_t timeoutNanoseconds) AZO_NOEXCEPT
	{
		// 0 microseconds means no timeout to __ulock_wait. The caller loops until its deadline.
		constexpr std::int64_t nanosecondsPerMicrosecond = 1'000;
		constexpr std::int64_t longestMicroseconds		 = UINT32_MAX;
		std::int64_t microseconds						 = 0;
		if (timeoutNanoseconds >= 0)
		{
			microseconds = timeoutNanoseconds / nanosecondsPerMicrosecond + (timeoutNanoseconds % nanosecondsPerMicrosecond != 0 ? 1 : 0);
			microseconds = microseconds < 1 ? 1 : (microseconds > longestMicroseconds ? longestMicroseconds : microseconds);
		}

		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): __ulock_wait takes void * but only reads the address.
		AZO_DISCARD(__ulock_wait(ulock_operation(size), const_cast<void *>(address), expected, static_cast<std::uint32_t>(microseconds)));
	}

	void wake_one(const void * address, const std::size_t size) AZO_NOEXCEPT
	{
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): __ulock_wake only uses the address as a key.
		AZO_DISCARD(__ulock_wake(ulock_operation(size), const_cast<void *>(address), 0));
	}

	void wake_all(const void * address, const std::size_t size) AZO_NOEXCEPT
	{
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): __ulock_wake only uses the address as a key.
		AZO_DISCARD(__ulock_wake(ulock_operation(size) | WakeAll, const_cast<void *>(address), 0));
	}
#elif AZOTH_OS_APPLE
	void wait_on_address(const void * address, const std::uint64_t expected, const std::size_t size, const std::int64_t timeoutNanoseconds) AZO_NOEXCEPT
	{
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): os_sync takes void * but only reads the address.
		void * const target = const_cast<void *>(address);
		if (timeoutNanoseconds < 0)
		{
			AZO_DISCARD(os_sync_wait_on_address(target, expected, size, OS_SYNC_WAIT_ON_ADDRESS_NONE));
			return;
		}

		const auto timeout = static_cast<std::uint64_t>(timeoutNanoseconds > 0 ? timeoutNanoseconds : 1);
		AZO_DISCARD(os_sync_wait_on_address_with_timeout(target, expected, size, OS_SYNC_WAIT_ON_ADDRESS_NONE, OS_CLOCK_MACH_ABSOLUTE_TIME, timeout));
	}

	void wake_one(const void * address, const std::size_t size) AZO_NOEXCEPT
	{
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): os_sync takes void * but does not write through it.
		AZO_DISCARD(os_sync_wake_by_address_any(const_cast<void *>(address), size, OS_SYNC_WAKE_BY_ADDRESS_NONE));
	}

	void wake_all(const void * address, const std::size_t size) AZO_NOEXCEPT
	{
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): os_sync takes void * but does not write through it.
		AZO_DISCARD(os_sync_wake_by_address_all(const_cast<void *>(address), size, OS_SYNC_WAKE_BY_ADDRESS_NONE));
	}
#elif AZOTH_OS_LINUX
	void wait_on_address(const void * address, const std::uint64_t expected, const std::size_t, const std::int64_t timeoutNanoseconds) AZO_NOEXCEPT
	{
		constexpr std::int64_t nanosecondsPerSecond = 1'000'000'000;
		timespec timeout{};
		timeout.tv_sec	= static_cast<time_t>(timeoutNanoseconds / nanosecondsPerSecond);
		timeout.tv_nsec = static_cast<long>(timeoutNanoseconds % nanosecondsPerSecond);
		AZO_DISCARD(
			syscall(SYS_futex, address, FUTEX_WAIT_PRIVATE, static_cast<std::uint32_t>(expected), timeoutNanoseconds < 0 ? nullptr : &timeout, nullptr, 0));
	}

	void wake_one(const void * address, const std::size_t) AZO_NOEXCEPT
	{
		AZO_DISCARD(syscall(SYS_futex, address, FUTEX_WAKE_PRIVATE, 1, nullptr, nullptr, 0));
	}

	void wake_all(const void * address, const std::size_t) AZO_NOEXCEPT
	{
		AZO_DISCARD(syscall(SYS_futex, address, FUTEX_WAKE_PRIVATE, INT_MAX, nullptr, nullptr, 0));
	}
#elif AZOTH_OS_WINDOWS
	void wait_on_address(const void * address, const std::uint64_t expected, const std::size_t size, const std::int64_t timeoutNanoseconds) AZO_NOEXCEPT
	{
		constexpr std::int64_t nanosecondsPerMillisecond = 1'000'000;
		constexpr std::int64_t longestFinite			 = INFINITE - 1;
		const std::int64_t milliseconds = timeoutNanoseconds < 0 ? INFINITE : (timeoutNanoseconds + nanosecondsPerMillisecond - 1) / nanosecondsPerMillisecond;
		const auto wait					= static_cast<DWORD>(timeoutNanoseconds < 0 || milliseconds <= longestFinite ? milliseconds : longestFinite);

		// WaitOnAddress compares the first size bytes. Little-endian Windows keeps the value there.
		std::uint64_t compare = expected;
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): WaitOnAddress takes a volatile void * but only reads it.
		AZO_DISCARD(::WaitOnAddress(const_cast<void *>(address), &compare, size, wait));
	}

	void wake_one(const void * address, const std::size_t) AZO_NOEXCEPT
	{
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): WakeByAddressSingle only uses the address as a key.
		::WakeByAddressSingle(const_cast<void *>(address));
	}

	void wake_all(const void * address, const std::size_t) AZO_NOEXCEPT
	{
		// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): WakeByAddressAll only uses the address as a key.
		::WakeByAddressAll(const_cast<void *>(address));
	}
#endif
} // namespace azo::detail_atomic
