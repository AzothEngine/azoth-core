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

#include "azoth/core/math/vec4.hpp"

#include <algorithm>
#include <cstdint>

namespace azo::math
{
	namespace detail_math
	{
		[[nodiscard]] constexpr std::uint32_t quantize_unorm(float const c, float const levels)
		{
			float const clamped = c > 0.0f ? (std::min)(c, 1.0f) : 0.0f;
			float const scaled	= clamped * levels;
			auto const whole	= static_cast<std::uint32_t>(scaled);

			// Adding 0.5 would round 0.49999997 up to one. This subtraction is exact.
			return scaled - static_cast<float>(whole) < 0.5f ? whole : whole + 1u;
		}
	} // namespace detail_math

	/**
	 * \brief format::eRGB10A2UNorm bits with x in the low ten. Clamps to [0, 1] and rounds to nearest (NaN becomes zero).
	 */
	[[nodiscard]] constexpr std::uint32_t pack_unorm1010102(vec4f_t const v)
	{
		return detail_math::quantize_unorm(v.x, 1023.0f) | (detail_math::quantize_unorm(v.y, 1023.0f) << 10) |
			   (detail_math::quantize_unorm(v.z, 1023.0f) << 20) | (detail_math::quantize_unorm(v.w, 3.0f) << 30);
	}

	[[nodiscard]] constexpr vec4f_t unpack_unorm1010102(std::uint32_t const bits)
	{
		return { static_cast<float>(bits & 0x3ffu) / 1023.0f,
			static_cast<float>((bits >> 10) & 0x3ffu) / 1023.0f,
			static_cast<float>((bits >> 20) & 0x3ffu) / 1023.0f,
			static_cast<float>(bits >> 30) / 3.0f };
	}
} // namespace azo::math
