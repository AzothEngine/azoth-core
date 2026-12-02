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
#include "azoth/base/pp/has_builtin.hpp"
#include "azoth/core/stl/unchecked_access.hpp"

#ifndef AZOTH_SIMD_VECTOR_EXTENSIONS
	#if (AZOTH_CPU_ARM || AZOTH_CPU_X64) && (AZOTH_COMPILER_CLANG || AZOTH_COMPILER_GCC) && AZOTH_HAS_BUILTIN(__builtin_shufflevector)
		#define AZOTH_SIMD_VECTOR_EXTENSIONS 1
	#else
		#define AZOTH_SIMD_VECTOR_EXTENSIONS 0
	#endif
#endif

#if !AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		#include <arm_neon.h>
	#elif AZOTH_CPU_X64
		#include <immintrin.h>
	#endif
#endif

namespace azo::math
{
	/**
	 * \brief Four float lanes in one 128-bit register (an array without SIMD).
	 */
	struct vec4f_simd_t
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		using vector_t = float __attribute__((__vector_size__(16)));
		vector_t v{};
#elif AZOTH_CPU_ARM
		float32x4_t v{};
#elif AZOTH_CPU_X64
		__m128 v{};
#else
		float v[4]{};
#endif
	};

	/**
	 * \brief Loads four floats from 16-byte aligned storage.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t load(float const * aligned)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		// NOLINTNEXTLINE(*-pro-type-reinterpret-cast)
		return { *reinterpret_cast<vec4f_simd_t::vector_t const *>(aligned) };
#elif AZOTH_CPU_ARM
		return { vld1q_f32(aligned) };
#elif AZOTH_CPU_X64
		return { _mm_load_ps(aligned) };
#else
		return {
			{ azo::unchecked_access(aligned, 0), azo::unchecked_access(aligned, 1), azo::unchecked_access(aligned, 2), azo::unchecked_access(aligned, 3) }
		};
#endif
	}

	/**
	 * \brief Loads three floats at any float alignment and zeroes lane 3. Never reads past packed[2].
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t load3(float const * packed)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { vec4f_simd_t::vector_t{ azo::unchecked_access(packed, 0), azo::unchecked_access(packed, 1), azo::unchecked_access(packed, 2), 0.0f } };
#elif AZOTH_CPU_ARM
		float32x4_t r = vdupq_n_f32(0.0f);
		r			  = vsetq_lane_f32(azo::unchecked_access(packed, 0), r, 0);
		r			  = vsetq_lane_f32(azo::unchecked_access(packed, 1), r, 1);
		r			  = vsetq_lane_f32(azo::unchecked_access(packed, 2), r, 2);
		return { r };
#elif AZOTH_CPU_X64
		return { _mm_set_ps(0.0f, azo::unchecked_access(packed, 2), azo::unchecked_access(packed, 1), azo::unchecked_access(packed, 0)) };
#else
		return { { azo::unchecked_access(packed, 0), azo::unchecked_access(packed, 1), azo::unchecked_access(packed, 2), 0.0f } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t broadcast(float const s)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { vec4f_simd_t::vector_t{ s, s, s, s } };
#elif AZOTH_CPU_ARM
		return { vdupq_n_f32(s) };
#elif AZOTH_CPU_X64
		return { _mm_set1_ps(s) };
#else
		return { { s, s, s, s } };
#endif
	}

	/**
	 * \brief Stores four floats to 16-byte aligned storage.
	 */
	AZO_FORCE_INLINE void store(float * aligned, vec4f_simd_t const a)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		// NOLINTNEXTLINE(*-pro-type-reinterpret-cast)
		*reinterpret_cast<vec4f_simd_t::vector_t *>(aligned) = a.v;
#elif AZOTH_CPU_ARM
		vst1q_f32(aligned, a.v);
#elif AZOTH_CPU_X64
		_mm_store_ps(aligned, a.v);
#else
		azo::unchecked_access(aligned, 0) = a.v[0];
		azo::unchecked_access(aligned, 1) = a.v[1];
		azo::unchecked_access(aligned, 2) = a.v[2];
		azo::unchecked_access(aligned, 3) = a.v[3];
#endif
	}

	/**
	 * \brief Writes lanes 0 to 2. Never touches packed[3].
	 */
	AZO_FORCE_INLINE void store3(float * packed, vec4f_simd_t const a)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		azo::unchecked_access(packed, 0) = a.v[0];
		azo::unchecked_access(packed, 1) = a.v[1];
		azo::unchecked_access(packed, 2) = a.v[2];
