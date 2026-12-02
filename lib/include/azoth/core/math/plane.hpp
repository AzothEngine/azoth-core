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
#include "azoth/core/math/__detail/scalar_math.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	struct planed_t;

	/**
	 * \brief Plane equation: dot(normal, point) + d = 0.
	 */
	struct planef_t
	{
		vec3f_t normal{ 0.0f, 1.0f, 0.0f };
		float d{ 0.0f };

		constexpr planef_t() = default;

		constexpr explicit planef_t(planed_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(planef_t const &) const = default;

		constexpr planef_t(vec3f_t const n, float const d) : normal(n), d(d) {}
	};

	/**
	 * \brief Plane equation: dot(normal, point) + d = 0.
	 */
	struct planed_t
	{
		vec3d_t normal{ 0.0, 1.0, 0.0 };
		double d{ 0.0 };

		constexpr planed_t() = default;

		constexpr explicit planed_t(planef_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(planed_t const &) const = default;

		constexpr planed_t(vec3d_t const n, double const d) : normal(n), d(d) {}
	};

	constexpr planef_t::planef_t(planed_t const & v) AZO_NOEXCEPT : normal(static_cast<vec3f_t>(v.normal)), d(static_cast<float>(v.d)) {}

	constexpr planed_t::planed_t(planef_t const & v) AZO_NOEXCEPT : normal(static_cast<vec3d_t>(v.normal)), d(static_cast<double>(v.d)) {}

	[[nodiscard]] AZO_FORCE_INLINE constexpr planef_t plane_from_point_normal(vec3f_t const point, vec3f_t const normal)
	{
		return { normal, -dot(normal, point) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr planef_t plane_from_points(vec3f_t const a, vec3f_t const b, vec3f_t const c)
	{
		vec3f_t const n = normalize(cross(b - a, c - a));

		return { n, -dot(n, a) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr planef_t normalize(planef_t const p)
	{
		return detail_math::normalize_plane(p);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float signed_distance(planef_t const p, vec3f_t const point)
	{
		return dot(p.normal, point) + p.d;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr planed_t plane_from_point_normal(vec3d_t const point, vec3d_t const normal)
	{
		return { normal, -dot(normal, point) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr planed_t plane_from_points(vec3d_t const a, vec3d_t const b, vec3d_t const c)
	{
		vec3d_t const n = normalize(cross(b - a, c - a));

		return { n, -dot(n, a) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr planed_t normalize(planed_t const p)
	{
		return detail_math::normalize_plane(p);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double signed_distance(planed_t const p, vec3d_t const point)
	{
		return dot(p.normal, point) + p.d;
	}

	using plane_t = planef_t;

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(planef_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.normal) && detail_math::is_finite(v.d);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		planef_t const & a, planef_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.normal, b.normal, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.d, b.d, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(planed_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.normal) && detail_math::is_finite(v.d);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		planed_t const & a, planed_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.normal, b.normal, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.d, b.d, absoluteTolerance, relativeTolerance);
	}

} // namespace azo::math
