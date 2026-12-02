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
#include "azoth/core/math/vec2.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <utility>

namespace azo::math
{
	/**
	 * \brief Packed xyz components with scalar arithmetic.
	 */
	struct vec3f_t
	{
		float x{ 0.0f };
		float y{ 0.0f };
		float z{ 0.0f };

		constexpr vec3f_t() = default;

		constexpr explicit vec3f_t(vec3d_t const & v) AZO_NOEXCEPT;

		constexpr explicit vec3f_t(float const s) : x(s), y(s), z(s) {}

		constexpr vec3f_t(float const x, float const y, float const z) : x(x), y(y), z(z) {}

		constexpr vec3f_t(vec2f_t const xy, float const z) : x(xy.x), y(xy.y), z(z) {}

		[[nodiscard]] constexpr float & operator[](int const i) &
		{
			AZO_ASSERT(i >= 0 && i < 3);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			default: return z;
			}
		}

		[[nodiscard]] constexpr float const & operator[](int const i) const &
		{
			AZO_ASSERT(i >= 0 && i < 3);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			default: return z;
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

		[[nodiscard]] constexpr vec2f_t xy() const
		{
			return { x, y };
		}
	};

	/**
	 * \brief Packed xyz components with scalar arithmetic.
	 */
	struct vec3d_t
	{
		double x{ 0.0 };
		double y{ 0.0 };
		double z{ 0.0 };

		constexpr vec3d_t() = default;

		constexpr explicit vec3d_t(vec3f_t const & v) AZO_NOEXCEPT;

		constexpr explicit vec3d_t(double const s) : x(s), y(s), z(s) {}

		constexpr vec3d_t(double const x, double const y, double const z) : x(x), y(y), z(z) {}

		constexpr vec3d_t(vec2d_t const xy, double const z) : x(xy.x), y(xy.y), z(z) {}

		[[nodiscard]] constexpr double & operator[](int const i) &
		{
			AZO_ASSERT(i >= 0 && i < 3);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			default: return z;
			}
		}

