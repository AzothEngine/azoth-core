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

#pragma once

#include "azoth/base/attr/force_inline.hpp"
#include "azoth/base/attr/hot.hpp"
#include "azoth/base/attr/import.hpp"
#include "azoth/base/attr/safebuffers.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/platform/__detail/tsc_scale.hpp"

#include <chrono>
#include <cstdint>
#include <exception>

#ifdef _WIN32
	#include <bit>
	#include <cstddef>

union _LARGE_INTEGER;

namespace azo::detail_platform
{
	extern "C" AZO_ATTR_IMPORT int __stdcall QueryPerformanceCounter(_LARGE_INTEGER *);
}
#elifdef __APPLE__
	#include <mach/mach_time.h>
#elif defined(__linux__) || defined(__FreeBSD__)
	#include <time.h>
#endif

#ifndef AZOTH_CONFIG_TSC_CLAMP_BACKWARDS
	#define AZOTH_CONFIG_TSC_CLAMP_BACKWARDS 1
#endif

#ifndef AZOTH_CONFIG_DISABLE_HARDWARE_TSC
	#define AZOTH_CONFIG_DISABLE_HARDWARE_TSC 0
#endif

#include "__detail/tsc_config.inl"

#if AZO_DETAIL_HAS_X64_TSC && defined(_MSC_VER) && !defined(__clang__)
extern "C" void __cdecl _ReadWriteBarrier(void);
extern "C" unsigned __int64 __cdecl __rdtscp(unsigned int *);
extern "C" void __cdecl _mm_lfence(void);
	#pragma intrinsic(_ReadWriteBarrier, __rdtscp, _mm_lfence)
#endif

namespace azo
{
	namespace detail_platform
	{
		[[nodiscard]] constexpr std::chrono::nanoseconds clock_duration(std::uint64_t nanos) AZO_NOEXCEPT
		{
			using Duration = std::chrono::nanoseconds;
			constexpr auto maximum = (Duration::max)();

			return nanos > static_cast<std::uint64_t>(maximum.count()) ? maximum : Duration{ static_cast<Duration::rep>(nanos) };
		}

#if defined(_WIN32) || defined(__APPLE__)
		AZO_CORE_API extern tick_period g_MonotonicTickPeriod;
#endif

#if AZO_DETAIL_HAS_X64_TSC
		AZO_CORE_API extern tick_period g_HardwareTickPeriod;

		struct tsc_sample
		{
			std::uint64_t ticks;
			unsigned int auxiliary;
		};

		[[nodiscard]] AZO_FORCE_INLINE tsc_sample read_ordered_tsc() AZO_NOEXCEPT
		{
	#if defined(_MSC_VER) && !defined(__clang__)
			unsigned int auxiliary;
			_ReadWriteBarrier();
			const auto ticks = __rdtscp(&auxiliary);
			_mm_lfence();
			_ReadWriteBarrier();

			return {ticks, auxiliary};
	#else
			std::uint32_t low;
			std::uint32_t high;
			unsigned int auxiliary;
			__asm__ volatile("rdtscp\n\tlfence" : "=a"(low), "=d"(high), "=c"(auxiliary) : : "memory");

			return {(static_cast<std::uint64_t>(high) << 32) | low, auxiliary};
	#endif
		}

	#if AZOTH_CONFIG_TSC_CLAMP_BACKWARDS
		[[nodiscard]] constexpr std::uint64_t clamp_tsc(std::uint64_t ticks, std::uint64_t & previous) AZO_NOEXCEPT
		{
			previous = ticks < previous ? previous : ticks;

			return previous;
		}

		#if defined(_WIN32) && !defined(AZOTH_CORE_STATIC)
		[[nodiscard]] AZO_CORE_API std::uint64_t read_clamped_hardware_tsc() AZO_NOEXCEPT;
		#else
		AZO_CORE_API extern constinit thread_local std::uint64_t g_PreviousHardwareTick;
		#endif
	#endif
#endif
	}

