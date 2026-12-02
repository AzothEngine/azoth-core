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
	struct aabbd_t;

	struct aabbf_t
	{
		vec3f_t min{};
		vec3f_t max{};

		constexpr aabbf_t() = default;

		constexpr explicit aabbf_t(aabbd_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(aabbf_t const &) const = default;

		constexpr aabbf_t(vec3f_t const lo, vec3f_t const hi) : min{ lo }, max{ hi } {}
	};

	struct aabbd_t
	{
		vec3d_t min{};
		vec3d_t max{};

		constexpr aabbd_t() = default;

		constexpr explicit aabbd_t(aabbf_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(aabbd_t const &) const = default;

		constexpr aabbd_t(vec3d_t const lo, vec3d_t const hi) : min{ lo }, max{ hi } {}
	};

	constexpr aabbf_t::aabbf_t(aabbd_t const & v) AZO_NOEXCEPT : min{ static_cast<vec3f_t>(v.min) }, max{ static_cast<vec3f_t>(v.max) } {}

	constexpr aabbd_t::aabbd_t(aabbf_t const & v) AZO_NOEXCEPT : min{ static_cast<vec3d_t>(v.min) }, max{ static_cast<vec3d_t>(v.max) } {}

	[[nodiscard]] AZO_FORCE_INLINE constexpr aabbf_t aabb_from_center_extents(vec3f_t const center, vec3f_t const halfExtents)
	{
		return { center - halfExtents, center + halfExtents };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t center(aabbf_t const & box)
	{
		return (box.min + box.max) * 0.5f;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t extents(aabbf_t const & box)
	{
		return (box.max - box.min) * 0.5f;
	}

	/**
	 * \brief Includes boundary points.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr bool contains(aabbf_t const & box, vec3f_t const p)
	{
		return p.x >= box.min.x && p.x <= box.max.x && p.y >= box.min.y && p.y <= box.max.y && p.z >= box.min.z && p.z <= box.max.z;
	}

	/**
	 * \brief Includes touching boundaries as overlap.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(aabbf_t const & a, aabbf_t const & b)
	{
		return a.min.x <= b.max.x && a.max.x >= b.min.x && a.min.y <= b.max.y && a.max.y >= b.min.y && a.min.z <= b.max.z && a.max.z >= b.min.z;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr aabbf_t merge(aabbf_t const & a, aabbf_t const & b)
	{
		return { (min)(a.min, b.min), (max)(a.max, b.max) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr aabbf_t expand(aabbf_t const & box, vec3f_t const p)
	{
		return { (min)(box.min, p), (max)(box.max, p) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr aabbd_t aabb_from_center_extents(vec3d_t const center, vec3d_t const halfExtents)
	{
		return { center - halfExtents, center + halfExtents };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t center(aabbd_t const & box)
	{
		return (box.min + box.max) * 0.5;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t extents(aabbd_t const & box)
	{
		return (box.max - box.min) * 0.5;
	}

	/**
	 * \brief Includes boundary points.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr bool contains(aabbd_t const & box, vec3d_t const p)
	{
		return p.x >= box.min.x && p.x <= box.max.x && p.y >= box.min.y && p.y <= box.max.y && p.z >= box.min.z && p.z <= box.max.z;
	}

	/**
	 * \brief Includes touching boundaries as overlap.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(aabbd_t const & a, aabbd_t const & b)
	{
		return a.min.x <= b.max.x && a.max.x >= b.min.x && a.min.y <= b.max.y && a.max.y >= b.min.y && a.min.z <= b.max.z && a.max.z >= b.min.z;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr aabbd_t merge(aabbd_t const & a, aabbd_t const & b)
	{
		return { (min)(a.min, b.min), (max)(a.max, b.max) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr aabbd_t expand(aabbd_t const & box, vec3d_t const p)
	{
		return { (min)(box.min, p), (max)(box.max, p) };
	}

	using aabb_t = aabbf_t;

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(aabbf_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.min) && is_finite(v.max);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		aabbf_t const & a, aabbf_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.min, b.min, absoluteTolerance, relativeTolerance) && approx_equal(a.max, b.max, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool contains(aabbf_t const & a, aabbf_t const & b)
	{
		return contains(a, b.min) && contains(a, b.max);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t closest_point(aabbf_t const & box, vec3f_t const p)
	{
		return clamp(p, box.min, box.max);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(aabbd_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.min) && is_finite(v.max);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		aabbd_t const & a, aabbd_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.min, b.min, absoluteTolerance, relativeTolerance) && approx_equal(a.max, b.max, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool contains(aabbd_t const & a, aabbd_t const & b)
	{
		return contains(a, b.min) && contains(a, b.max);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t closest_point(aabbd_t const & box, vec3d_t const p)
	{
		return clamp(p, box.min, box.max);
	}

} // namespace azo::math
