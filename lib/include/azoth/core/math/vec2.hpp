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
#include "azoth/base/pp/noexcept.hpp"


#include <utility>

namespace azo::math
{
	struct vec2f_t
	{
		float x{ 0.0f };
		float y{ 0.0f };

		constexpr vec2f_t() = default;

		constexpr explicit vec2f_t(vec2d_t const & v) AZO_NOEXCEPT;

		constexpr explicit vec2f_t(float const s) : x(s), y(s) {}

		constexpr vec2f_t(float const x, float const y) : x(x), y(y) {}

		[[nodiscard]] constexpr float & operator[](int const i) &
		{
			AZO_ASSERT(i >= 0 && i < 2);

			return i == 0 ? x : y;
		}

		[[nodiscard]] constexpr float const & operator[](int const i) const &
		{
			AZO_ASSERT(i >= 0 && i < 2);

			return i == 0 ? x : y;
		}

		[[nodiscard]] constexpr float && operator[](int const i) &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] constexpr float const && operator[](int const i) const &&
		{
			return std::move((*this)[i]);
		}
	};

	struct vec2d_t
	{
		double x{ 0.0 };
		double y{ 0.0 };

		constexpr vec2d_t() = default;

		constexpr explicit vec2d_t(vec2f_t const & v) AZO_NOEXCEPT;

		constexpr explicit vec2d_t(double const s) : x(s), y(s) {}

		constexpr vec2d_t(double const x, double const y) : x(x), y(y) {}

		[[nodiscard]] constexpr double & operator[](int const i) &
		{
			AZO_ASSERT(i >= 0 && i < 2);

			return i == 0 ? x : y;
		}

		[[nodiscard]] constexpr double const & operator[](int const i) const &
		{
			AZO_ASSERT(i >= 0 && i < 2);

			return i == 0 ? x : y;
		}

		[[nodiscard]] constexpr double && operator[](int const i) &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] constexpr double const && operator[](int const i) const &&
		{
			return std::move((*this)[i]);
		}
	};

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool operator==(vec2f_t const a, vec2f_t const b)
	{
		return a.x == b.x && a.y == b.y;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool operator==(vec2d_t const a, vec2d_t const b)
	{
		return a.x == b.x && a.y == b.y;
	}
} // namespace azo::math

#include "azoth/core/math/__internal/impl/vec2_conversions.inl"

namespace azo::math
{

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t operator+(vec2f_t const a, vec2f_t const b)
	{
		return { a.x + b.x, a.y + b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t operator-(vec2f_t const a, vec2f_t const b)
	{
		return { a.x - b.x, a.y - b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t operator*(vec2f_t const a, vec2f_t const b)
	{
		return { a.x * b.x, a.y * b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t operator*(vec2f_t const a, float const s)
	{
		return { a.x * s, a.y * s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t operator*(float const s, vec2f_t const a)
	{
		return { a.x * s, a.y * s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t operator/(vec2f_t const a, float const s)
	{
		if (s == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0f));
		}

		return { a.x / s, a.y / s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t operator/(vec2f_t const a, vec2f_t const b)
	{
		if (b.x == 0.0f || b.y == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0.0f && b.y != 0.0f);
		}

		return { a.x / b.x, a.y / b.y };
	}

	AZO_FORCE_INLINE constexpr vec2f_t & operator+=(vec2f_t & a, vec2f_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2f_t & operator-=(vec2f_t & a, vec2f_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2f_t & operator*=(vec2f_t & a, vec2f_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2f_t & operator*=(vec2f_t & a, float const s)
	{
		a = a * s;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2f_t & operator/=(vec2f_t & a, vec2f_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2f_t & operator/=(vec2f_t & a, float const s)
	{
		a = a / s;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t operator-(vec2f_t const a)
	{
		return { -a.x, -a.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float dot(vec2f_t const a, vec2f_t const b)
	{
		return (a.x * b.x) + (a.y * b.y);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float length_squared(vec2f_t const a)
	{
		return dot(a, a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float length(vec2f_t const a)
	{
		return detail_math::sqrt(dot(a, a));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t normalize(vec2f_t const a)
	{
		return detail_math::normalize_vector(a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t operator+(vec2d_t const a, vec2d_t const b)
	{
		return { a.x + b.x, a.y + b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t operator-(vec2d_t const a, vec2d_t const b)
	{
		return { a.x - b.x, a.y - b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t operator*(vec2d_t const a, vec2d_t const b)
	{
		return { a.x * b.x, a.y * b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t operator*(vec2d_t const a, double const s)
	{
		return { a.x * s, a.y * s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t operator*(double const s, vec2d_t const a)
	{
		return { a.x * s, a.y * s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t operator/(vec2d_t const a, double const s)
	{
		if (s == 0.0) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0));
		}

		return { a.x / s, a.y / s };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t operator/(vec2d_t const a, vec2d_t const b)
	{
		if (b.x == 0.0 || b.y == 0.0) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0.0 && b.y != 0.0);
		}

		return { a.x / b.x, a.y / b.y };
	}

	AZO_FORCE_INLINE constexpr vec2d_t & operator+=(vec2d_t & a, vec2d_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2d_t & operator-=(vec2d_t & a, vec2d_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2d_t & operator*=(vec2d_t & a, vec2d_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2d_t & operator*=(vec2d_t & a, double const s)
	{
		a = a * s;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2d_t & operator/=(vec2d_t & a, vec2d_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec2d_t & operator/=(vec2d_t & a, double const s)
	{
		a = a / s;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t operator-(vec2d_t const a)
	{
		return { -a.x, -a.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double dot(vec2d_t const a, vec2d_t const b)
	{
		return (a.x * b.x) + (a.y * b.y);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double length_squared(vec2d_t const a)
	{
		return dot(a, a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double length(vec2d_t const a)
	{
		return detail_math::sqrt(dot(a, a));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t normalize(vec2d_t const a)
	{
		return detail_math::normalize_vector(a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t (min)(vec2f_t const a, vec2f_t const b)
	{
		return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t (max)(vec2f_t const a, vec2f_t const b)
	{
		return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t lerp(vec2f_t const a, vec2f_t const b, float const t)
	{
		return a + (b - a) * t;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float distance_squared(vec2f_t const a, vec2f_t const b)
	{
		return length_squared(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float distance(vec2f_t const a, vec2f_t const b)
	{
		return length(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t clamp(vec2f_t const v, vec2f_t const lo, vec2f_t const hi)
	{
		return (min)((max)(v, lo), hi);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(vec2f_t const v) AZO_NOEXCEPT
	{
		return detail_math::is_finite(v.x) && detail_math::is_finite(v.y);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		vec2f_t const a, vec2f_t const b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return detail_math::approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t (min)(vec2d_t const a, vec2d_t const b)
	{
		return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t (max)(vec2d_t const a, vec2d_t const b)
	{
		return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t lerp(vec2d_t const a, vec2d_t const b, double const t)
	{
		return a + (b - a) * t;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double distance_squared(vec2d_t const a, vec2d_t const b)
	{
		return length_squared(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double distance(vec2d_t const a, vec2d_t const b)
	{
		return length(b - a);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2d_t clamp(vec2d_t const v, vec2d_t const lo, vec2d_t const hi)
	{
		return (min)((max)(v, lo), hi);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(vec2d_t const v) AZO_NOEXCEPT
	{
		return detail_math::is_finite(v.x) && detail_math::is_finite(v.y);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		vec2d_t const a, vec2d_t const b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return detail_math::approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) &&
			   detail_math::approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance);
	}

} // namespace azo::math