		[[nodiscard]] constexpr double const & operator[](int const i) const &
		{
			AZO_ASSERT(i >= 0 && i < 3);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			default: return z;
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

		[[nodiscard]] constexpr vec2d_t xy() const
		{
			return { x, y };
		}
	};

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool operator==(vec3f_t const a, vec3f_t const b)
	{
		return a.x == b.x && a.y == b.y && a.z == b.z;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool operator==(vec3d_t const a, vec3d_t const b)
	{
		return a.x == b.x && a.y == b.y && a.z == b.z;
	}
} // namespace azo::math

#include "azoth/core/math/__internal/impl/vec3_conversions.inl"

namespace azo::math
{

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t operator+(vec3f_t const a, vec3f_t const b)
	{
		return { a.x + b.x, a.y + b.y, a.z + b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t operator-(vec3f_t const a, vec3f_t const b)
	{
		return { a.x - b.x, a.y - b.y, a.z - b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t operator*(vec3f_t const a, vec3f_t const b)
	{
		return { a.x * b.x, a.y * b.y, a.z * b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t operator*(vec3f_t const a, float const s)
	{
		return { a.x * s, a.y * s, a.z * s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t operator*(float const s, vec3f_t const a)
	{
		return { a.x * s, a.y * s, a.z * s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t operator/(vec3f_t const a, float const s)
	{
		if (s == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0f));
		}

		return { a.x / s, a.y / s, a.z / s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t operator/(vec3f_t const a, vec3f_t const b)
	{
		if (b.x == 0.0f || b.y == 0.0f || b.z == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0.0f && b.y != 0.0f && b.z != 0.0f);
		}

		return { a.x / b.x, a.y / b.y, a.z / b.z };
	}

	AZO_FORCE_INLINE constexpr vec3f_t & operator+=(vec3f_t & a, vec3f_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3f_t & operator-=(vec3f_t & a, vec3f_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3f_t & operator*=(vec3f_t & a, vec3f_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3f_t & operator*=(vec3f_t & a, float const s)
	{
		a = a * s;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3f_t & operator/=(vec3f_t & a, vec3f_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3f_t & operator/=(vec3f_t & a, float const s)
	{
		a = a / s;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t operator-(vec3f_t const a)
	{
		return { -a.x, -a.y, -a.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float dot(vec3f_t const a, vec3f_t const b)
	{
		return (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t cross(vec3f_t const a, vec3f_t const b)
	{
		return { (a.y * b.z) - (a.z * b.y), (a.z * b.x) - (a.x * b.z), (a.x * b.y) - (a.y * b.x) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float length_squared(vec3f_t const a)
	{
		return dot(a, a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float length(vec3f_t const a)
	{
		return detail_math::sqrt(dot(a, a));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t normalize(vec3f_t const a)
	{
		return detail_math::normalize_vector(a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t (min)(vec3f_t const a, vec3f_t const b)
	{
		return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t (max)(vec3f_t const a, vec3f_t const b)
	{
		return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t lerp(vec3f_t const a, vec3f_t const b, float const t)
	{
		return a + (b - a) * t;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t operator+(vec3d_t const a, vec3d_t const b)
	{
		return { a.x + b.x, a.y + b.y, a.z + b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t operator-(vec3d_t const a, vec3d_t const b)
	{
		return { a.x - b.x, a.y - b.y, a.z - b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t operator*(vec3d_t const a, vec3d_t const b)
	{
		return { a.x * b.x, a.y * b.y, a.z * b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t operator*(vec3d_t const a, double const s)
	{
		return { a.x * s, a.y * s, a.z * s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t operator*(double const s, vec3d_t const a)
	{
		return { a.x * s, a.y * s, a.z * s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t operator/(vec3d_t const a, double const s)
	{
		if (s == 0.0) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0));
		}

		return { a.x / s, a.y / s, a.z / s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t operator/(vec3d_t const a, vec3d_t const b)
	{
		if (b.x == 0.0 || b.y == 0.0 || b.z == 0.0) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0.0 && b.y != 0.0 && b.z != 0.0);
		}

		return { a.x / b.x, a.y / b.y, a.z / b.z };
	}

	AZO_FORCE_INLINE constexpr vec3d_t & operator+=(vec3d_t & a, vec3d_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3d_t & operator-=(vec3d_t & a, vec3d_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3d_t & operator*=(vec3d_t & a, vec3d_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3d_t & operator*=(vec3d_t & a, double const s)
	{
		a = a * s;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3d_t & operator/=(vec3d_t & a, vec3d_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec3d_t & operator/=(vec3d_t & a, double const s)
	{
		a = a / s;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t operator-(vec3d_t const a)
	{
		return { -a.x, -a.y, -a.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double dot(vec3d_t const a, vec3d_t const b)
	{
		return (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t cross(vec3d_t const a, vec3d_t const b)
	{
		return { (a.y * b.z) - (a.z * b.y), (a.z * b.x) - (a.x * b.z), (a.x * b.y) - (a.y * b.x) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double length_squared(vec3d_t const a)
	{
		return dot(a, a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double length(vec3d_t const a)
	{
		return detail_math::sqrt(dot(a, a));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t normalize(vec3d_t const a)
	{
		return detail_math::normalize_vector(a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t (min)(vec3d_t const a, vec3d_t const b)
	{
		return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t (max)(vec3d_t const a, vec3d_t const b)
	{
		return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t lerp(vec3d_t const a, vec3d_t const b, double const t)
	{
		return a + (b - a) * t;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float distance_squared(vec3f_t const a, vec3f_t const b)
	{
		return length_squared(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float distance(vec3f_t const a, vec3f_t const b)
	{
		return length(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t clamp(vec3f_t const v, vec3f_t const lo, vec3f_t const hi)
	{
		return (min)((max)(v, lo), hi);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(vec3f_t const v) AZO_NOEXCEPT
	{
		return detail_math::is_finite(v.x) && detail_math::is_finite(v.y) && detail_math::is_finite(v.z);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		vec3f_t const a, vec3f_t const b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return detail_math::approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.z, b.z, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double distance_squared(vec3d_t const a, vec3d_t const b)
	{
		return length_squared(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double distance(vec3d_t const a, vec3d_t const b)
	{
		return length(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t clamp(vec3d_t const v, vec3d_t const lo, vec3d_t const hi)
	{
		return (min)((max)(v, lo), hi);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(vec3d_t const v) AZO_NOEXCEPT
	{
		return detail_math::is_finite(v.x) && detail_math::is_finite(v.y) && detail_math::is_finite(v.z);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		vec3d_t const a, vec3d_t const b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return detail_math::approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.z, b.z, absoluteTolerance, relativeTolerance);
	}

} // namespace azo::math
