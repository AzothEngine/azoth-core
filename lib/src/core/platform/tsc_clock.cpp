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

#include "azoth/core/platform/tsc_clock.hpp"

#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include "azoth/core/platform/__detail/tsc_config.inl"

#if AZO_DETAIL_HAS_X64_TSC
	#include "tsc_frequency_x86.hpp"
#endif

#ifdef _WIN32
	#include "azoth/core/platform/win32/windows.hpp"

	#include <type_traits>

static_assert(sizeof(LARGE_INTEGER) == sizeof(std::uint64_t));
static_assert(alignof(LARGE_INTEGER) == alignof(std::uint64_t));
static_assert(std::is_same_v<decltype(&::QueryPerformanceCounter), decltype(&azo::detail_platform::QueryPerformanceCounter)>);
#endif

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <numeric>

namespace azo
{
	namespace detail_platform
	{
#if defined(_WIN32) || defined(__APPLE__)
		constinit tick_period g_MonotonicTickPeriod{1, 1};
#endif

#if AZO_DETAIL_HAS_X64_TSC
		constinit tick_period g_HardwareTickPeriod{1, 0};

	#if AZOTH_CONFIG_TSC_CLAMP_BACKWARDS
		#if defined(_WIN32) && !defined(AZOTH_CORE_STATIC)
		std::uint64_t read_clamped_hardware_tsc() AZO_NOEXCEPT
		{
			static constinit thread_local std::uint64_t previous{};
			return clamp_tsc(read_ordered_tsc().ticks, previous);
		}
		#else
		constinit thread_local std::uint64_t g_PreviousHardwareTick{};
		#endif
	#endif
#endif
	}

	namespace
	{
		std::int64_t wall_nanos_now() AZO_NOEXCEPT
		{
			return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
		}

		using detail_platform::tick_period;

		static_assert(tick_period{125, 128}.nanos(UINT64_MAX) == UINT64_MAX / 128 * 125 + 124);
		static_assert(tick_period{1'000'000'000, INT64_MAX}.nanos(UINT64_MAX) == 2'000'000'000);
		static_assert(tick_period{100, 1}.nanos(UINT64_MAX / 100 + 1) == UINT64_MAX);

#if defined(_WIN32) || AZO_DETAIL_HAS_X64_TSC
		tick_period period_from_frequency(std::uint64_t hz) AZO_NOEXCEPT
		{
			const auto divisor = std::gcd(std::uint64_t{1'000'000'000}, hz);

			return {static_cast<std::uint32_t>(1'000'000'000 / divisor), hz / divisor};
		}
#endif

#if defined(_WIN32) || defined(__APPLE__)
		tick_period native_tick_period() AZO_NOEXCEPT
		{
#ifdef _WIN32
			LARGE_INTEGER frequency;
			QueryPerformanceFrequency(&frequency);

			return period_from_frequency(static_cast<std::uint64_t>(frequency.QuadPart));
#else
			mach_timebase_info_data_t timebase{};

			if (mach_timebase_info(&timebase) != KERN_SUCCESS)
			{
				std::terminate();
			}

			return {timebase.numer, timebase.denom};
#endif
		}
#endif

		struct calibration
		{
			std::uint64_t tscBase{};
			std::atomic<std::int64_t> wallBase{}; // Nanoseconds since the epoch at tscBase.
		};

		constinit calibration g_Clock;

		constexpr std::int64_t offset_wall_nanos(std::int64_t wall, std::uint64_t nanos, bool earlier) AZO_NOEXCEPT
		{
			const auto value = static_cast<std::uint64_t>(wall);

			if (earlier)
			{
				const auto room = value - static_cast<std::uint64_t>(INT64_MIN);

				return nanos > room ? INT64_MIN : static_cast<std::int64_t>(value - nanos);
			}

			const auto room = static_cast<std::uint64_t>(INT64_MAX) - value;

			return nanos > room ? INT64_MAX : static_cast<std::int64_t>(value + nanos);
		}

		static_assert(offset_wall_nanos(INT64_MIN + 1, 2, true) == INT64_MIN);
		static_assert(offset_wall_nanos(INT64_MAX - 1, 2, false) == INT64_MAX);

		std::int64_t project_wall(std::int64_t wall, std::uint64_t from, std::uint64_t to) AZO_NOEXCEPT
		{
			const bool earlier = to < from;
			const auto distance = normalize_monotonic_tsc_read(earlier ? from - to : to - from);

			return offset_wall_nanos(wall, distance, earlier);
		}

	} // namespace

	tsc_clock::time_point tsc_clock::now() AZO_NOEXCEPT
	{
		return time_point{detail_platform::clock_duration(normalize_monotonic_tsc_read(read_monotonic_tsc()))};
	}

	tsc_clock::duration tsc_clock::elapsed(std::uint64_t begin, std::uint64_t end) AZO_NOEXCEPT
	{
		if (end <= begin)
		{
			return duration::zero();
		}

		const auto ticks = end - begin;
#if defined(__APPLE__) && defined(__aarch64__)
		const auto & period = detail_platform::g_MonotonicTickPeriod;
		if (ticks <= period.directLimit)
		{
			return detail_platform::clock_duration(ticks * period.numerator / period.denominator);
		}
#endif

		return detail_platform::clock_duration(normalize_monotonic_tsc_read(ticks));
	}

	bool initialize_tsc_clocks() AZO_NOEXCEPT
	{
		static std::once_flag s_Startup;
		std::call_once(s_Startup, []
		{
#if defined(_WIN32) || defined(__APPLE__)
			detail_platform::g_MonotonicTickPeriod = native_tick_period();
#endif

#if AZO_DETAIL_HAS_X64_TSC
			const auto hz = detail_platform::select_tsc_frequency([]
			{
				return normalize_monotonic_tsc_read(read_monotonic_tsc());
			});

			if (hz != 0)
			{
				detail_platform::g_HardwareTickPeriod = period_from_frequency(hz);
			}
#endif

			g_Clock.tscBase = read_monotonic_tsc();
			g_Clock.wallBase.store(wall_nanos_now(), std::memory_order_relaxed);
		});

#if AZO_DETAIL_HAS_X64_TSC
		return detail_platform::g_HardwareTickPeriod.denominator != 0;
#else
		return false;
#endif
	}

	void tsc_clock::calibrate() AZO_NOEXCEPT
	{
		AZO_DISCARD(initialize_tsc_clocks());

		const auto raw = read_monotonic_tsc();
		const auto wall = wall_nanos_now();

		g_Clock.wallBase.store(project_wall(wall, raw, g_Clock.tscBase), std::memory_order_relaxed);
	}

	std::int64_t tsc_clock::to_wall_nanos(std::uint64_t tsc) AZO_NOEXCEPT
	{
		return project_wall(g_Clock.wallBase.load(std::memory_order_relaxed), g_Clock.tscBase, tsc);
	}

	double tsc_clock::nanos_per_tick() AZO_NOEXCEPT
	{
#if defined(_WIN32) || defined(__APPLE__)
		const auto & period = detail_platform::g_MonotonicTickPeriod;
		return static_cast<double>(period.numerator) / static_cast<double>(period.denominator);
#else
		return 1.0;
#endif
	}

} // namespace azo
