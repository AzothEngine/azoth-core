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
#include "azoth/base/pp/noexcept.hpp"

#include <cstdint>

#if !defined(AZOTH_CONFIG_NO_EXTENSIONS) && defined(_MSC_VER) && !defined(__clang__) && defined(_M_X64) && !defined(_M_ARM64EC)
extern "C" unsigned __int64 __cdecl _umul128(unsigned __int64, unsigned __int64, unsigned __int64 *);
extern "C" unsigned __int64 __cdecl _udiv128(unsigned __int64, unsigned __int64, unsigned __int64, unsigned __int64 *);
	#pragma intrinsic(_umul128, _udiv128)
#endif

namespace azo::detail_platform
{
	struct tick_period
	{
		std::uint32_t numerator;
		std::uint64_t denominator;
		std::uint64_t directLimit = UINT64_MAX / numerator;

		[[nodiscard]] AZO_FORCE_INLINE constexpr std::uint64_t nanos(std::uint64_t ticks) const AZO_NOEXCEPT
		{
			if (denominator == 1)
			{
				if (numerator == 1)
				{
					return ticks;
				}

				return ticks <= directLimit ? ticks * numerator : UINT64_MAX;
			}

			if (numerator == 125 && denominator == 3)
			{
				constexpr std::uint64_t limit = UINT64_MAX / 125 * 3 + UINT64_MAX % 125 * 3 / 125;
				if (ticks > limit)
				{
					return UINT64_MAX;
				}

				return ticks * (125 / 3) + ticks * (125 % 3) / 3;
			}

			if (ticks <= directLimit)
			{
				return ticks * numerator / denominator;
			}

			return nanos_wide(ticks);
		}

	private:
		[[nodiscard]] constexpr std::uint64_t nanos_wide(std::uint64_t ticks) const AZO_NOEXCEPT
		{
#if !defined(AZOTH_CONFIG_NO_EXTENSIONS) && defined(__SIZEOF_INT128__)
			const auto product = static_cast<__uint128_t>(ticks) * numerator;
			const auto high = static_cast<std::uint64_t>(product >> 64);
			if (high >= denominator)
			{
				return UINT64_MAX;
			}

	#if defined(__x86_64__) && !defined(_M_ARM64EC) && !defined(__arm64ec__) && (defined(__clang__) || defined(__GNUC__))
			if !consteval
			{
				if (!__builtin_constant_p(denominator))
				{
					std::uint64_t quotient;
					std::uint64_t remainder;
					__asm__("div{q %4| %4}" : "=a"(quotient), "=d"(remainder) : "a"(static_cast<std::uint64_t>(product)), "d"(high), "r"(denominator) : "cc");
					return quotient;
				}
			}
	#endif

	#if defined(__aarch64__) || defined(_M_ARM64)
			if (denominator <= UINT32_MAX)
			{
				const auto whole = ticks / denominator;
				const auto remainder = ticks % denominator;
				return whole * numerator + remainder * numerator / denominator;
			}
	#endif

			return static_cast<std::uint64_t>(product / denominator);
#else
	#if !defined(AZOTH_CONFIG_NO_EXTENSIONS) && defined(_MSC_VER) && !defined(__clang__) && defined(_M_X64) && !defined(_M_ARM64EC)
			if !consteval
			{
				std::uint64_t high;
				const auto low = _umul128(ticks, numerator, &high);
				if (high >= denominator)
				{
					return UINT64_MAX;
				}

				std::uint64_t remainder;
				return _udiv128(high, low, denominator, &remainder);
			}
	#endif

			std::uint64_t low = ticks * numerator;
			const auto carry = ((ticks & UINT32_MAX) * numerator) >> 32;
			auto high = (((ticks >> 32) * numerator) + carry) >> 32;
			if (high >= denominator)
			{
				return UINT64_MAX;
			}

			if (denominator <= UINT32_MAX)
			{
				const auto upper = (high << 32) | (low >> 32);
				const auto lower = ((upper % denominator) << 32) | (low & UINT32_MAX);
				return ((upper / denominator) << 32) | (lower / denominator);
			}

			for (int bit = 0; bit < 64; ++bit)
			{
				const bool carryOut = (high >> 63) != 0;
				high = (high << 1) | (low >> 63);
				low <<= 1;
				if (carryOut || high >= denominator)
				{
					high -= denominator;
					++low;
				}
			}

			return low;
#endif
		}
	};
}
