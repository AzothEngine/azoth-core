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
#include "azoth/core/math/simd/vec4d_simd.hpp"
#include "azoth/core/math/simd/vec4f_simd.hpp"
#include "azoth/core/math/vec2.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/base/pp/noexcept.hpp"


#include <utility>

namespace azo::math
{
	/**
	 * \brief Vector-aligned xyzw. Add and subtract and multiply use SIMD at run time and scalars in constant evaluation.
	 */
	struct alignas(16) vec4f_t
	{
		float x{ 0.0f };
		float y{ 0.0f };
		float z{ 0.0f };
		float w{ 0.0f };

		constexpr vec4f_t() = default;

		constexpr explicit vec4f_t(vec4d_t const & v) AZO_NOEXCEPT;

		constexpr explicit vec4f_t(float const s) : x(s), y(s), z(s), w(s) {}

		constexpr vec4f_t(float const x, float const y, float const z, float const w) : x(x), y(y), z(z), w(w) {}

		constexpr vec4f_t(vec3f_t const xyz, float const w) : x(xyz.x), y(xyz.y), z(xyz.z), w(w) {}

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

		[[nodiscard]] constexpr vec3f_t xyz() const
		{
			return { x, y, z };
		}

		[[nodiscard]] constexpr vec2f_t xy() const
		{
			return { x, y };
		}
	};

	/**
	 * \brief Vector-aligned xyzw. Add and subtract and multiply use SIMD at run time and scalars in constant evaluation.
	 */
	struct alignas(32) vec4d_t
	{
		double x{ 0.0 };
		double y{ 0.0 };
		double z{ 0.0 };
		double w{ 0.0 };

		constexpr vec4d_t() = default;

		constexpr explicit vec4d_t(vec4f_t const & v) AZO_NOEXCEPT;

		constexpr explicit vec4d_t(double const s) : x(s), y(s), z(s), w(s) {}

		constexpr vec4d_t(double const x, double const y, double const z, double const w) : x(x), y(y), z(z), w(w) {}

		constexpr vec4d_t(vec3d_t const xyz, double const w) : x(xyz.x), y(xyz.y), z(xyz.z), w(w) {}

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

		[[nodiscard]] constexpr vec3d_t xyz() const
		{
			return { x, y, z };
		}

