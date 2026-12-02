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
#include "azoth/core/math/vec3.hpp"
#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	struct sphered_t;

	/**
	 * \brief Packed center xyz components followed by the radius.
	 */
	struct spheref_t
	{
		vec3f_t center{};
		float radius{ 0.0f };

		constexpr spheref_t() = default;

		constexpr explicit spheref_t(sphered_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(spheref_t const &) const = default;

		constexpr spheref_t(vec3f_t const c, float const r) : center(c), radius(r) {}
	};

	/**
	 * \brief Packed center xyz components followed by the radius.
	 */
	struct sphered_t
	{
		vec3d_t center{};
		double radius{ 0.0 };

		constexpr sphered_t() = default;

		constexpr explicit sphered_t(spheref_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(sphered_t const &) const = default;

		constexpr sphered_t(vec3d_t const c, double const r) : center(c), radius(r) {}
	};

	constexpr spheref_t::spheref_t(sphered_t const & v) AZO_NOEXCEPT : center(static_cast<vec3f_t>(v.center)), radius(static_cast<float>(v.radius)) {}

	constexpr sphered_t::sphered_t(spheref_t const & v) AZO_NOEXCEPT : center(static_cast<vec3d_t>(v.center)), radius(static_cast<double>(v.radius)) {}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool contains(spheref_t const & s, vec3f_t const point)
	{
		return length_squared(point - s.center) <= s.radius * s.radius;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(spheref_t const & a, spheref_t const & b)
	{
		float const r = a.radius + b.radius;

		return length_squared(b.center - a.center) <= r * r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool contains(sphered_t const & s, vec3d_t const point)
	{
		return length_squared(point - s.center) <= s.radius * s.radius;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(sphered_t const & a, sphered_t const & b)
	{
		double const r = a.radius + b.radius;

		return length_squared(b.center - a.center) <= r * r;
	}

	using sphere_t = spheref_t;

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(spheref_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.center) && detail_math::is_finite(v.radius);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		spheref_t const & a, spheref_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.center, b.center, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.radius, b.radius, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(sphered_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.center) && detail_math::is_finite(v.radius);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		sphered_t const & a, sphered_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.center, b.center, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.radius, b.radius, absoluteTolerance, relativeTolerance);
	}

} // namespace azo::math
