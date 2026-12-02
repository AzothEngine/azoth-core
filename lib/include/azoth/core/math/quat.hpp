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
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/math/__detail/scalar_math.hpp"
#include "azoth/core/math/fwd.hpp" // IWYU pragma: export
#include "azoth/core/math/mat3.hpp"
#include "azoth/core/math/mat4.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/core/math/vec4.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <algorithm>
#include <utility>

namespace azo::math
{
	/**
	 * \brief Unit rotation quaternion in xyzw order. Renormalize after repeated composition.
	 */
	struct alignas(16) quatf_t
	{
		float x{ 0.0f };
		float y{ 0.0f };
		float z{ 0.0f };
		float w{ 1.0f };

		constexpr quatf_t() = default;

		constexpr explicit quatf_t(quatd_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(quatf_t const &) const = default;

		constexpr quatf_t(float const x, float const y, float const z, float const w) : x(x), y(y), z(z), w(w) {}

		[[nodiscard]] constexpr vec3f_t xyz() const
		{
			return { x, y, z };
		}

		[[nodiscard]] constexpr float & operator[](int const i) &
		{
			AZO_ASSERT(i >= 0 && i < 4);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			case 2:	 return z;
			default: return w;
			}
		}

		[[nodiscard]] constexpr float const & operator[](int const i) const &
		{
			AZO_ASSERT(i >= 0 && i < 4);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			case 2:	 return z;
			default: return w;
			}
		}

		[[nodiscard]] constexpr float && operator[](int const i) &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] constexpr float const && operator[](int const i) const &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] static constexpr quatf_t identity()
		{
			return {};
		}
	};

	/**
	 * \brief Unit rotation quaternion in xyzw order. Renormalize after repeated composition.
	 */
	struct alignas(32) quatd_t
	{
		double x{ 0.0 };
		double y{ 0.0 };
		double z{ 0.0 };
		double w{ 1.0 };

		constexpr quatd_t() = default;

		constexpr explicit quatd_t(quatf_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(quatd_t const &) const = default;

		constexpr quatd_t(double const x, double const y, double const z, double const w) : x(x), y(y), z(z), w(w) {}

		[[nodiscard]] constexpr vec3d_t xyz() const
		{
			return { x, y, z };
		}

		[[nodiscard]] constexpr double & operator[](int const i) &
		{
			AZO_ASSERT(i >= 0 && i < 4);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			case 2:	 return z;
			default: return w;
			}
		}

		[[nodiscard]] constexpr double const & operator[](int const i) const &
		{
			AZO_ASSERT(i >= 0 && i < 4);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			case 2:	 return z;
			default: return w;
			}
		}

		[[nodiscard]] constexpr double && operator[](int const i) &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] constexpr double const && operator[](int const i) const &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] static constexpr quatd_t identity()
		{
			return {};
		}
	};

} // namespace azo::math

#include "azoth/core/math/__internal/impl/quat_conversions.inl"

namespace azo::math
{

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t from_axis_angle(vec3f_t const axis, float const angle)
	{
		float const half = angle * 0.5f;
		float const s	 = detail_math::sin(half);

		return { axis.x * s, axis.y * s, axis.z * s, detail_math::cos(half) };
	}

