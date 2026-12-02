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
#include "azoth/base/config/platform.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/math/__internal/types/mat4.hpp"
#include "azoth/core/math/simd/vec4d_simd.hpp"
#include "azoth/core/math/simd/vec4f_simd.hpp"
#include "azoth/core/stl/array.hpp"


namespace azo::math
{
	namespace detail_math
	{
		// 2x2 blocks are row-major {m00, m01, m10, m11}. adj is the adjugate.
		[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t mat2_adj_mul(vec4f_simd_t const a, vec4f_simd_t const b)
		{
			return nmul_add(swizzle<1, 1, 2, 2>(a), swizzle<2, 3, 0, 1>(b), swizzle<3, 3, 0, 0>(a) * b);
		}

		// Computes r - (a * b).
		[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t sub_mat2_mul(vec4f_simd_t const r, vec4f_simd_t const a, vec4f_simd_t const b)
		{
#if AZOTH_CPU_ARM
			// Grouping by columns of a and rows of b gives single trn1/trn2 and 64-bit dup.2d swizzles.
			vec4f_simd_t const t = nmul_add(swizzle<0, 0, 2, 2>(a), swizzle<0, 1, 0, 1>(b), r);
			return nmul_add(swizzle<1, 1, 3, 3>(a), swizzle<2, 3, 2, 3>(b), t);
#else
			// Grouping by diagonals of b makes each x86 swizzle one vshufps.
			vec4f_simd_t const t = nmul_add(a, swizzle<0, 3, 0, 3>(b), r);
			return nmul_add(swizzle<1, 0, 3, 2>(a), swizzle<2, 1, 2, 1>(b), t);
#endif
		}

		// Computes (detsLane * cOrB) - (a * adj(b)) without an extra subtract or fneg.
		[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t det_sub_mat2_mul_adj(
			vec4f_simd_t const detsLane, vec4f_simd_t const cOrB, vec4f_simd_t const a, vec4f_simd_t const b)
		{
#if AZOTH_CPU_ARM && AZOTH_SIMD_VECTOR_EXTENSIONS
			// 64-bit duplication gives {b3, b0, b3, b0} and {b1, b2, b1, b2} without a tbl.16b mask load.
			using v2d_t		= double __attribute__((__vector_size__(16)));
			auto const bRot = __builtin_bit_cast(v2d_t, swizzle<3, 0, 1, 2>(b).v);
			vec4f_simd_t const b3030{ __builtin_bit_cast(vec4f_simd_t::vector_t, __builtin_shufflevector(bRot, bRot, 0, 0)) };
			vec4f_simd_t const b1212{ __builtin_bit_cast(vec4f_simd_t::vector_t, __builtin_shufflevector(bRot, bRot, 1, 1)) };

			// The off-diagonal product goes first so the other steps fuse into fmla.4s and fmls.4s.
			vec4f_simd_t const rev = swizzle<1, 0, 3, 2>(a * b1212);
			vec4f_simd_t const t   = mul_add(detsLane, cOrB, rev);
			return nmul_add(a, b3030, t);
#elif AZOTH_CPU_ARM
			vec4f_simd_t const bRot	 = swizzle<3, 0, 1, 2>(b);
			vec4f_simd_t const b3030 = swizzle<0, 1, 0, 1>(bRot);
			vec4f_simd_t const b1212 = swizzle<2, 3, 2, 3>(bRot);
			vec4f_simd_t const rev	 = swizzle<1, 0, 3, 2>(a * b1212);
			vec4f_simd_t const t	 = mul_add(detsLane, cOrB, rev);
			return nmul_add(a, b3030, t);
#else
			vec4f_simd_t const t = nmul_add(a, swizzle<3, 0, 3, 0>(b), detsLane * cOrB);
			return mul_add(swizzle<1, 0, 3, 2>(a), swizzle<2, 1, 2, 1>(b), t);
#endif
		}

		struct mat4f_inverse_blocks_t
		{
			vec4f_simd_t xs{};
			vec4f_simd_t ys{};
			vec4f_simd_t zs{};
			vec4f_simd_t ws{};
		};

		// Block inverse over 2x2 sub-matrices (Eric Zhang's SSE formulation).
		// https://lxjk.github.io/2017/09/03/Fast-4x4-Matrix-Inverse-with-SSE-SIMD-Explained.html
		template <bool CheckDeterminant>
		[[nodiscard]] AZO_FORCE_INLINE mat4f_inverse_blocks_t compute_inverse_blocks_simd(mat4f_t const & m)
		{
			vec4f_simd_t const c0 = load(&m[0].x);
			vec4f_simd_t const c1 = load(&m[1].x);
			vec4f_simd_t const c2 = load(&m[2].x);
			vec4f_simd_t const c3 = load(&m[3].x);

			// Packing columns as rows forms the blocks of the transposed matrix.
			vec4f_simd_t const a = shuffle<0, 1, 0, 1>(c0, c1);
			vec4f_simd_t const b = shuffle<2, 3, 2, 3>(c0, c1);
			vec4f_simd_t const c = shuffle<0, 1, 0, 1>(c2, c3);
			vec4f_simd_t const d = shuffle<2, 3, 2, 3>(c2, c3);

			// Block determinants in lane order: a, b, c, d.
			vec4f_simd_t const dets =
				nmul_add(shuffle<1, 3, 1, 3>(c0, c2), shuffle<0, 2, 0, 2>(c1, c3), shuffle<0, 2, 0, 2>(c0, c2) * shuffle<1, 3, 1, 3>(c1, c3));

			// Block determinants can be zero for an invertible m. Adjugates avoid dividing by them.
			vec4f_simd_t const dc = mat2_adj_mul(d, c);
			vec4f_simd_t const ab = mat2_adj_mul(a, b);

			// The shuffle turns the lane sum into trace(ab * dc).
			float const det = (lane<0>(dets) * lane<3>(dets)) + (lane<1>(dets) * lane<2>(dets)) - hsum(ab * swizzle<0, 2, 1, 3>(dc));
			if constexpr (CheckDeterminant)
			{
				AZO_ASSERT(det != 0.0f);
			}

			vec4f_simd_t const x = sub_mat2_mul(swizzle<3, 3, 3, 3>(dets) * a, b, dc);
			vec4f_simd_t const w = sub_mat2_mul(swizzle<0, 0, 0, 0>(dets) * d, c, ab);
			vec4f_simd_t const y = det_sub_mat2_mul_adj(swizzle<1, 1, 1, 1>(dets), c, d, ab);
			vec4f_simd_t const z = det_sub_mat2_mul_adj(swizzle<2, 2, 2, 2>(dets), b, a, dc);

			// Each block's adjugate negates its off-diagonal entries.
			alignas(16) constexpr azo::array signs{ 1.0f, -1.0f, -1.0f, 1.0f };
			vec4f_simd_t const scale = load(signs.data()) * broadcast(1.0f / det);

			return {
				.xs = x * scale,
				.ys = y * scale,
				.zs = z * scale,
				.ws = w * scale,
			};
		}
	} // namespace detail_math

	namespace detail_math
	{
		template <bool CheckDeterminant>
		[[nodiscard]] inline mat4f_t inverse_simd(mat4f_t const & m)
		{
			auto const [xs, ys, zs, ws] = compute_inverse_blocks_simd<CheckDeterminant>(m);

			mat4f_t out;

			// Storing rows of inverse(transpose(m)) as columns gives inverse(m).
			store(&out[0].x, shuffle<3, 1, 3, 1>(xs, ys));
			store(&out[1].x, shuffle<2, 0, 2, 0>(xs, ys));
			store(&out[2].x, shuffle<3, 1, 3, 1>(zs, ws));
			store(&out[3].x, shuffle<2, 0, 2, 0>(zs, ws));

			return out;
		}

		template <bool CheckDeterminant>
		[[nodiscard]] inline mat4f_t inverse_transpose_simd(mat4f_t const & m)
		{
			auto const [xs, ys, zs, ws] = compute_inverse_blocks_simd<CheckDeterminant>(m);

			mat4f_t out;

			store(&out[0].x, shuffle<3, 2, 3, 2>(xs, zs));
			store(&out[1].x, shuffle<1, 0, 1, 0>(xs, zs));
			store(&out[2].x, shuffle<3, 2, 3, 2>(ys, ws));
			store(&out[3].x, shuffle<1, 0, 1, 0>(ys, ws));

			return out;
		}
	} // namespace detail_math

} // namespace azo::math