#elif AZOTH_CPU_ARM
		azo::unchecked_access(packed, 0) = vgetq_lane_f32(a.v, 0);
		azo::unchecked_access(packed, 1) = vgetq_lane_f32(a.v, 1);
		azo::unchecked_access(packed, 2) = vgetq_lane_f32(a.v, 2);
#elif AZOTH_CPU_X64
		azo::unchecked_access(packed, 0) = _mm_cvtss_f32(a.v);
		azo::unchecked_access(packed, 1) = _mm_cvtss_f32(_mm_shuffle_ps(a.v, a.v, _MM_SHUFFLE(1, 1, 1, 1)));
		azo::unchecked_access(packed, 2) = _mm_cvtss_f32(_mm_shuffle_ps(a.v, a.v, _MM_SHUFFLE(2, 2, 2, 2)));
#else
		azo::unchecked_access(packed, 0) = a.v[0];
		azo::unchecked_access(packed, 1) = a.v[1];
		azo::unchecked_access(packed, 2) = a.v[2];
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t operator-(vec4f_simd_t const a)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { -a.v };
#elif AZOTH_CPU_ARM
		return { vnegq_f32(a.v) };
#elif AZOTH_CPU_X64
		return { _mm_xor_ps(a.v, _mm_set1_ps(-0.0f)) };
