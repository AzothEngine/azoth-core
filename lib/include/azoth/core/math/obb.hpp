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
#include "azoth/core/math/quat.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	struct obbd_t;

	struct obbf_t
	{
		vec3f_t center{};
		vec3f_t half_extents{ 0.5f };
		quatf_t orientation{};

		constexpr obbf_t() = default;

		constexpr explicit obbf_t(obbd_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(obbf_t const &) const = default;

		constexpr obbf_t(vec3f_t const c, vec3f_t const he, quatf_t const o) : center(c), half_extents(he), orientation(o) {}
	};

	struct obbd_t
	{
		vec3d_t center{};
		vec3d_t half_extents{ 0.5 };
		quatd_t orientation{};

		constexpr obbd_t() = default;

		constexpr explicit obbd_t(obbf_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(obbd_t const &) const = default;

		constexpr obbd_t(vec3d_t const c, vec3d_t const he, quatd_t const o) : center(c), half_extents(he), orientation(o) {}
	};

	constexpr obbf_t::obbf_t(obbd_t const & v) AZO_NOEXCEPT
		: center(static_cast<vec3f_t>(v.center)),
		  half_extents(static_cast<vec3f_t>(v.half_extents)),
		  orientation(static_cast<quatf_t>(v.orientation))
	{
	}

	constexpr obbd_t::obbd_t(obbf_t const & v) AZO_NOEXCEPT
		: center(static_cast<vec3d_t>(v.center)),
		  half_extents(static_cast<vec3d_t>(v.half_extents)),
		  orientation(static_cast<quatd_t>(v.orientation))
	{
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool contains(obbf_t const & box, vec3f_t const p)
	{
		vec3f_t const local = rotate(conjugate(box.orientation), p - box.center);

		return detail_math::abs(local.x) <= box.half_extents.x && detail_math::abs(local.y) <= box.half_extents.y &&
			   detail_math::abs(local.z) <= box.half_extents.z;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool contains(obbd_t const & box, vec3d_t const p)
	{
		vec3d_t const local = rotate(conjugate(box.orientation), p - box.center);

		return detail_math::abs(local.x) <= box.half_extents.x && detail_math::abs(local.y) <= box.half_extents.y &&
			   detail_math::abs(local.z) <= box.half_extents.z;
	}

	using obb_t = obbf_t;

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(obbf_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.center) && is_finite(v.half_extents) && is_finite(v.orientation);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		obbf_t const & a, obbf_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.center, b.center, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.half_extents, b.half_extents, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.orientation, b.orientation, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(obbd_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.center) && is_finite(v.half_extents) && is_finite(v.orientation);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		obbd_t const & a, obbd_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.center, b.center, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.half_extents, b.half_extents, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.orientation, b.orientation, absoluteTolerance, relativeTolerance);
	}

} // namespace azo::math