	[[nodiscard]] AZO_ATTR_HOT AZO_FORCE_INLINE AZO_SAFEBUFFERS std::uint64_t read_monotonic_tsc() AZO_NOEXCEPT
	{
#ifdef _WIN32
		alignas(std::uint64_t) std::byte counter[sizeof(std::uint64_t)];
		detail_platform::QueryPerformanceCounter(reinterpret_cast<_LARGE_INTEGER *>(counter));

		return std::bit_cast<std::uint64_t>(counter);
#elifdef __APPLE__
		return mach_continuous_time();
#elif defined(__linux__) || defined(__FreeBSD__)
		timespec stamp;

		if (clock_gettime(CLOCK_MONOTONIC, &stamp) != 0) [[unlikely]]
		{
			std::terminate();
		}

		return static_cast<std::uint64_t>(stamp.tv_sec) * 1'000'000'000 + static_cast<std::uint64_t>(stamp.tv_nsec);
#else
		return static_cast<std::uint64_t>(
			std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
#endif
	}

	[[nodiscard]] AZO_ATTR_HOT AZO_FORCE_INLINE AZO_SAFEBUFFERS std::uint64_t read_tsc() AZO_NOEXCEPT
	{
		return read_monotonic_tsc();
	}

	[[nodiscard]] AZO_FORCE_INLINE std::uint64_t normalize_monotonic_tsc_read(std::uint64_t ticks) AZO_NOEXCEPT
	{
#if defined(_WIN32) || defined(__APPLE__)
		return detail_platform::g_MonotonicTickPeriod.nanos(ticks);
#else
		return ticks;
#endif
	}

	[[nodiscard]] AZO_ATTR_HOT AZO_FORCE_INLINE AZO_SAFEBUFFERS std::uint64_t read_high_performance_tsc() AZO_NOEXCEPT
	{
#if AZO_DETAIL_HAS_X64_TSC
		if (detail_platform::g_HardwareTickPeriod.denominator != 0) [[likely]]
		{
	#if AZOTH_CONFIG_TSC_CLAMP_BACKWARDS
		#if defined(_WIN32) && !defined(AZOTH_CORE_STATIC)
			return detail_platform::read_clamped_hardware_tsc();
		#else
			return detail_platform::clamp_tsc(detail_platform::read_ordered_tsc().ticks, detail_platform::g_PreviousHardwareTick);
		#endif
	#else
			return detail_platform::read_ordered_tsc().ticks;
	#endif
		}
#endif

		return read_monotonic_tsc();
	}

	[[nodiscard]] AZO_FORCE_INLINE std::uint64_t normalize_high_performance_tsc_read(std::uint64_t ticks) AZO_NOEXCEPT
	{
#if AZO_DETAIL_HAS_X64_TSC
		if (detail_platform::g_HardwareTickPeriod.denominator != 0) [[likely]]
		{
			return detail_platform::g_HardwareTickPeriod.nanos(ticks);
		}
#endif

		return normalize_monotonic_tsc_read(ticks);
	}

	[[nodiscard]] AZO_CORE_API bool initialize_tsc_clocks() AZO_NOEXCEPT;

	class AZO_CORE_API tsc_clock
	{
	public:
		using duration = std::chrono::nanoseconds;
		using rep = duration::rep;
		using period = duration::period;
		using time_point = std::chrono::time_point<tsc_clock>;

		static constexpr bool is_steady = true;

		[[nodiscard]] static time_point now() AZO_NOEXCEPT;

		[[nodiscard]] static duration elapsed(std::uint64_t begin, std::uint64_t end) AZO_NOEXCEPT;

		/**
		 * \brief Call once before reading timestamps.
		 */
		static void calibrate() AZO_NOEXCEPT;

		/**
		 * \brief Maps a read_tsc() count to nanoseconds since the Unix epoch.
		 */
		[[nodiscard]] static std::int64_t to_wall_nanos(std::uint64_t tsc) AZO_NOEXCEPT;

		[[nodiscard]] static double nanos_per_tick() AZO_NOEXCEPT;
	};

	[[nodiscard]] AZO_FORCE_INLINE std::chrono::nanoseconds elapsed_high_performance_tsc(std::uint64_t begin, std::uint64_t end) AZO_NOEXCEPT
	{
#if AZO_DETAIL_HAS_X64_TSC
		return end > begin ? detail_platform::clock_duration(normalize_high_performance_tsc_read(end - begin)) : std::chrono::nanoseconds::zero();
#else
		return tsc_clock::elapsed(begin, end);
#endif
	}
} // namespace azo

#ifdef AZO_DETAIL_HAS_X64_TSC
#undef AZO_DETAIL_HAS_X64_TSC
#endif