#else
		return { { -a.v[0], -a.v[1], -a.v[2], -a.v[3] } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t operator+(vec4f_simd_t const a, vec4f_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { a.v + b.v };
#elif AZOTH_CPU_ARM
		return { vaddq_f32(a.v, b.v) };
#elif AZOTH_CPU_X64
		return { _mm_add_ps(a.v, b.v) };
#else
		return { { a.v[0] + b.v[0], a.v[1] + b.v[1], a.v[2] + b.v[2], a.v[3] + b.v[3] } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t operator-(vec4f_simd_t const a, vec4f_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { a.v - b.v };
#elif AZOTH_CPU_ARM
		return { vsubq_f32(a.v, b.v) };
#elif AZOTH_CPU_X64
		return { _mm_sub_ps(a.v, b.v) };
#else
		return { { a.v[0] - b.v[0], a.v[1] - b.v[1], a.v[2] - b.v[2], a.v[3] - b.v[3] } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t operator*(vec4f_simd_t const a, vec4f_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { a.v * b.v };
#elif AZOTH_CPU_ARM
		return { vmulq_f32(a.v, b.v) };
#elif AZOTH_CPU_X64
		return { _mm_mul_ps(a.v, b.v) };
#else
		return { { a.v[0] * b.v[0], a.v[1] * b.v[1], a.v[2] * b.v[2], a.v[3] * b.v[3] } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t operator/(vec4f_simd_t const a, vec4f_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { a.v / b.v };
#elif AZOTH_CPU_ARM
		return { vdivq_f32(a.v, b.v) };
#elif AZOTH_CPU_X64
		return { _mm_div_ps(a.v, b.v) };
#else
		return { { a.v[0] / b.v[0], a.v[1] / b.v[1], a.v[2] / b.v[2], a.v[3] / b.v[3] } };
#endif
	}

	/**
	 * \brief Returns a * b + c. Rounds once with backend FMA and may round twice without it.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t mul_add(vec4f_simd_t const a, vec4f_simd_t const b, vec4f_simd_t const c)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_HAS_BUILTIN(__builtin_elementwise_fma)
		return { __builtin_elementwise_fma(a.v, b.v, c.v) };
	#else
		return { (a.v * b.v) + c.v };
	#endif
#elif AZOTH_CPU_ARM
		return { vfmaq_f32(c.v, a.v, b.v) };
#elif AZOTH_CPU_X64
		return { _mm_fmadd_ps(a.v, b.v, c.v) };
#else
		return { { a.v[0] * b.v[0] + c.v[0], a.v[1] * b.v[1] + c.v[1], a.v[2] * b.v[2] + c.v[2], a.v[3] * b.v[3] + c.v[3] } };
#endif
	}

	/**
	 * \brief Returns c - a * b. Rounds once with backend FMA and may round twice without it.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t nmul_add(vec4f_simd_t const a, vec4f_simd_t const b, vec4f_simd_t const c)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_COMPILER_CLANG
		// fp contract lets c - a * b fuse without the negation __builtin_elementwise_fma needs.
		#pragma clang fp contract(fast)
		return { c.v - (a.v * b.v) };
	#elif AZOTH_HAS_BUILTIN(__builtin_elementwise_fma)
		// GCC folds the negated operand into fmls / vfnmadd.
		return { __builtin_elementwise_fma(-a.v, b.v, c.v) };
	#else
		return { c.v - (a.v * b.v) };
	#endif
#elif AZOTH_CPU_ARM
		return { vfmsq_f32(c.v, a.v, b.v) };
#elif AZOTH_CPU_X64
		return { _mm_fnmadd_ps(a.v, b.v, c.v) };
#else
		return { { c.v[0] - (a.v[0] * b.v[0]), c.v[1] - (a.v[1] * b.v[1]), c.v[2] - (a.v[2] * b.v[2]), c.v[3] - (a.v[3] * b.v[3]) } };
#endif
	}

	/**
	 * \brief Returns a where a < b and otherwise b. NaN or two zeros give b on every backend.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t (min)(vec4f_simd_t const a, vec4f_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { a.v < b.v ? a.v : b.v };
#elif AZOTH_CPU_ARM
		return { vbslq_f32(vcltq_f32(a.v, b.v), a.v, b.v) };
#elif AZOTH_CPU_X64
		return { _mm_min_ps(a.v, b.v) };
#else
		return {
			{ a.v[0] < b.v[0] ? a.v[0] : b.v[0], a.v[1] < b.v[1] ? a.v[1] : b.v[1], a.v[2] < b.v[2] ? a.v[2] : b.v[2], a.v[3] < b.v[3] ? a.v[3] : b.v[3] }
		};
#endif
	}

	/**
	 * \brief Returns a where a > b and otherwise b. NaN or two zeros give b on every backend.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t (max)(vec4f_simd_t const a, vec4f_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { a.v > b.v ? a.v : b.v };
#elif AZOTH_CPU_ARM
		return { vbslq_f32(vcgtq_f32(a.v, b.v), a.v, b.v) };
#elif AZOTH_CPU_X64
		return { _mm_max_ps(a.v, b.v) };
#else
		return {
			{ a.v[0] > b.v[0] ? a.v[0] : b.v[0], a.v[1] > b.v[1] ? a.v[1] : b.v[1], a.v[2] > b.v[2] ? a.v[2] : b.v[2], a.v[3] > b.v[3] ? a.v[3] : b.v[3] }
		};
#endif
	}

	/**
	 * \brief Sums the four lanes. The order varies by backend.
	 */
	[[nodiscard]] AZO_FORCE_INLINE float hsum(vec4f_simd_t const a)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM && AZOTH_HAS_BUILTIN(__builtin_neon_vaddvq_f32)
		return __builtin_neon_vaddvq_f32(a.v);
	#else
		vec4f_simd_t::vector_t const shuf = a.v + __builtin_shufflevector(a.v, a.v, 2, 3, 2, 3);
		return shuf[0] + shuf[1];
	#endif
#elif AZOTH_CPU_ARM
		return vaddvq_f32(a.v);
#elif AZOTH_CPU_X64
		__m128 const shuf = _mm_add_ps(a.v, _mm_movehl_ps(a.v, a.v));
		__m128 const sums = _mm_add_ss(shuf, _mm_shuffle_ps(shuf, shuf, _MM_SHUFFLE(1, 1, 1, 1)));
		return _mm_cvtss_f32(sums);
#else
		return a.v[0] + a.v[1] + a.v[2] + a.v[3];
#endif
	}

	/**
	 * \brief Returns a[X] a[Y] b[Z] b[W] in lanes 0 to 3 (the reverse of _MM_SHUFFLE order).
	 */
	template <int X, int Y, int Z, int W>
	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t shuffle(vec4f_simd_t const a, vec4f_simd_t const b)
	{
		static_assert(X >= 0 && X < 4 && Y >= 0 && Y < 4 && Z >= 0 && Z < 4 && W >= 0 && W < 4);
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return { __builtin_shufflevector(a.v, b.v, X, Y, Z + 4, W + 4) };
#elif AZOTH_CPU_ARM
		if constexpr (X == 0 && Y == 1 && Z == 0 && W == 1)
		{
			return { vreinterpretq_f32_f64(vzip1q_f64(vreinterpretq_f64_f32(a.v), vreinterpretq_f64_f32(b.v))) };
		}
		else if constexpr (X == 2 && Y == 3 && Z == 2 && W == 3)
		{
			return { vreinterpretq_f32_f64(vzip2q_f64(vreinterpretq_f64_f32(a.v), vreinterpretq_f64_f32(b.v))) };
		}
		else if constexpr (X == 0 && Y == 2 && Z == 0 && W == 2)
		{
			return { vuzp1q_f32(a.v, b.v) };
		}
		else if constexpr (X == 1 && Y == 3 && Z == 1 && W == 3)
		{
			return { vuzp2q_f32(a.v, b.v) };
		}
		else if constexpr (X == 3 && Y == 1 && Z == 3 && W == 1)
		{
			return { vrev64q_f32(vuzp2q_f32(a.v, b.v)) };
		}
		else if constexpr (X == 2 && Y == 0 && Z == 2 && W == 0)
		{
			return { vrev64q_f32(vuzp1q_f32(a.v, b.v)) };
		}
		else if constexpr (X == 3 && Y == 2 && Z == 3 && W == 2)
		{
			return { vrev64q_f32(vreinterpretq_f32_f64(vzip2q_f64(vreinterpretq_f64_f32(a.v), vreinterpretq_f64_f32(b.v)))) };
		}
		else if constexpr (X == 1 && Y == 0 && Z == 1 && W == 0)
		{
			return { vrev64q_f32(vreinterpretq_f32_f64(vzip1q_f64(vreinterpretq_f64_f32(a.v), vreinterpretq_f64_f32(b.v)))) };
		}
		else
		{
			float32x4_t r = vdupq_n_f32(vgetq_lane_f32(a.v, X));
			r			  = vsetq_lane_f32(vgetq_lane_f32(a.v, Y), r, 1);
			r			  = vsetq_lane_f32(vgetq_lane_f32(b.v, Z), r, 2);
			return { vsetq_lane_f32(vgetq_lane_f32(b.v, W), r, 3) };
		}
#elif AZOTH_CPU_X64
		return { _mm_shuffle_ps(a.v, b.v, _MM_SHUFFLE(W, Z, Y, X)) };
#else
		return { { a.v[X], a.v[Y], b.v[Z], b.v[W] } };
#endif
	}

	/**
	 * \brief Returns a[X] a[Y] a[Z] a[W] in lanes 0 to 3. Prefer it to a self shuffle on NEON without vector extensions.
	 */
	template <int X, int Y, int Z, int W>
	[[nodiscard]] AZO_FORCE_INLINE vec4f_simd_t swizzle(vec4f_simd_t const a)
	{
		static_assert(X >= 0 && X < 4 && Y >= 0 && Y < 4 && Z >= 0 && Z < 4 && W >= 0 && W < 4);
#if !AZOTH_SIMD_VECTOR_EXTENSIONS && AZOTH_CPU_ARM
		// Common masks avoid scalar lane extraction and insertion.
		if constexpr (X == Y && Y == Z && Z == W)
		{
			return { vdupq_laneq_f32(a.v, X) };
		}
		else if constexpr (X == 1 && Y == 0 && Z == 3 && W == 2)
		{
			return { vrev64q_f32(a.v) };
		}
		else if constexpr (X == 1 && Y == 2 && Z == 3 && W == 0)
		{
			return { vextq_f32(a.v, a.v, 1) };
		}
		else if constexpr (X == 2 && Y == 3 && Z == 0 && W == 1)
		{
			return { vextq_f32(a.v, a.v, 2) };
		}
		else if constexpr (X == 3 && Y == 0 && Z == 1 && W == 2)
		{
			return { vextq_f32(a.v, a.v, 3) };
		}
		else if constexpr (X == 3 && Y == 3 && Z == 0 && W == 0)
		{
			float32x4_t const rot = vextq_f32(a.v, a.v, 1);
			return { vzip2q_f32(rot, rot) };
		}
		else if constexpr (X == 1 && Y == 1 && Z == 2 && W == 2)
		{
			float32x4_t const rot = vextq_f32(a.v, a.v, 1);
			return { vzip1q_f32(rot, rot) };
		}
		else if constexpr (X == 0 && Y == 2 && Z == 1 && W == 3)
		{
			return { vuzp1q_f32(a.v, vrev64q_f32(a.v)) };
		}
		else
		{
			return shuffle<X, Y, Z, W>(a, a);
		}
#else
		return shuffle<X, Y, Z, W>(a, a);
#endif
	}

	template <int L>
	[[nodiscard]] AZO_FORCE_INLINE float lane(vec4f_simd_t const a)
	{
		static_assert(L >= 0 && L < 4);
#if AZOTH_SIMD_VECTOR_EXTENSIONS
		return a.v[L];
#elif AZOTH_CPU_ARM
		return vgetq_lane_f32(a.v, L);
#elif AZOTH_CPU_X64
		return _mm_cvtss_f32(swizzle<L, L, L, L>(a).v);
#else
		return a.v[L];
#endif
	}
} // namespace azo::math
