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
#include "azoth/core/math/aabb.hpp"
#include "azoth/core/math/mat4.hpp"
#include "azoth/core/math/plane.hpp"
#include "azoth/core/math/sphere.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include "plane.hpp"

#include <algorithm>
#include <type_traits>

namespace azo::math
{
	/**
	 * \brief Frustum planes face inward.
	 */
	struct frustumf_t
	{
		// Plane order: left, right, bottom, top, depth 0, depth 1 (far then near for reverse-Z).
		planef_t planes[6]{}; // NOLINT(*-avoid-c-arrays)

		[[nodiscard]] constexpr bool operator==(frustumf_t const &) const = default;
	};

	/**
	 * \brief Frustum planes face inward.
	 */
	struct frustumd_t
	{
		// Plane order: left, right, bottom, top, depth 0, depth 1 (far then near for reverse-Z).
		planed_t planes[6]{}; // NOLINT(*-avoid-c-arrays)

		[[nodiscard]] constexpr bool operator==(frustumd_t const &) const = default;
	};

	namespace detail_math
	{
		template <class Frustum, class Matrix>
		[[nodiscard]] AZO_FORCE_INLINE constexpr Frustum extract_frustum(Matrix const & m)
		{
			using plane_type = std::remove_extent_t<decltype(Frustum::planes)>;
			auto const make_plane = [](auto const & coefficients)
			{
				return normalize(plane_type{ coefficients.xyz(), coefficients.w });
			};

			auto const r0 = row(m, 0);
			auto const r1 = row(m, 1);
			auto const r2 = row(m, 2);
			auto const r3 = row(m, 3);

			return { { make_plane(r3 + r0), make_plane(r3 - r0), make_plane(r3 + r1), make_plane(r3 - r1), make_plane(r2), make_plane(r3 - r2) } };
		}
	}

	/**
	 * \brief Extracts inward-facing planes for clip = view_projection * position with 0 <= clip.z <= clip.w.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr frustumf_t frustum_from_view_proj(mat4f_t const & m)
	{
		return detail_math::extract_frustum<frustumf_t>(m);
	}

	// Rejects spheres fully outside any plane.
	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(frustumf_t const & f, spheref_t const & s)
	{
		return std::ranges::all_of(f.planes,
			[&s](planef_t const & p)
			{
				return !(signed_distance(p, s.center) < -s.radius);
			});
	}

	// Rejects boxes whose positive vertex is outside any plane.
	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(frustumf_t const & f, aabbf_t const & box)
	{
		return std::ranges::all_of(f.planes,
			[&box](planef_t const & p)
			{
				vec3f_t const positive
				{
					p.normal.x >= 0.0f ? box.max.x : box.min.x,
					p.normal.y >= 0.0f ? box.max.y : box.min.y,
					p.normal.z >= 0.0f ? box.max.z : box.min.z,
				};

				return !(signed_distance(p, positive) < 0.0f);
			});
	}

	/**
	 * \brief Extracts inward-facing planes for clip = view_projection * position with 0 <= clip.z <= clip.w.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr frustumd_t frustum_from_view_proj(mat4d_t const & m)
	{
		return detail_math::extract_frustum<frustumd_t>(m);
	}

	// Rejects spheres fully outside any plane.
	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(frustumd_t const & f, sphered_t const & s)
	{
		return std::ranges::all_of(f.planes,
			[&s](planed_t const & p)
			{
				return !(signed_distance(p, s.center) < -s.radius);
			});
	}

	// Rejects boxes whose positive vertex is outside any plane.
	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(frustumd_t const & f, aabbd_t const & box)
	{
		return std::ranges::all_of(f.planes,
			[&box](planed_t const & p)
			{
				vec3d_t const positive
				{
					p.normal.x >= 0.0 ? box.max.x : box.min.x,
					p.normal.y >= 0.0 ? box.max.y : box.min.y,
					p.normal.z >= 0.0 ? box.max.z : box.min.z,
				};

				return !(signed_distance(p, positive) < 0.0);
			});
	}

	using frustum_t = frustumf_t;

	[[nodiscard]] constexpr frustumf_t to_float(frustumd_t const & v) AZO_NOEXCEPT
	{
		frustumf_t converted{};
		for (int i = 0; i < 6; ++i)
		{
			converted.planes[i] = static_cast<planef_t>(v.planes[i]);
		}

		return converted;
	}

	[[nodiscard]] constexpr frustumd_t to_double(frustumf_t const & v) AZO_NOEXCEPT
	{
		frustumd_t converted{};
		for (int i = 0; i < 6; ++i)
		{
			converted.planes[i] = static_cast<planed_t>(v.planes[i]);
		}

		return converted;
	}

	[[nodiscard]] constexpr bool contains(frustumf_t const & f, vec3f_t const p)
	{
		for (auto const & plane : f.planes)
		{
			if (signed_distance(plane, p) < 0)
			{
				return false;
			}
		}

		return true;
	}

	[[nodiscard]] constexpr bool contains(frustumd_t const & f, vec3d_t const p)
	{
		for (auto const & plane : f.planes)
		{
			if (signed_distance(plane, p) < 0)
			{
				return false;
			}
		}

		return true;
	}

	[[nodiscard]] constexpr bool is_finite(frustumf_t const & f) AZO_NOEXCEPT
	{
		for (auto const & plane : f.planes)
		{
			if (!is_finite(plane))
			{
				return false;
			}
		}

		return true;
	}

	[[nodiscard]] constexpr bool approx_equal(frustumf_t const & a, frustumf_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		for (int i = 0; i < 6; ++i)
		{
			if (!approx_equal(a.planes[i], b.planes[i], absoluteTolerance, relativeTolerance))
			{
				return false;
			}
		}

		return true;
	}

	[[nodiscard]] constexpr bool is_finite(frustumd_t const & f) AZO_NOEXCEPT
	{
		for (auto const & plane : f.planes)
		{
			if (!is_finite(plane))
			{
				return false;
			}
		}

		return true;
	}

	[[nodiscard]] constexpr bool approx_equal(
		frustumd_t const & a, frustumd_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		for (int i = 0; i < 6; ++i)
		{
			if (!approx_equal(a.planes[i], b.planes[i], absoluteTolerance, relativeTolerance))
			{
				return false;
			}
		}

		return true;
	}

} // namespace azo::math
