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
#include "azoth/core/math/__detail/scalar_math.hpp"
#include "azoth/core/math/sphere.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <limits>
#include <utility>

namespace azo::math
{
	struct rayd_t;

	struct rayf_t
	{
		vec3f_t origin{};
		vec3f_t direction{ 0.0f, 0.0f, -1.0f };

		constexpr rayf_t() = default;

		constexpr explicit rayf_t(rayd_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(rayf_t const &) const = default;

		constexpr rayf_t(vec3f_t const o, vec3f_t const d) : origin(o), direction(d) {}
	};

	struct rayd_t
	{
		vec3d_t origin{};
		vec3d_t direction{ 0.0, 0.0, -1.0 };

		constexpr rayd_t() = default;

		constexpr explicit rayd_t(rayf_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(rayd_t const &) const = default;

		constexpr rayd_t(vec3d_t const o, vec3d_t const d) : origin(o), direction(d) {}
	};

	struct ray_hitf_t
	{
		bool hit	= false;
		float t_min = 0.0f;
		float t_max = 0.0f;

		[[nodiscard]] constexpr bool operator==(ray_hitf_t const &) const = default;
	};

	struct ray_hitd_t
	{
		bool hit	 = false;
		double t_min = 0.0;
		double t_max = 0.0;

		[[nodiscard]] constexpr bool operator==(ray_hitd_t const &) const = default;
	};

	constexpr rayf_t::rayf_t(rayd_t const & v) AZO_NOEXCEPT : origin(static_cast<vec3f_t>(v.origin)), direction(static_cast<vec3f_t>(v.direction)) {}

	constexpr rayd_t::rayd_t(rayf_t const & v) AZO_NOEXCEPT : origin(static_cast<vec3d_t>(v.origin)), direction(static_cast<vec3d_t>(v.direction)) {}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t point_at(rayf_t const & r, float const t)
	{
		return r.origin + r.direction * t;
	}

	namespace detail_math
	{
		[[nodiscard]] constexpr double compensated_dot(vec3d_t const & u, vec3d_t const & v, double sum = 0, double error = 0)
		{
			auto const add_product = [&](double x, double y) {
				double const product = x * y;
				double const next = sum + product;
				double const added = next - sum;
				error += ((sum - (next - added)) + (product - added)) + detail_math::fma(x, y, -product);
				sum = next;
			};

			add_product(u.x, v.x);
			add_product(u.y, v.y);
			add_product(u.z, v.z);
			return sum + error;
		}

		template <class Hit, class Ray, class Sphere>
		[[nodiscard]] AZO_FORCE_INLINE constexpr Hit ray_sphere_intersection(Ray const & r, Sphere const & s)
		{
			vec3d_t const direction = static_cast<vec3d_t>(r.direction);
			double const a = compensated_dot(direction, direction);
			if (a <= 0)
			{
				return {}; // A zero-length direction is a miss.
			}

			vec3d_t const offset = static_cast<vec3d_t>(r.origin) - static_cast<vec3d_t>(s.center);
			double const radius = s.radius;
			double const radiusSquared = radius * radius;
			auto const sphere_power = [&](vec3d_t const & point) {
				return compensated_dot(point, point, -radiusSquared, detail_math::fma(-radius, radius, radiusSquared));
			};

			double const projection = -compensated_dot(offset, direction);
			double const power = sphere_power(offset);
			double const projectionSquared = projection * projection;
			double disc = detail_math::fma(-a, power, projectionSquared);
			constexpr double epsilon = std::numeric_limits<double>::epsilon();
			double const cancellationLimit = power <= epsilon * radiusSquared ? 4 * epsilon : 0.5;
			// Shift to closest approach when the quadratic terms nearly cancel.
			if (abs(disc) < cancellationLimit * projectionSquared)
			{
				double const closestT = projection / a;
				vec3d_t const closest{ detail_math::fma(closestT, direction.x, offset.x), detail_math::fma(closestT, direction.y, offset.y),
					detail_math::fma(closestT, direction.z, offset.z) };
				double const along = compensated_dot(closest, direction);
				disc = detail_math::fma(-a, sphere_power(closest), along * along);
			}

			if (disc < 0)
			{
				return {};
			}

			double const root = detail_math::sqrt(disc);
			double const tMin = projection >= 0 && root > 0 ? power / (projection + root) : (projection - root) / a;
			double const tMax = projection < 0 && root > 0 ? power / (projection - root) : (projection + root) / a;

			// An inside origin has a negative entry and a positive exit.
			return { .hit = tMax >= 0, .t_min = static_cast<decltype(Hit::t_min)>(tMin), .t_max = static_cast<decltype(Hit::t_max)>(tMax) };
		}

