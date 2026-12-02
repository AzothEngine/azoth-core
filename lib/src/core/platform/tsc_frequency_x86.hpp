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

#include "azoth/base/pp/discard.hpp"
#include "azoth/core/platform/tsc_clock.hpp"

#include "azoth/core/platform/__detail/tsc_config.inl"

#include "cpuid_x86.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <optional>
#include <thread>

#if AZO_DETAIL_HAS_X64_TSC && defined(__APPLE__)
	#include <sys/sysctl.h>

	#include <cerrno>
	#include <cstddef>
#endif

namespace azo::detail_platform
{
	template <typename ReadNs, typename ReadTicks, typename Wait>
	[[nodiscard]] std::uint64_t calibrate_tsc_frequency(ReadNs && readNs, ReadTicks && readTicks, Wait && wait) AZO_NOEXCEPT
	{
		struct calibration_sample
		{
			std::uint64_t ticks;
			std::uint64_t nanoseconds;
			std::uint64_t width;
			unsigned auxiliary;
		};

		const auto sample = [&]() -> std::optional<calibration_sample>
		{
			const auto before	   = readTicks();
			const auto nanoseconds = readNs();
			const auto after	   = readTicks();

			if (before.auxiliary != after.auxiliary || after.ticks < before.ticks)
			{
				return std::nullopt;
			}

			const auto width = after.ticks - before.ticks;

			return calibration_sample{ before.ticks + width / 2, nanoseconds, width, before.auxiliary };
		};

		AZO_DISCARD(readNs());
		std::array<std::uint64_t, 3> estimates{};

		for (auto & estimate : estimates)
		{
			const auto start = sample();

			if (!start)
			{
				return 0;
			}

			wait(std::chrono::milliseconds{ 5 });
			const auto end = sample();

			if (!end || start->auxiliary != end->auxiliary || end->ticks <= start->ticks || end->nanoseconds <= start->nanoseconds)
			{
				return 0;
			}

			const auto ticks = end->ticks - start->ticks;
			const auto ns	 = end->nanoseconds - start->nanoseconds;

			if (ns < 1'000'000 || ns > 250'000'000 || start->width > ticks / 4'000 || end->width > ticks / 4'000 || ticks > UINT64_MAX / 1'000'000'000)
			{
				return 0;
			}

			estimate = ticks * 1'000'000'000 / ns;
		}

		std::ranges::sort(estimates);
		const auto median = estimates[1];

		return median > 1 && estimates[2] - estimates[0] <= median / 1'000 ? median : 0;
	}

	template <typename Cpuid, typename Calibrate>
	[[nodiscard]] constexpr std::uint64_t select_x86_tsc_frequency(Cpuid && cpuid, Calibrate && calibrate) AZO_NOEXCEPT
	{
		const auto basic = cpuid(0U, 0U);

		if (basic.eax < 1)
		{
			return 0;
		}

		const auto features = cpuid(1U, 0U);

		if (!cpuid_bit(features.edx, 4) || !cpuid_bit(features.edx, 26) || cpuid_bit(features.ecx, 31) || cpuid(0x80000000U, 0U).eax < 0x80000007U ||
			!cpuid_bit(cpuid(0x80000001U, 0U).edx, 27) || !cpuid_bit(cpuid(0x80000007U, 0U).edx, 8))
		{
			return 0;
		}

		const bool intel = basic.ebx == 0x756e6547U && basic.edx == 0x49656e69U && basic.ecx == 0x6c65746eU;

		if (intel && basic.eax >= 0x15U)
		{
			const auto ratio = cpuid(0x15U, 0U);

			if (ratio.eax != 0 && ratio.ebx != 0 && ratio.ecx != 0)
			{
				const auto product	 = static_cast<std::uint64_t>(ratio.ebx) * ratio.ecx;
				const auto frequency = product / ratio.eax;

				if (frequency > 1 && product % ratio.eax == 0)
				{
					return frequency;
				}
			}
		}

		return calibrate();
	}

#if AZO_DETAIL_HAS_X64_TSC
	template <typename ReadNs>
	[[nodiscard]] std::uint64_t select_tsc_frequency(ReadNs && readNs) AZO_NOEXCEPT
	{
	#ifdef __APPLE__
		int translated	 = 0;
		std::size_t size = sizeof(translated);

		if (sysctlbyname("sysctl.proc_translated", &translated, &size, nullptr, 0) == 0 ? translated != 0 : errno != ENOENT)
		{
			return 0;
		}
	#endif

		return select_x86_tsc_frequency(read_cpuid,
			[&]
			{
				return calibrate_tsc_frequency(readNs,
					read_ordered_tsc,
					[](std::chrono::milliseconds duration)
					{
						std::this_thread::sleep_for(duration);
					});
			});
	}
#endif
} // namespace azo::detail_platform