		[[nodiscard]] constexpr vec2d_t xy() const
		{
			return { x, y };
		}
	};

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool operator==(vec4f_t const a, vec4f_t const b)
	{
		return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool operator==(vec4d_t const a, vec4d_t const b)
	{
		return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
	}
} // namespace azo::math

#include "azoth/core/math/__internal/impl/vec4_conversions.inl"

namespace azo::math
{

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t operator+(vec4f_t const a, vec4f_t const b)
	{
		if consteval
		{
			return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
		}

		vec4f_t r;
		store(&r.x, load(&a.x) + load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t operator-(vec4f_t const a, vec4f_t const b)
	{
		if consteval
		{
			return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };
		}

		vec4f_t r;
		store(&r.x, load(&a.x) - load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t operator*(vec4f_t const a, vec4f_t const b)
	{
		if consteval
		{
			return { a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w };
		}

		vec4f_t r;
		store(&r.x, load(&a.x) * load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t operator*(vec4f_t const a, float const s)
	{
		if consteval
		{
			return { a.x * s, a.y * s, a.z * s, a.w * s };
		}

		vec4f_t r;
		store(&r.x, load(&a.x) * broadcast(s));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t operator*(float const s, vec4f_t const a)
	{
		return a * s;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t operator/(vec4f_t const a, float const s)
	{
		if (s == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0f));
		}

		if consteval
		{
			return { a.x / s, a.y / s, a.z / s, a.w / s };
		}

		vec4f_t r;
		store(&r.x, load(&a.x) / broadcast(s));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t operator/(vec4f_t const a, vec4f_t const b)
	{
		if (b.x == 0.0f || b.y == 0.0f || b.z == 0.0f || b.w == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0.0f && b.y != 0.0f && b.z != 0.0f && b.w != 0.0f);
		}

		if consteval
		{
			return { a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w };
		}

		vec4f_t r;
		store(&r.x, load(&a.x) / load(&b.x));

		return r;
	}

	AZO_FORCE_INLINE constexpr vec4f_t & operator+=(vec4f_t & a, vec4f_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4f_t & operator-=(vec4f_t & a, vec4f_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4f_t & operator*=(vec4f_t & a, vec4f_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4f_t & operator*=(vec4f_t & a, float const s)
	{
		a = a * s;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4f_t & operator/=(vec4f_t & a, vec4f_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4f_t & operator/=(vec4f_t & a, float const s)
	{
		a = a / s;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t operator-(vec4f_t const a)
	{
		if consteval
		{
			return { -a.x, -a.y, -a.z, -a.w };
		}

		vec4f_t r;
		store(&r.x, -load(&a.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float dot(vec4f_t const a, vec4f_t const b)
	{
		if consteval
		{
			return (a.x * b.x) + (a.y * b.y) + (a.z * b.z) + (a.w * b.w);
		}

		return hsum(load(&a.x) * load(&b.x));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float length_squared(vec4f_t const a)
	{
		return dot(a, a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float length(vec4f_t const a)
	{
		return detail_math::sqrt(dot(a, a));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t normalize(vec4f_t const a)
	{
		return detail_math::normalize_vector(a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t lerp(vec4f_t const a, vec4f_t const b, float const t)
	{
		return a + (b - a) * t;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t operator+(vec4d_t const a, vec4d_t const b)
	{
		if consteval
		{
			return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
		}

		vec4d_t r;
		store(&r.x, load(&a.x) + load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t operator-(vec4d_t const a, vec4d_t const b)
	{
		if consteval
		{
			return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };
		}

		vec4d_t r;
		store(&r.x, load(&a.x) - load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t operator*(vec4d_t const a, vec4d_t const b)
	{
		if consteval
		{
			return { a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w };
		}

		vec4d_t r;
		store(&r.x, load(&a.x) * load(&b.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t operator*(vec4d_t const a, double const s)
	{
		if consteval
		{
			return { a.x * s, a.y * s, a.z * s, a.w * s };
		}

		vec4d_t r;
		store(&r.x, load(&a.x) * broadcast(s));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t operator*(double const s, vec4d_t const a)
	{
		return a * s;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t operator/(vec4d_t const a, double const s)
	{
		if (s == 0.0) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0));
		}

		if consteval
		{
			return { a.x / s, a.y / s, a.z / s, a.w / s };
		}

		vec4d_t r;
		store(&r.x, load(&a.x) / broadcast(s));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t operator/(vec4d_t const a, vec4d_t const b)
	{
		if (b.x == 0.0 || b.y == 0.0 || b.z == 0.0 || b.w == 0.0) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0.0 && b.y != 0.0 && b.z != 0.0 && b.w != 0.0);
		}

		if consteval
		{
			return { a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w };
		}

		vec4d_t r;
		store(&r.x, load(&a.x) / load(&b.x));

		return r;
	}

	AZO_FORCE_INLINE constexpr vec4d_t & operator+=(vec4d_t & a, vec4d_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4d_t & operator-=(vec4d_t & a, vec4d_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4d_t & operator*=(vec4d_t & a, vec4d_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4d_t & operator*=(vec4d_t & a, double const s)
	{
		a = a * s;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4d_t & operator/=(vec4d_t & a, vec4d_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4d_t & operator/=(vec4d_t & a, double const s)
	{
		a = a / s;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t operator-(vec4d_t const a)
	{
		if consteval
		{
			return { -a.x, -a.y, -a.z, -a.w };
		}

		vec4d_t r;
		store(&r.x, -load(&a.x));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double dot(vec4d_t const a, vec4d_t const b)
	{
		if consteval
		{
			return (a.x * b.x) + (a.y * b.y) + (a.z * b.z) + (a.w * b.w);
		}

		return hsum(load(&a.x) * load(&b.x));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double length_squared(vec4d_t const a)
	{
		return dot(a, a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double length(vec4d_t const a)
	{
		return detail_math::sqrt(dot(a, a));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t normalize(vec4d_t const a)
	{
		return detail_math::normalize_vector(a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t lerp(vec4d_t const a, vec4d_t const b, double const t)
	{
		return a + (b - a) * t;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t (min)(vec4f_t const a, vec4f_t const b)
	{
		if consteval
		{
			return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z, a.w < b.w ? a.w : b.w };
		}

		vec4f_t r;
		store(&r.x, (min)(load(&a.x), load(&b.x)));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t (max)(vec4f_t const a, vec4f_t const b)
	{
		if consteval
		{
			return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z, a.w > b.w ? a.w : b.w };
		}

		vec4f_t r;
		store(&r.x, (max)(load(&a.x), load(&b.x)));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float distance_squared(vec4f_t const a, vec4f_t const b)
	{
		return length_squared(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float distance(vec4f_t const a, vec4f_t const b)
	{
		return length(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t clamp(vec4f_t const v, vec4f_t const lo, vec4f_t const hi)
	{
		return (min)((max)(v, lo), hi);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(vec4f_t const v) AZO_NOEXCEPT
	{
		return detail_math::is_finite(v.x) && detail_math::is_finite(v.y) && detail_math::is_finite(v.z) && detail_math::is_finite(v.w);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		vec4f_t const a, vec4f_t const b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return detail_math::approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.z, b.z, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.w, b.w, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t (min)(vec4d_t const a, vec4d_t const b)
	{
		if consteval
		{
			return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z, a.w < b.w ? a.w : b.w };
		}

		vec4d_t r;
		store(&r.x, (min)(load(&a.x), load(&b.x)));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t (max)(vec4d_t const a, vec4d_t const b)
	{
		if consteval
		{
			return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z, a.w > b.w ? a.w : b.w };
		}

		vec4d_t r;
		store(&r.x, (max)(load(&a.x), load(&b.x)));

		return r;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double distance_squared(vec4d_t const a, vec4d_t const b)
	{
		return length_squared(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double distance(vec4d_t const a, vec4d_t const b)
	{
		return length(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t clamp(vec4d_t const v, vec4d_t const lo, vec4d_t const hi)
	{
		return (min)((max)(v, lo), hi);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(vec4d_t const v) AZO_NOEXCEPT
	{
		return detail_math::is_finite(v.x) && detail_math::is_finite(v.y) && detail_math::is_finite(v.z) && detail_math::is_finite(v.w);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		vec4d_t const a, vec4d_t const b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return detail_math::approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.z, b.z, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.w, b.w, absoluteTolerance, relativeTolerance);
	}

} // namespace azo::math