		template <class Hit, class Ray, class Box>
		[[nodiscard]] AZO_FORCE_INLINE constexpr Hit ray_box_intersection(Ray const & r, Box const & box)
		{
			if (dot(r.direction, r.direction) <= 0)
			{
				return {}; // A zero-length direction is a miss.
			}

			using scalar = decltype(Hit::t_min);
			scalar tMin = -std::numeric_limits<scalar>::infinity();
			scalar tMax = std::numeric_limits<scalar>::infinity();
			// A ray parallel to a slab misses when its origin is outside that slab.
			auto const clip = [&](scalar const origin, scalar const dir, scalar const lo, scalar const hi)
			{
				if (dir == 0)
				{
					return origin >= lo && origin <= hi;
				}

				scalar const inv = 1 / dir;
				scalar t0 = (lo - origin) * inv;
				scalar t1 = (hi - origin) * inv;
				if (t0 > t1)
				{
					std::swap(t0, t1);
				}

				tMin = t0 > tMin ? t0 : tMin;
				tMax = t1 < tMax ? t1 : tMax;

				return true;
			};

			if (!clip(r.origin.x, r.direction.x, box.min.x, box.max.x) || !clip(r.origin.y, r.direction.y, box.min.y, box.max.y) ||
				!clip(r.origin.z, r.direction.z, box.min.z, box.max.z))
			{
				return {};
			}

			return { .hit = tMax >= tMin && tMax >= 0, .t_min = tMin, .t_max = tMax };
		}
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr ray_hitf_t intersection(rayf_t const & r, spheref_t const & s)
	{
		return detail_math::ray_sphere_intersection<ray_hitf_t>(r, s);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr ray_hitf_t intersection(rayf_t const & r, aabbf_t const & box)
	{
		return detail_math::ray_box_intersection<ray_hitf_t>(r, box);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(rayf_t const & r, spheref_t const & s)
	{
		return intersection(r, s).hit;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(rayf_t const & r, aabbf_t const & box)
	{
		return intersection(r, box).hit;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t point_at(rayd_t const & r, double const t)
	{
		return r.origin + r.direction * t;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr ray_hitd_t intersection(rayd_t const & r, sphered_t const & s)
	{
		return detail_math::ray_sphere_intersection<ray_hitd_t>(r, s);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr ray_hitd_t intersection(rayd_t const & r, aabbd_t const & box)
	{
		return detail_math::ray_box_intersection<ray_hitd_t>(r, box);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(rayd_t const & r, sphered_t const & s)
	{
		return intersection(r, s).hit;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool intersects(rayd_t const & r, aabbd_t const & box)
	{
		return intersection(r, box).hit;
	}

	using ray_t		= rayf_t;
	using ray_hit_t = ray_hitf_t;

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(rayf_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.origin) && is_finite(v.direction);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		rayf_t const & a, rayf_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.origin, b.origin, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.direction, b.direction, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(rayd_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.origin) && is_finite(v.direction);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		rayd_t const & a, rayd_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.origin, b.origin, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.direction, b.direction, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] constexpr ray_hitf_t to_float(ray_hitd_t const & v) AZO_NOEXCEPT
	{
		return { .hit = v.hit, .t_min = static_cast<float>(v.t_min), .t_max = static_cast<float>(v.t_max) };
	}

	[[nodiscard]] constexpr ray_hitd_t to_double(ray_hitf_t const & v) AZO_NOEXCEPT
	{
		return { .hit = v.hit, .t_min = static_cast<double>(v.t_min), .t_max = static_cast<double>(v.t_max) };
	}

	[[nodiscard]] constexpr bool is_finite(ray_hitf_t const & hit) AZO_NOEXCEPT
	{
		return detail_math::is_finite(hit.t_min) && detail_math::is_finite(hit.t_max);
	}

	[[nodiscard]] constexpr bool approx_equal(ray_hitf_t const & a, ray_hitf_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return a.hit == b.hit && detail_math::approx_equal(a.t_min, b.t_min, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.t_max, b.t_max, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] constexpr bool is_finite(ray_hitd_t const & hit) AZO_NOEXCEPT
	{
		return detail_math::is_finite(hit.t_min) && detail_math::is_finite(hit.t_max);
	}

	[[nodiscard]] constexpr bool approx_equal(
		ray_hitd_t const & a, ray_hitd_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return a.hit == b.hit && detail_math::approx_equal(a.t_min, b.t_min, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.t_max, b.t_max, absoluteTolerance, relativeTolerance);
	}

} // namespace azo::math
