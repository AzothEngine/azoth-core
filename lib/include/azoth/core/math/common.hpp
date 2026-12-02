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
#include "azoth/core/math/vec2.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/core/math/vec4.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <concepts>
#include <numbers>

namespace azo::math
{
	// NOLINTBEGIN(readability-identifier-naming): Math constants follow std::numbers.
	template <typename T>
	requires std::same_as<T, float> || std::same_as<T, double>
	inline constexpr T pi_v = std::numbers::pi_v<T>;

	inline constexpr double pi		= pi_v<double>;
	inline constexpr double two_pi	= pi * 2.0;
	inline constexpr double half_pi = pi * 0.5;
	// NOLINTEND(readability-identifier-naming)

	[[nodiscard]] AZO_FORCE_INLINE constexpr float radians(float const degrees)
	{
		return degrees * std::numbers::pi_v<float> / 180.0f;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double radians(double const degrees)
	{
		return degrees * std::numbers::pi / 180.0;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float degrees(float const radians)
	{
		return radians * 180.0f / std::numbers::pi_v<float>;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double degrees(double const radians)
	{
		return radians * 180.0 / std::numbers::pi;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float (min)(float const a, float const b)
	{
		return a < b ? a : b;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double (min)(double const a, double const b)
	{
		return a < b ? a : b;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float (max)(float const a, float const b)
	{
		return a > b ? a : b;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double (max)(double const a, double const b)
	{
		return a > b ? a : b;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float clamp(float const x, float const lo, float const hi)
	{
		if (x < lo)
		{
			return lo;
		}

		if (x > hi)
		{
			return hi;
		}

		return x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double clamp(double const x, double const lo, double const hi)
	{
		if (x < lo)
		{
			return lo;
		}

		if (x > hi)
		{
			return hi;
		}

		return x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float saturate(float const x)
	{
		return clamp(x, 0.0f, 1.0f);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double saturate(double const x)
	{
		return clamp(x, 0.0, 1.0);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float lerp(float const a, float const b, float const t)
	{
		return a + ((b - a) * t);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double lerp(double const a, double const b, double const t)
	{
		return a + ((b - a) * t);
	}

	// Contiguous component storage for uploads and interop.

	[[nodiscard]] AZO_FORCE_INLINE constexpr float const * data_ptr(vec2f_t const & v)
	{
		return &v.x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double const * data_ptr(vec2d_t const & v)
	{
		return &v.x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float const * data_ptr(vec3f_t const & v)
	{
		return &v.x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double const * data_ptr(vec3d_t const & v)
	{
		return &v.x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float const * data_ptr(vec4f_t const & v)
	{
		return &v.x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double const * data_ptr(vec4d_t const & v)
	{
		return &v.x;
	}

	template <std::floating_point Scalar>
	[[nodiscard]] constexpr bool approx_equal(Scalar const a, Scalar const b, Scalar const absoluteTolerance, Scalar const relativeTolerance) AZO_NOEXCEPT
	{
		return detail_math::approx_equal(a, b, absoluteTolerance, relativeTolerance);
	}

	template <std::floating_point Scalar>
	[[nodiscard]] constexpr bool is_finite(Scalar const value) AZO_NOEXCEPT
	{
		return detail_math::is_finite(value);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float floor(float const x)
	{
		return detail_math::floor(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double floor(double const x)
	{
		return detail_math::floor(x);
	}

} // namespace azo::math
