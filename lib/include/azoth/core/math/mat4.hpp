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
#include "azoth/core/math/__detail/mat4_inverse.hpp"
#include "azoth/core/math/__detail/matrix_math.hpp"
#include "azoth/core/math/__internal/types/mat4.hpp" // IWYU pragma: export
#include "azoth/core/math/mat3.hpp"
#include "azoth/core/math/simd/mat4f_simd.hpp"
#include "azoth/core/math/simd/vec4d_simd.hpp"
#include "azoth/core/math/simd/vec4f_simd.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/core/math/vec4.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include "azoth/core/math/__internal/impl/mat4_conversions.inl"

#include <cstddef>
#include <limits>
#include <optional>

namespace azo::math
{
	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t operator*(mat4f_t const & m, vec4f_t const v)
	{
		if consteval
		{
			return {
				(m[0].x * v.x) + (m[1].x * v.y) + (m[2].x * v.z) + (m[3].x * v.w),
				(m[0].y * v.x) + (m[1].y * v.y) + (m[2].y * v.z) + (m[3].y * v.w),
				(m[0].z * v.x) + (m[1].z * v.y) + (m[2].z * v.z) + (m[3].z * v.w),
				(m[0].w * v.x) + (m[1].w * v.y) + (m[2].w * v.z) + (m[3].w * v.w),
			};
		}

		auto r = load(&m[0].x) * broadcast(v.x);
		r	   = mul_add(load(&m[1].x), broadcast(v.y), r);
		r	   = mul_add(load(&m[2].x), broadcast(v.z), r);
		r	   = mul_add(load(&m[3].x), broadcast(v.w), r);

		vec4f_t out;
		store(&out.x, r);

		return out;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t operator*(mat4f_t const & a, mat4f_t const & b)
	{
		// In a * b the vector gets b first.
		if !consteval
		{
			mat4f_t out;
			mul_mat4(&a[0].x, &b[0].x, &out[0].x);
			return out;
		}

		return { a * b[0], a * b[1], a * b[2], a * b[3] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t operator+(mat4f_t const & a, mat4f_t const & b)
	{
		return { a[0] + b[0], a[1] + b[1], a[2] + b[2], a[3] + b[3] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t operator-(mat4f_t const & a, mat4f_t const & b)
	{
		return { a[0] - b[0], a[1] - b[1], a[2] - b[2], a[3] - b[3] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t operator*(mat4f_t const & m, float const s)
	{
		return { m[0] * s, m[1] * s, m[2] * s, m[3] * s };
	}

	AZO_FORCE_INLINE constexpr mat4f_t & operator*=(mat4f_t & a, mat4f_t const & b)
	{
		a = a * b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t row(mat4f_t const & m, int const r)
	{
		return { m(r, 0), m(r, 1), m(r, 2), m(r, 3) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t transpose(mat4f_t const & m)
	{
		if consteval
		{
			return {
				vec4f_t{ m[0].x, m[1].x, m[2].x, m[3].x },
				vec4f_t{ m[0].y, m[1].y, m[2].y, m[3].y },
				vec4f_t{ m[0].z, m[1].z, m[2].z, m[3].z },
				vec4f_t{ m[0].w, m[1].w, m[2].w, m[3].w },
			};
		}

		vec4f_simd_t const c0 = load(&m[0].x);
		vec4f_simd_t const c1 = load(&m[1].x);
		vec4f_simd_t const c2 = load(&m[2].x);
		vec4f_simd_t const c3 = load(&m[3].x);

		vec4f_simd_t const t0 = shuffle<0, 1, 0, 1>(c0, c1);
		vec4f_simd_t const t1 = shuffle<2, 3, 2, 3>(c0, c1);
		vec4f_simd_t const t2 = shuffle<0, 1, 0, 1>(c2, c3);
		vec4f_simd_t const t3 = shuffle<2, 3, 2, 3>(c2, c3);

		mat4f_t out;
		store(&out[0].x, shuffle<0, 2, 0, 2>(t0, t2));
		store(&out[1].x, shuffle<1, 3, 1, 3>(t0, t2));
		store(&out[2].x, shuffle<0, 2, 0, 2>(t1, t3));
		store(&out[3].x, shuffle<1, 3, 1, 3>(t1, t3));

		return out;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t translation(vec3f_t const t)
	{
		// The last column moves points (w = 1) but not directions (w = 0).
		return { vec4f_t{ 1, 0, 0, 0 }, vec4f_t{ 0, 1, 0, 0 }, vec4f_t{ 0, 0, 1, 0 }, vec4f_t{ t.x, t.y, t.z, 1 } };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t scale(vec3f_t const s)
	{
		return { vec4f_t{ s.x, 0, 0, 0 }, vec4f_t{ 0, s.y, 0, 0 }, vec4f_t{ 0, 0, s.z, 0 }, vec4f_t{ 0, 0, 0, 1 } };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t operator*(mat4d_t const & m, vec4d_t const v)
	{
		if consteval
		{
			return {
				(m[0].x * v.x) + (m[1].x * v.y) + (m[2].x * v.z) + (m[3].x * v.w),
				(m[0].y * v.x) + (m[1].y * v.y) + (m[2].y * v.z) + (m[3].y * v.w),
				(m[0].z * v.x) + (m[1].z * v.y) + (m[2].z * v.z) + (m[3].z * v.w),
				(m[0].w * v.x) + (m[1].w * v.y) + (m[2].w * v.z) + (m[3].w * v.w),
			};
		}

		auto r = load(&m[0].x) * broadcast(v.x);
		r	   = mul_add(load(&m[1].x), broadcast(v.y), r);
		r	   = mul_add(load(&m[2].x), broadcast(v.z), r);
		r	   = mul_add(load(&m[3].x), broadcast(v.w), r);

		vec4d_t out;
		store(&out.x, r);

		return out;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t operator*(mat4d_t const & a, mat4d_t const & b)
	{
		// In a * b the vector gets b first.
		if consteval
		{
			return { a * b[0], a * b[1], a * b[2], a * b[3] };
		}

		vec4d_simd_t const a0 = load(&a[0].x);
		vec4d_simd_t const a1 = load(&a[1].x);
		vec4d_simd_t const a2 = load(&a[2].x);
		vec4d_simd_t const a3 = load(&a[3].x);

		mat4d_t out;
		for (int column = 0; column < 4; ++column)
		{
			vec4d_t const & bc = b[column];
			vec4d_simd_t r	   = a0 * broadcast(bc.x);
			r				   = mul_add(a1, broadcast(bc.y), r);
			r				   = mul_add(a2, broadcast(bc.z), r);
			r				   = mul_add(a3, broadcast(bc.w), r);
			store(&out[column].x, r);
		}

		return out;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t operator+(mat4d_t const & a, mat4d_t const & b)
	{
		return { a[0] + b[0], a[1] + b[1], a[2] + b[2], a[3] + b[3] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t operator-(mat4d_t const & a, mat4d_t const & b)
	{
		return { a[0] - b[0], a[1] - b[1], a[2] - b[2], a[3] - b[3] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t operator*(mat4d_t const & m, double const s)
	{
		return { m[0] * s, m[1] * s, m[2] * s, m[3] * s };
	}

	AZO_FORCE_INLINE constexpr mat4d_t & operator*=(mat4d_t & a, mat4d_t const & b)
	{
		a = a * b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4d_t row(mat4d_t const & m, int const r)
	{
		return { m(r, 0), m(r, 1), m(r, 2), m(r, 3) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t transpose(mat4d_t const & m)
	{
		return {
			vec4d_t{ m[0].x, m[1].x, m[2].x, m[3].x },
			vec4d_t{ m[0].y, m[1].y, m[2].y, m[3].y },
			vec4d_t{ m[0].z, m[1].z, m[2].z, m[3].z },
			vec4d_t{ m[0].w, m[1].w, m[2].w, m[3].w },
		};
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t translation(vec3d_t const t)
	{
		// The last column moves points (w = 1) but not directions (w = 0).
		return { vec4d_t{ 1, 0, 0, 0 }, vec4d_t{ 0, 1, 0, 0 }, vec4d_t{ 0, 0, 1, 0 }, vec4d_t{ t.x, t.y, t.z, 1 } };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t scale(vec3d_t const s)
	{
		return { vec4d_t{ s.x, 0, 0, 0 }, vec4d_t{ 0, s.y, 0, 0 }, vec4d_t{ 0, 0, s.z, 0 }, vec4d_t{ 0, 0, 0, 1 } };
	}

	// Cofactor inverse. Rigid and affine matrices have cheaper inverses.
	namespace detail_math
	{
		template <class Scalar>
		struct column_pair_minors
		{
			Scalar xy;
			Scalar xz;
			Scalar xw;
			Scalar yz;
			Scalar yw;
			Scalar zw;
		};

		template <class Column>
		[[nodiscard]] constexpr auto column_minors(Column const & a, Column const & b)
		{
			return column_pair_minors{
				(a.x * b.y) - (a.y * b.x),
				(a.x * b.z) - (a.z * b.x),
				(a.x * b.w) - (a.w * b.x),
				(a.y * b.z) - (a.z * b.y),
				(a.y * b.w) - (a.w * b.y),
				(a.z * b.w) - (a.w * b.z),
			};
		}

		template <class Scalar>
		[[nodiscard]] constexpr Scalar determinant_from_minors(column_pair_minors<Scalar> const & lo, column_pair_minors<Scalar> const & hi)
		{
			return (lo.xy * hi.zw) - (lo.xz * hi.yw) + (lo.xw * hi.yz) + (lo.yz * hi.xw) - (lo.yw * hi.xz) + (lo.zw * hi.xy);
		}

		template <bool CheckDeterminant, class Matrix>
		[[nodiscard]] constexpr Matrix inverse_transpose_scalar(Matrix const & m)
		{
			auto const & c0 = m[0];
			auto const & c1 = m[1];
			auto const & c2 = m[2];
			auto const & c3 = m[3];
			auto const lo = column_minors(c0, c1);
			auto const hi = column_minors(c2, c3);
			auto const det = determinant_from_minors(lo, hi);
			if constexpr (CheckDeterminant)
			{
				AZO_ASSERT(det != 0);
			}

			auto const inv = 1 / det;

			return {
				{
					((c1.y * hi.zw) - (c1.z * hi.yw) + (c1.w * hi.yz)) * inv,
					((c1.z * hi.xw) - (c1.x * hi.zw) - (c1.w * hi.xz)) * inv,
					((c1.x * hi.yw) - (c1.y * hi.xw) + (c1.w * hi.xy)) * inv,
					((c1.y * hi.xz) - (c1.x * hi.yz) - (c1.z * hi.xy)) * inv,
				},
				{
					((c0.z * hi.yw) - (c0.y * hi.zw) - (c0.w * hi.yz)) * inv,
					((c0.x * hi.zw) - (c0.z * hi.xw) + (c0.w * hi.xz)) * inv,
					((c0.y * hi.xw) - (c0.x * hi.yw) - (c0.w * hi.xy)) * inv,
					((c0.x * hi.yz) - (c0.y * hi.xz) + (c0.z * hi.xy)) * inv,
				},
				{
					((c3.y * lo.zw) - (c3.z * lo.yw) + (c3.w * lo.yz)) * inv,
					((c3.z * lo.xw) - (c3.x * lo.zw) - (c3.w * lo.xz)) * inv,
					((c3.x * lo.yw) - (c3.y * lo.xw) + (c3.w * lo.xy)) * inv,
					((c3.y * lo.xz) - (c3.x * lo.yz) - (c3.z * lo.xy)) * inv,
				},
				{
					((c2.z * lo.yw) - (c2.y * lo.zw) - (c2.w * lo.yz)) * inv,
					((c2.x * lo.zw) - (c2.z * lo.xw) + (c2.w * lo.xz)) * inv,
					((c2.y * lo.xw) - (c2.x * lo.yw) - (c2.w * lo.xy)) * inv,
					((c2.x * lo.yz) - (c2.y * lo.xz) + (c2.z * lo.xy)) * inv,
				},
			};
		}

		template <bool CheckDeterminant>
		[[nodiscard]] constexpr mat4f_t inverse_impl(mat4f_t const & m)
		{
			if !consteval
			{
				return inverse_simd<CheckDeterminant>(m);
			}

			return transpose(inverse_transpose_scalar<CheckDeterminant>(m));
		}

		// Cofactor inverse. Rigid and affine matrices have cheaper inverses.
		template <bool CheckDeterminant>
		[[nodiscard]] constexpr mat4d_t inverse_impl(mat4d_t const & m)
		{
			return transpose(inverse_transpose_scalar<CheckDeterminant>(m));
		}

	} // namespace detail_math

	[[nodiscard]] constexpr mat4f_t inverse(mat4f_t const & m)
	{
		return detail_math::inverse_impl<true>(m);
	}

	[[nodiscard]] constexpr mat4d_t inverse(mat4d_t const & m)
	{
		return detail_math::inverse_impl<true>(m);
	}

	[[nodiscard]] constexpr mat4f_t inverse_unchecked(mat4f_t const & m)
	{
		return detail_math::inverse_impl<false>(m);
	}

	[[nodiscard]] constexpr mat4d_t inverse_unchecked(mat4d_t const & m)
	{
		return detail_math::inverse_impl<false>(m);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float const * data_ptr(mat4f_t const & m)
	{
		return &m[0].x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double const * data_ptr(mat4d_t const & m)
	{
		return &m[0].x;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t operator-(mat4f_t const & m)
	{
		return { -m[0], -m[1], -m[2], -m[3] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t operator*(float const s, mat4f_t const & m)
	{
		return m * s;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t operator/(mat4f_t const & m, float const s)
	{
		if (s == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0f));
		}

		if consteval
		{
			return {
				vec4f_t{ m[0].x / s, m[0].y / s, m[0].z / s, m[0].w / s },
				vec4f_t{ m[1].x / s, m[1].y / s, m[1].z / s, m[1].w / s },
				vec4f_t{ m[2].x / s, m[2].y / s, m[2].z / s, m[2].w / s },
				vec4f_t{ m[3].x / s, m[3].y / s, m[3].z / s, m[3].w / s },
			};
		}

		vec4f_simd_t const div = broadcast(s);
		mat4f_t out;
		store(&out[0].x, load(&m[0].x) / div);
		store(&out[1].x, load(&m[1].x) / div);
		store(&out[2].x, load(&m[2].x) / div);
		store(&out[3].x, load(&m[3].x) / div);

		return out;
	}

	AZO_FORCE_INLINE constexpr mat4f_t & operator+=(mat4f_t & a, mat4f_t const & b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat4f_t & operator-=(mat4f_t & a, mat4f_t const & b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat4f_t & operator*=(mat4f_t & a, float const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat4f_t & operator/=(mat4f_t & a, float const b)
	{
		a = a / b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(mat4f_t const & m) AZO_NOEXCEPT
	{
		return is_finite(m[0]) && is_finite(m[1]) && is_finite(m[2]) && is_finite(m[3]);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		mat4f_t const & a, mat4f_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a[0], b[0], absoluteTolerance, relativeTolerance) && approx_equal(a[1], b[1], absoluteTolerance, relativeTolerance) &&
			   approx_equal(a[2], b[2], absoluteTolerance, relativeTolerance) && approx_equal(a[3], b[3], absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] constexpr bool try_inverse(mat4f_t const & m, mat4f_t & out, float const relativeTolerance = std::numeric_limits<float>::epsilon() * 4)
	{
		auto const inverted = detail_math::try_inverse<4>(m, relativeTolerance);
		if (!inverted)
		{
			return false;
		}

		out = *inverted;

		return true;
	}

	namespace detail_math
	{
		template <bool CheckDeterminant>
		[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t inverse_transpose_impl(mat4f_t const & m)
		{
			if !consteval
			{
				return inverse_transpose_simd<CheckDeterminant>(m);
			}

			// Cofactor columns already transposed.
			return inverse_transpose_scalar<CheckDeterminant>(m);
		}

	} // namespace detail_math

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t inverse_transpose(mat4f_t const & m)
	{
		return detail_math::inverse_transpose_impl<true>(m);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t inverse_transpose_unchecked(mat4f_t const & m)
	{
		return detail_math::inverse_transpose_impl<false>(m);
	}

	[[nodiscard]] constexpr bool try_inverse_transpose(
		mat4f_t const & m, mat4f_t & out, float const relativeTolerance = std::numeric_limits<float>::epsilon() * 4)
	{
		mat4f_t inverted;
		if (!try_inverse(m, inverted, relativeTolerance))
		{
			return false;
		}

		out = transpose(inverted);

		return true;
	}

	[[nodiscard]] inline mat3f_t to_mat3(mat4f_t const & m) AZO_NOEXCEPT
	{
		return mat3f_t{ m };
	}

	[[nodiscard]] inline mat3f_t normal_matrix(mat4f_t const & m)
	{
		return inverse_transpose(mat3f_t{ m });
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t operator-(mat4d_t const & m)
	{
		return { -m[0], -m[1], -m[2], -m[3] };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t operator*(double const s, mat4d_t const & m)
	{
		return m * s;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t operator/(mat4d_t const & m, double const s)
	{
		if (s == 0.0) [[unlikely]]
		{
			AZO_ENFORCE((s != 0.0));
		}

		if consteval
		{
			return {
				vec4d_t{ m[0].x / s, m[0].y / s, m[0].z / s, m[0].w / s },
				vec4d_t{ m[1].x / s, m[1].y / s, m[1].z / s, m[1].w / s },
				vec4d_t{ m[2].x / s, m[2].y / s, m[2].z / s, m[2].w / s },
				vec4d_t{ m[3].x / s, m[3].y / s, m[3].z / s, m[3].w / s },
			};
		}

		vec4d_simd_t const div = broadcast(s);
		mat4d_t out;
		store(&out[0].x, load(&m[0].x) / div);
		store(&out[1].x, load(&m[1].x) / div);
		store(&out[2].x, load(&m[2].x) / div);
		store(&out[3].x, load(&m[3].x) / div);

		return out;
	}

	AZO_FORCE_INLINE constexpr mat4d_t & operator+=(mat4d_t & a, mat4d_t const & b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat4d_t & operator-=(mat4d_t & a, mat4d_t const & b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat4d_t & operator*=(mat4d_t & a, double const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr mat4d_t & operator/=(mat4d_t & a, double const b)
	{
		a = a / b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(mat4d_t const & m) AZO_NOEXCEPT
	{
		return is_finite(m[0]) && is_finite(m[1]) && is_finite(m[2]) && is_finite(m[3]);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		mat4d_t const & a, mat4d_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a[0], b[0], absoluteTolerance, relativeTolerance) && approx_equal(a[1], b[1], absoluteTolerance, relativeTolerance) &&
			   approx_equal(a[2], b[2], absoluteTolerance, relativeTolerance) && approx_equal(a[3], b[3], absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] constexpr bool try_inverse(mat4d_t const & m, mat4d_t & out, double const relativeTolerance = std::numeric_limits<double>::epsilon() * 4)
	{
		auto const inverted = detail_math::try_inverse<4>(m, relativeTolerance);
		if (!inverted)
		{
			return false;
		}

		out = *inverted;

		return true;
	}

	namespace detail_math
	{
		template <bool CheckDeterminant>
		[[nodiscard]] constexpr mat4d_t inverse_transpose_impl(mat4d_t const & m)
		{
			// Cofactor columns already transposed.
			return inverse_transpose_scalar<CheckDeterminant>(m);
		}

	} // namespace detail_math

	[[nodiscard]] constexpr mat4d_t inverse_transpose(mat4d_t const & m)
	{
		return detail_math::inverse_transpose_impl<true>(m);
	}

	[[nodiscard]] constexpr mat4d_t inverse_transpose_unchecked(mat4d_t const & m)
	{
		return detail_math::inverse_transpose_impl<false>(m);
	}

	[[nodiscard]] constexpr bool try_inverse_transpose(
		mat4d_t const & m, mat4d_t & out, double const relativeTolerance = std::numeric_limits<double>::epsilon() * 4)
	{
		mat4d_t inverted;
		if (!try_inverse(m, inverted, relativeTolerance))
		{
			return false;
		}

		out = transpose(inverted);

		return true;
	}

	[[nodiscard]] inline mat3d_t to_mat3(mat4d_t const & m) AZO_NOEXCEPT
	{
		return mat3d_t{ m };
	}

	[[nodiscard]] inline mat3d_t normal_matrix(mat4d_t const & m)
	{
		return inverse_transpose(mat3d_t{ m });
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float determinant(mat4f_t const & m)
	{
		if !consteval
		{
			vec4f_simd_t const c0 = load(&m[0].x);
			vec4f_simd_t const c1 = load(&m[1].x);
			vec4f_simd_t const c2 = load(&m[2].x);
			vec4f_simd_t const c3 = load(&m[3].x);

			vec4f_simd_t const lo02 = shuffle<0, 1, 0, 1>(c0, c2);
			vec4f_simd_t const hi02 = shuffle<2, 3, 2, 3>(c0, c2);
			vec4f_simd_t const lo13 = shuffle<0, 1, 0, 1>(c1, c3);
			vec4f_simd_t const hi13 = shuffle<2, 3, 2, 3>(c1, c3);

			// Minor lanes: pA = {b00, b05, b06, b11}, pB = {b01, b04, b07, b10}, pC = {b02, b03, b08, b09}.
			vec4f_simd_t const pA =
				nmul_add(shuffle<1, 3, 1, 3>(c0, c2), shuffle<0, 2, 0, 2>(c1, c3), shuffle<0, 2, 0, 2>(c0, c2) * shuffle<1, 3, 1, 3>(c1, c3));
			vec4f_simd_t const pB = nmul_add(hi02, lo13, lo02 * hi13);
			vec4f_simd_t const pC = nmul_add(swizzle<1, 0, 3, 2>(hi02), lo13, lo02 * swizzle<1, 0, 3, 2>(hi13));

			// Pair complementary minors so only lanes 0 and 1 need summing.
			vec4f_simd_t const acLo = shuffle<0, 1, 0, 1>(pA, pC);
			vec4f_simd_t const acHi = swizzle<1, 0, 3, 2>(shuffle<2, 3, 2, 3>(pA, pC));
			vec4f_simd_t const ac	= acLo * acHi;
			vec4f_simd_t const sum2 = nmul_add(pB, swizzle<3, 2, 3, 2>(pB), ac + swizzle<2, 3, 2, 3>(ac));
			return lane<0>(sum2) + lane<1>(sum2);
		}

		return detail_math::determinant_from_minors(detail_math::column_minors(m[0], m[1]), detail_math::column_minors(m[2], m[3]));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double determinant(mat4d_t const & m)
	{
		return detail_math::determinant_from_minors(detail_math::column_minors(m[0], m[1]), detail_math::column_minors(m[2], m[3]));
	}

} // namespace azo::math
