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
#include "azoth/core/math/__detail/matrix_math.hpp"
#include "azoth/core/math/__internal/types/mat3.hpp" // IWYU pragma: export
#include "azoth/core/math/vec3.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include "azoth/core/math/__internal/impl/mat3_conversions.inl"
#include "azoth/core/math/__internal/impl/mat4_conversions.inl"

#include <cstddef>
#include <limits>
#include <optional>

namespace azo::math
{
	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t operator*(mat3f_t const & m, vec3f_t const v)
	{
		return {
			(m[0].x * v.x) + (m[1].x * v.y) + (m[2].x * v.z),
			(m[0].y * v.x) + (m[1].y * v.y) + (m[2].y * v.z),
			(m[0].z * v.x) + (m[1].z * v.y) + (m[2].z * v.z),
		};
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t operator*(mat3f_t const & a, mat3f_t const & b)
	{
		return { a * b[0], a * b[1], a * b[2] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t operator+(mat3f_t const & a, mat3f_t const & b)
	{
		return { a[0] + b[0], a[1] + b[1], a[2] + b[2] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t operator-(mat3f_t const & a, mat3f_t const & b)
	{
		return { a[0] - b[0], a[1] - b[1], a[2] - b[2] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t operator*(mat3f_t const & m, float const s)
	{
		return { m[0] * s, m[1] * s, m[2] * s };
	}

	AZO_FORCE_INLINE constexpr mat3f_t & operator*=(mat3f_t & a, mat3f_t const & b)
	{
		a = a * b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t row(mat3f_t const & m, int const r)
	{
		return { m(r, 0), m(r, 1), m(r, 2) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t transpose(mat3f_t const & m)
	{
		return {
			vec3f_t{ m[0].x, m[1].x, m[2].x },
			vec3f_t{ m[0].y, m[1].y, m[2].y },
			vec3f_t{ m[0].z, m[1].z, m[2].z },
		};
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float determinant(mat3f_t const & m)
	{
		return dot(m[0], cross(m[1], m[2]));
	}

	// Inverse from the adjugate. Cross-products form the cofactor rows.
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t inverse(mat3f_t const & m)
	{
		vec3f_t const r0 = cross(m[1], m[2]);
		float const det	 = dot(m[0], r0);
		if (det == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE((det != 0.0f));
		}

		vec3f_t const r1 = cross(m[2], m[0]);
		vec3f_t const r2 = cross(m[0], m[1]);
		float const inv	 = 1.0f / det;

		return {
			vec3f_t{ r0.x, r1.x, r2.x } * inv,
			vec3f_t{ r0.y, r1.y, r2.y } * inv,
			vec3f_t{ r0.z, r1.z, r2.z } * inv,
		};
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t operator*(mat3d_t const & m, vec3d_t const v)
	{
		return {
			(m[0].x * v.x) + (m[1].x * v.y) + (m[2].x * v.z),
			(m[0].y * v.x) + (m[1].y * v.y) + (m[2].y * v.z),
			(m[0].z * v.x) + (m[1].z * v.y) + (m[2].z * v.z),
		};
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t operator*(mat3d_t const & a, mat3d_t const & b)
	{
		return { a * b[0], a * b[1], a * b[2] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t operator+(mat3d_t const & a, mat3d_t const & b)
	{
		return { a[0] + b[0], a[1] + b[1], a[2] + b[2] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t operator-(mat3d_t const & a, mat3d_t const & b)
	{
		return { a[0] - b[0], a[1] - b[1], a[2] - b[2] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t operator*(mat3d_t const & m, double const s)
	{
		return { m[0] * s, m[1] * s, m[2] * s };
	}

	AZO_FORCE_INLINE constexpr mat3d_t & operator*=(mat3d_t & a, mat3d_t const & b)
	{
		a = a * b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t row(mat3d_t const & m, int const r)
	{
		return { m(r, 0), m(r, 1), m(r, 2) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t transpose(mat3d_t const & m)
	{
		return {
			vec3d_t{ m[0].x, m[1].x, m[2].x },
			vec3d_t{ m[0].y, m[1].y, m[2].y },
			vec3d_t{ m[0].z, m[1].z, m[2].z },
		};
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double determinant(mat3d_t const & m)
	{
		return dot(m[0], cross(m[1], m[2]));
	}

	// Inverse from the adjugate. Cross-products form the cofactor rows.
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t inverse(mat3d_t const & m)
	{
		vec3d_t const r0 = cross(m[1], m[2]);
		double const det = dot(m[0], r0);
		if (det == 0.0) [[unlikely]]
		{
			AZO_ENFORCE((det != 0.0));
		}

		vec3d_t const r1 = cross(m[2], m[0]);
		vec3d_t const r2 = cross(m[0], m[1]);
		double const inv = 1.0 / det;

		return {
			vec3d_t{ r0.x, r1.x, r2.x } * inv,
			vec3d_t{ r0.y, r1.y, r2.y } * inv,
			vec3d_t{ r0.z, r1.z, r2.z } * inv,
		};
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t operator-(mat3f_t const & m)
	{
		return { -m[0], -m[1], -m[2] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t operator*(float const s, mat3f_t const & m)
	{
		return m * s;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t operator/(mat3f_t const & m, float const s)
	{
		if (s == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0f));
		}

		return {
			vec3f_t{ m[0].x / s, m[0].y / s, m[0].z / s },
			vec3f_t{ m[1].x / s, m[1].y / s, m[1].z / s },
			vec3f_t{ m[2].x / s, m[2].y / s, m[2].z / s },
		};
	}

	AZO_FORCE_INLINE constexpr mat3f_t & operator+=(mat3f_t & a, mat3f_t const & b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat3f_t & operator-=(mat3f_t & a, mat3f_t const & b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat3f_t & operator*=(mat3f_t & a, float const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat3f_t & operator/=(mat3f_t & a, float const b)
	{
		a = a / b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(mat3f_t const & m) AZO_NOEXCEPT
	{
		return is_finite(m[0]) && is_finite(m[1]) && is_finite(m[2]);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		mat3f_t const & a, mat3f_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a[0], b[0], absoluteTolerance, relativeTolerance) && approx_equal(a[1], b[1], absoluteTolerance, relativeTolerance) &&
			   approx_equal(a[2], b[2], absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] constexpr std::optional<mat3f_t> try_inverse(mat3f_t const & m, float const relativeTolerance = std::numeric_limits<float>::epsilon() * 3)
	{
		return detail_math::try_inverse<3>(m, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3f_t inverse_transpose(mat3f_t const & m)
	{
		vec3f_t const r0 = cross(m[1], m[2]);
		float const det	 = dot(m[0], r0);
		if (det == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE((det != 0.0f));
		}

		vec3f_t const r1 = cross(m[2], m[0]);
		vec3f_t const r2 = cross(m[0], m[1]);
		float const inv	 = 1.0f / det;

		return {
			r0 * inv,
			r1 * inv,
			r2 * inv,
		};
	}

	[[nodiscard]] inline mat4f_t to_mat4(mat3f_t const & m) AZO_NOEXCEPT
	{
		return mat4f_t{ m };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float const * data_ptr(mat3f_t const & m)
	{
		return &m[0].x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t operator-(mat3d_t const & m)
	{
		return { -m[0], -m[1], -m[2] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t operator*(double const s, mat3d_t const & m)
	{
		return m * s;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t operator/(mat3d_t const & m, double const s)
	{
		if (s == 0.0) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0));
		}

		return {
			vec3d_t{ m[0].x / s, m[0].y / s, m[0].z / s },
			vec3d_t{ m[1].x / s, m[1].y / s, m[1].z / s },
			vec3d_t{ m[2].x / s, m[2].y / s, m[2].z / s },
		};
	}

	AZO_FORCE_INLINE constexpr mat3d_t & operator+=(mat3d_t & a, mat3d_t const & b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat3d_t & operator-=(mat3d_t & a, mat3d_t const & b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat3d_t & operator*=(mat3d_t & a, double const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat3d_t & operator/=(mat3d_t & a, double const b)
	{
		a = a / b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(mat3d_t const & m) AZO_NOEXCEPT
	{
		return is_finite(m[0]) && is_finite(m[1]) && is_finite(m[2]);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		mat3d_t const & a, mat3d_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a[0], b[0], absoluteTolerance, relativeTolerance) && approx_equal(a[1], b[1], absoluteTolerance, relativeTolerance) &&
			   approx_equal(a[2], b[2], absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] constexpr std::optional<mat3d_t> try_inverse(mat3d_t const & m, double const relativeTolerance = std::numeric_limits<double>::epsilon() * 3)
	{
		return detail_math::try_inverse<3>(m, relativeTolerance);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat3d_t inverse_transpose(mat3d_t const & m)
	{
		vec3d_t const r0 = cross(m[1], m[2]);
		double const det = dot(m[0], r0);
		if (det == 0.0) [[unlikely]]
		{
			AZO_ENFORCE((det != 0.0));
		}

		vec3d_t const r1 = cross(m[2], m[0]);
		vec3d_t const r2 = cross(m[0], m[1]);
		double const inv = 1.0 / det;

		return {
			r0 * inv,
			r1 * inv,
			r2 * inv,
		};
	}

	[[nodiscard]] inline mat4d_t to_mat4(mat3d_t const & m) AZO_NOEXCEPT
	{
		return mat4d_t{ m };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double const * data_ptr(mat3d_t const & m)
	{
		return &m[0].x;
	}

} // namespace azo::math