	/**
	 * \brief Grassmann product. Applies q then p without normalizing.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t operator*(quatf_t const p, quatf_t const q)
	{
		vec3f_t const pv = p.xyz();
		vec3f_t const qv = q.xyz();
		vec3f_t const v	 = p.w * qv + q.w * pv + cross(pv, qv);

		return { v.x, v.y, v.z, (p.w * q.w) - dot(pv, qv) };
	}

	AZO_FORCE_INLINE constexpr quatf_t & operator*=(quatf_t & p, quatf_t const q)
	{
		p = p * q;

		return p;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t conjugate(quatf_t const q)
	{
		return { -q.x, -q.y, -q.z, q.w };
	}

	/**
	 * \brief Inverse of a unit quaternion (its conjugate).
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t inverse(quatf_t const q)
	{
		return conjugate(q);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float dot(quatf_t const a, quatf_t const b)
	{
		if consteval
		{
			return (a.x * b.x) + (a.y * b.y) + (a.z * b.z) + (a.w * b.w);
		}

		return hsum(load(&a.x) * load(&b.x));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t normalize(quatf_t const q)
	{
		float const scale = (std::max)({ detail_math::abs(q.x), detail_math::abs(q.y), detail_math::abs(q.z), detail_math::abs(q.w) });
		if (scale <= 0.0f)
		{
			return quatf_t::identity();
		}

		quatf_t const scaled{ q.x / scale, q.y / scale, q.z / scale, q.w / scale };
		float const inv = detail_math::rsqrt(dot(scaled, scaled));

		return { scaled.x * inv, scaled.y * inv, scaled.z * inv, scaled.w * inv };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t rotate(quatf_t const q, vec3f_t const v)
	{
		vec3f_t const qv = q.xyz();
		vec3f_t const t	 = cross(qv, v) * 2.0f;

		return v + t * q.w + cross(qv, t);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t to_mat3(quatf_t const q)
	{
		float const xx = q.x * q.x;
		float const yy = q.y * q.y;
		float const zz = q.z * q.z;
		float const xy = q.x * q.y;
		float const xz = q.x * q.z;
		float const yz = q.y * q.z;
		float const wx = q.w * q.x;
		float const wy = q.w * q.y;
		float const wz = q.w * q.z;

		return {
			vec3f_t{ 1.0f - (2.0f * (yy + zz)), 2.0f * (xy + wz), 2.0f * (xz - wy) },
			vec3f_t{ 2.0f * (xy - wz), 1.0f - (2.0f * (xx + zz)), 2.0f * (yz + wx) },
			vec3f_t{ 2.0f * (xz + wy), 2.0f * (yz - wx), 1.0f - (2.0f * (xx + yy)) },
		};
	}

	// Rotation as a 4x4 matrix with no translation.
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t to_mat4(quatf_t const q)
	{
		mat3f_t const m = to_mat3(q);

		return {
			vec4f_t{ m[0], 0.0f },
			vec4f_t{ m[1], 0.0f },
			vec4f_t{ m[2], 0.0f },
			vec4f_t{ 0.0f, 0.0f, 0.0f, 1.0f },
		};
	}

	/**
	 * \brief Normalized linear interpolation along the shorter arc.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t nlerp(quatf_t const a, quatf_t b, float const t)
	{
		if (dot(a, b) < 0.0f)
		{
			b = { -b.x, -b.y, -b.z, -b.w };
		}

		quatf_t const r{ a.x + ((b.x - a.x) * t), a.y + ((b.y - a.y) * t), a.z + ((b.z - a.z) * t), a.w + ((b.w - a.w) * t) };

		return normalize(r);
	}

	/**
	 * \brief Interpolates at constant angular velocity. Nearly parallel inputs use nlerp because sin(theta) is near zero.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t slerp(quatf_t const a, quatf_t b, float const t)
	{
		float cosTheta = dot(a, b);
		if (cosTheta < 0.0f)
		{
			b		 = { -b.x, -b.y, -b.z, -b.w };
			cosTheta = -cosTheta;
		}

		if (cosTheta > 0.9995f)
		{
			return nlerp(a, b, t);
		}

		float const theta	 = detail_math::acos(cosTheta);
		float const sinTheta = detail_math::sin(theta);
		float const wa		 = detail_math::sin((1.0f - t) * theta) / sinTheta;
		float const wb		 = detail_math::sin(t * theta) / sinTheta;

		return { (a.x * wa) + (b.x * wb), (a.y * wa) + (b.y * wb), (a.z * wa) + (b.z * wb), (a.w * wa) + (b.w * wb) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t from_axis_angle(vec3d_t const axis, double const angle)
	{
		double const half = angle * 0.5;
		double const s	  = detail_math::sin(half);

		return { axis.x * s, axis.y * s, axis.z * s, detail_math::cos(half) };
	}

	/**
	 * \brief Grassmann product. Applies q then p without normalizing.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t operator*(quatd_t const p, quatd_t const q)
	{
		vec3d_t const pv = p.xyz();
		vec3d_t const qv = q.xyz();
		vec3d_t const v	 = p.w * qv + q.w * pv + cross(pv, qv);

		return { v.x, v.y, v.z, (p.w * q.w) - dot(pv, qv) };
	}

	AZO_FORCE_INLINE constexpr quatd_t & operator*=(quatd_t & p, quatd_t const q)
	{
		p = p * q;

		return p;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t conjugate(quatd_t const q)
	{
		return { -q.x, -q.y, -q.z, q.w };
	}

	/**
	 * \brief Inverse of a unit quaternion (its conjugate).
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t inverse(quatd_t const q)
	{
		return conjugate(q);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double dot(quatd_t const a, quatd_t const b)
	{
		if consteval
		{
			return (a.x * b.x) + (a.y * b.y) + (a.z * b.z) + (a.w * b.w);
		}

		return hsum(load(&a.x) * load(&b.x));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t normalize(quatd_t const q)
	{
		double const scale = (std::max)({ detail_math::abs(q.x), detail_math::abs(q.y), detail_math::abs(q.z), detail_math::abs(q.w) });
		if (scale <= 0.0)
		{
			return quatd_t::identity();
		}

		quatd_t const scaled{ q.x / scale, q.y / scale, q.z / scale, q.w / scale };
		double const inv = detail_math::rsqrt(dot(scaled, scaled));

		return { scaled.x * inv, scaled.y * inv, scaled.z * inv, scaled.w * inv };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t rotate(quatd_t const q, vec3d_t const v)
	{
		vec3d_t const qv = q.xyz();
		vec3d_t const t	 = cross(qv, v) * 2.0;

		return v + t * q.w + cross(qv, t);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t to_mat3(quatd_t const q)
	{
		double const xx = q.x * q.x;
		double const yy = q.y * q.y;
		double const zz = q.z * q.z;
		double const xy = q.x * q.y;
		double const xz = q.x * q.z;
		double const yz = q.y * q.z;
		double const wx = q.w * q.x;
		double const wy = q.w * q.y;
		double const wz = q.w * q.z;

		return {
			vec3d_t{ 1.0 - (2.0 * (yy + zz)), 2.0 * (xy + wz), 2.0 * (xz - wy) },
			vec3d_t{ 2.0 * (xy - wz), 1.0 - (2.0 * (xx + zz)), 2.0 * (yz + wx) },
			vec3d_t{ 2.0 * (xz + wy), 2.0 * (yz - wx), 1.0 - (2.0 * (xx + yy)) },
		};
	}

	// Rotation as a 4x4 matrix with no translation.
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t to_mat4(quatd_t const q)
	{
		mat3d_t const m = to_mat3(q);

		return {
			vec4d_t{ m[0], 0.0 },
			vec4d_t{ m[1], 0.0 },
			vec4d_t{ m[2], 0.0 },
			vec4d_t{ 0.0, 0.0, 0.0, 1.0 },
		};
	}

	/**
	 * \brief Normalized linear interpolation along the shorter arc.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t nlerp(quatd_t const a, quatd_t b, double const t)
	{
		if (dot(a, b) < 0.0)
		{
			b = { -b.x, -b.y, -b.z, -b.w };
		}

		quatd_t const r{ a.x + ((b.x - a.x) * t), a.y + ((b.y - a.y) * t), a.z + ((b.z - a.z) * t), a.w + ((b.w - a.w) * t) };

		return normalize(r);
	}

	/**
	 * \brief Interpolates at constant angular velocity. Nearly parallel inputs use nlerp because sin(theta) is near zero.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t slerp(quatd_t const a, quatd_t b, double const t)
	{
		double cosTheta = dot(a, b);
		if (cosTheta < 0.0)
		{
			b		 = { -b.x, -b.y, -b.z, -b.w };
			cosTheta = -cosTheta;
		}

		if (cosTheta > 0.9995)
		{
			return nlerp(a, b, t);
		}

		double const theta	  = detail_math::acos(cosTheta);
		double const sinTheta = detail_math::sin(theta);
		double const wa		  = detail_math::sin((1.0 - t) * theta) / sinTheta;
		double const wb		  = detail_math::sin(t * theta) / sinTheta;

		return { (a.x * wa) + (b.x * wb), (a.y * wa) + (b.y * wb), (a.z * wa) + (b.z * wb), (a.w * wa) + (b.w * wb) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t operator+(quatf_t const a, quatf_t const b)
	{
		if consteval
		{
			return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
		}

		quatf_t r;
		store(&r.x, load(&a.x) + load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t operator-(quatf_t const a, quatf_t const b)
	{
		if consteval
		{
			return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };
		}

		quatf_t r;
		store(&r.x, load(&a.x) - load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t operator-(quatf_t const q)
	{
		if consteval
		{
			return { -q.x, -q.y, -q.z, -q.w };
		}

		quatf_t r;
		store(&r.x, -load(&q.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t operator*(quatf_t const q, float const s)
	{
		if consteval
		{
			return { q.x * s, q.y * s, q.z * s, q.w * s };
		}

		quatf_t r;
		store(&r.x, load(&q.x) * broadcast(s));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t operator/(quatf_t const q, float const s)
	{
		if (s == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE((s != 0));
		}

		if consteval
		{
			return { q.x / s, q.y / s, q.z / s, q.w / s };
		}

		quatf_t r;
		store(&r.x, load(&q.x) / broadcast(s));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatf_t operator*(float const s, quatf_t const q)
	{
		return q * s;
	}

	AZO_FORCE_INLINE constexpr quatf_t & operator+=(quatf_t & a, quatf_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr quatf_t & operator-=(quatf_t & a, quatf_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr quatf_t & operator*=(quatf_t & a, float const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr quatf_t & operator/=(quatf_t & a, float const b)
	{
		a = a / b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float length_squared(quatf_t const q)
	{
		return dot(q, q);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float length(quatf_t const q)
	{
		return detail_math::sqrt(dot(q, q));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(quatf_t const q) AZO_NOEXCEPT
	{
		return detail_math::is_finite(q.x) && detail_math::is_finite(q.y) && detail_math::is_finite(q.z) && detail_math::is_finite(q.w);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		quatf_t const a, quatf_t const b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return detail_math::approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.z, b.z, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.w, b.w, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t operator+(quatd_t const a, quatd_t const b)
	{
		if consteval
		{
			return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
		}

		quatd_t r;
		store(&r.x, load(&a.x) + load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t operator-(quatd_t const a, quatd_t const b)
	{
		if consteval
		{
			return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };
		}

		quatd_t r;
		store(&r.x, load(&a.x) - load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t operator-(quatd_t const q)
	{
		if consteval
		{
			return { -q.x, -q.y, -q.z, -q.w };
		}

		quatd_t r;
		store(&r.x, -load(&q.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t operator*(quatd_t const q, double const s)
	{
		if consteval
		{
			return { q.x * s, q.y * s, q.z * s, q.w * s };
		}

		quatd_t r;
		store(&r.x, load(&q.x) * broadcast(s));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t operator/(quatd_t const q, double const s)
	{
		if (s == 0.0) [[unlikely]]
		{
			AZO_ENFORCE((s != 0));
		}

		if consteval
		{
			return { q.x / s, q.y / s, q.z / s, q.w / s };
		}

		quatd_t r;
		store(&r.x, load(&q.x) / broadcast(s));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr quatd_t operator*(double const s, quatd_t const q)
	{
		return q * s;
	}

	AZO_FORCE_INLINE constexpr quatd_t & operator+=(quatd_t & a, quatd_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr quatd_t & operator-=(quatd_t & a, quatd_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr quatd_t & operator*=(quatd_t & a, double const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr quatd_t & operator/=(quatd_t & a, double const b)
	{
		a = a / b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double length_squared(quatd_t const q)
	{
		return dot(q, q);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double length(quatd_t const q)
	{
		return detail_math::sqrt(dot(q, q));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(quatd_t const q) AZO_NOEXCEPT
	{
		return detail_math::is_finite(q.x) && detail_math::is_finite(q.y) && detail_math::is_finite(q.z) && detail_math::is_finite(q.w);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		quatd_t const a, quatd_t const b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return detail_math::approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.z, b.z, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.w, b.w, absoluteTolerance, relativeTolerance);
	}

} // namespace azo::math
