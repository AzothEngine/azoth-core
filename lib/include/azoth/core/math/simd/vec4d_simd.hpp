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

#if !defined(AZOTH_SIMD_VECTOR_EXTENSIONS)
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
	 * \brief Four double lanes: two 128-bit halves on ARM or one 256-bit vector on x64 (an array without SIMD).
	 */
	struct vec4d_simd_t
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		using vector_t = double __attribute__((__vector_size__(16)));
		vector_t lo{};
		vector_t hi{};
	#else
		using half_vector_t = double __attribute__((__vector_size__(16)));
		using vector_t		= double __attribute__((__vector_size__(32)));
		vector_t v{};
	#endif
#elif AZOTH_CPU_ARM
		float64x2_t lo{};
		float64x2_t hi{};
#elif AZOTH_CPU_X64
		__m256d v{};
#else
		double v[4]{};
#endif
	};

	/**
	 * \brief Loads four doubles from 32-byte aligned storage.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t load(double const * aligned)
	{
		// NOLINTBEGIN(*-pro-type-reinterpret-cast)
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = *reinterpret_cast<vec4d_simd_t::vector_t const *>(aligned),
			.hi = *reinterpret_cast<vec4d_simd_t::vector_t const *>(&azo::unchecked_access(aligned, 2)),
		};
	#else
		return { *reinterpret_cast<vec4d_simd_t::vector_t const *>(aligned) };
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vld1q_f64(aligned),
			.hi = vld1q_f64(&azo::unchecked_access(aligned, 2)),
		};
#elif AZOTH_CPU_X64
		return { _mm256_load_pd(aligned) };
#else
		return {
			{ azo::unchecked_access(aligned, 0), azo::unchecked_access(aligned, 1), azo::unchecked_access(aligned, 2), azo::unchecked_access(aligned, 3) }
		};
#endif
		// NOLINTEND(*-pro-type-reinterpret-cast)
	}

	/**
	 * \brief Loads three doubles at any double alignment and zeroes lane 3. Never reads past packed[2].
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t load3(double const * packed)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = vec4d_simd_t::vector_t{ azo::unchecked_access(packed, 0), azo::unchecked_access(packed, 1) },
			.hi = vec4d_simd_t::vector_t{ azo::unchecked_access(packed, 2), 0.0 },
		};
	#else
		vec4d_simd_t::half_vector_t const lo{ azo::unchecked_access(packed, 0), azo::unchecked_access(packed, 1) };
		vec4d_simd_t::half_vector_t const hi{ azo::unchecked_access(packed, 2), 0.0 };
		return { __builtin_shufflevector(lo, hi, 0, 1, 2, 3) };
	#endif
#elif AZOTH_CPU_ARM
		float64x2_t const lo = vld1q_f64(packed);
		float64x2_t const hi = vsetq_lane_f64(azo::unchecked_access(packed, 2), vdupq_n_f64(0.0), 0);
		return {
			.lo = lo,
			.hi = hi,
		};
#elif AZOTH_CPU_X64
		return { _mm256_insertf128_pd(_mm256_castpd128_pd256(_mm_loadu_pd(packed)), _mm_load_sd(&azo::unchecked_access(packed, 2)), 1) };
#else
		return { { azo::unchecked_access(packed, 0), azo::unchecked_access(packed, 1), azo::unchecked_access(packed, 2), 0.0 } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t broadcast(double const s)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = vec4d_simd_t::vector_t{ s, s },
			.hi = vec4d_simd_t::vector_t{ s, s },
		};
	#else
		return { vec4d_simd_t::vector_t{ s, s, s, s } };
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vdupq_n_f64(s),
			.hi = vdupq_n_f64(s),
		};
#elif AZOTH_CPU_X64
		return { _mm256_set1_pd(s) };
#else
		return { { s, s, s, s } };
#endif
	}

	/**
	 * \brief Stores four doubles to 32-byte aligned storage.
	 */
	AZO_FORCE_INLINE void store(double * aligned, vec4d_simd_t const a)
	{
		// NOLINTBEGIN(*-pro-type-reinterpret-cast)
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		*reinterpret_cast<vec4d_simd_t::vector_t *>(aligned)							= a.lo;
		*reinterpret_cast<vec4d_simd_t::vector_t *>(&azo::unchecked_access(aligned, 2)) = a.hi;
	#else
		*reinterpret_cast<vec4d_simd_t::vector_t *>(aligned) = a.v;
	#endif
#elif AZOTH_CPU_ARM
		vst1q_f64(aligned, a.lo);
		vst1q_f64(&azo::unchecked_access(aligned, 2), a.hi);
#elif AZOTH_CPU_X64
		_mm256_store_pd(aligned, a.v);
#else
		azo::unchecked_access(aligned, 0) = a.v[0];
		azo::unchecked_access(aligned, 1) = a.v[1];
		azo::unchecked_access(aligned, 2) = a.v[2];
		azo::unchecked_access(aligned, 3) = a.v[3];
#endif
		// NOLINTEND(*-pro-type-reinterpret-cast)
	}

	/**
	 * \brief Writes lanes 0 to 2. Never touches packed[3].
	 */
	AZO_FORCE_INLINE void store3(double * packed, vec4d_simd_t const a)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		azo::unchecked_access(packed, 0) = a.lo[0];
		azo::unchecked_access(packed, 1) = a.lo[1];
		azo::unchecked_access(packed, 2) = a.hi[0];
	#else
		azo::unchecked_access(packed, 0) = a.v[0];
		azo::unchecked_access(packed, 1) = a.v[1];
		azo::unchecked_access(packed, 2) = a.v[2];
	#endif
#elif AZOTH_CPU_ARM
		vst1q_f64(packed, a.lo);
		azo::unchecked_access(packed, 2) = vgetq_lane_f64(a.hi, 0);
#elif AZOTH_CPU_X64
		// Plain stores avoid a slow masked store on AMD.
		_mm_storeu_pd(packed, _mm256_castpd256_pd128(a.v));
		_mm_store_sd(&azo::unchecked_access(packed, 2), _mm256_extractf128_pd(a.v, 1));
#else
		azo::unchecked_access(packed, 0) = a.v[0];
		azo::unchecked_access(packed, 1) = a.v[1];
		azo::unchecked_access(packed, 2) = a.v[2];
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t operator-(vec4d_simd_t const a)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = -a.lo,
			.hi = -a.hi,
		};
	#else
		return { -a.v };
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vnegq_f64(a.lo),
			.hi = vnegq_f64(a.hi),
		};
#elif AZOTH_CPU_X64
		return { _mm256_xor_pd(a.v, _mm256_set1_pd(-0.0)) };
#else
		return { { -a.v[0], -a.v[1], -a.v[2], -a.v[3] } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t operator+(vec4d_simd_t const a, vec4d_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = a.lo + b.lo,
			.hi = a.hi + b.hi,
		};
	#else
		return { a.v + b.v };
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vaddq_f64(a.lo, b.lo),
			.hi = vaddq_f64(a.hi, b.hi),
		};
#elif AZOTH_CPU_X64
		return { _mm256_add_pd(a.v, b.v) };
#else
		return { { a.v[0] + b.v[0], a.v[1] + b.v[1], a.v[2] + b.v[2], a.v[3] + b.v[3] } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t operator-(vec4d_simd_t const a, vec4d_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = a.lo - b.lo,
			.hi = a.hi - b.hi,
		};
	#else
		return { a.v - b.v };
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vsubq_f64(a.lo, b.lo),
			.hi = vsubq_f64(a.hi, b.hi),
		};
#elif AZOTH_CPU_X64
		return { _mm256_sub_pd(a.v, b.v) };
#else
		return { { a.v[0] - b.v[0], a.v[1] - b.v[1], a.v[2] - b.v[2], a.v[3] - b.v[3] } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t operator*(vec4d_simd_t const a, vec4d_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = a.lo * b.lo,
			.hi = a.hi * b.hi,
		};
	#else
		return { a.v * b.v };
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vmulq_f64(a.lo, b.lo),
			.hi = vmulq_f64(a.hi, b.hi),
		};
#elif AZOTH_CPU_X64
		return { _mm256_mul_pd(a.v, b.v) };
#else
		return { { a.v[0] * b.v[0], a.v[1] * b.v[1], a.v[2] * b.v[2], a.v[3] * b.v[3] } };
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t operator/(vec4d_simd_t const a, vec4d_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = a.lo / b.lo,
			.hi = a.hi / b.hi,
		};
	#else
		return { a.v / b.v };
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vdivq_f64(a.lo, b.lo),
			.hi = vdivq_f64(a.hi, b.hi),
		};
#elif AZOTH_CPU_X64
		return { _mm256_div_pd(a.v, b.v) };
#else
		return { { a.v[0] / b.v[0], a.v[1] / b.v[1], a.v[2] / b.v[2], a.v[3] / b.v[3] } };
#endif
	}

	/**
	 * \brief Returns a * b + c. Rounds once with backend FMA and may round twice without it.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t mul_add(vec4d_simd_t const a, vec4d_simd_t const b, vec4d_simd_t const c)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		#if AZOTH_HAS_BUILTIN(__builtin_elementwise_fma)
		return {
			.lo = __builtin_elementwise_fma(a.lo, b.lo, c.lo),
			.hi = __builtin_elementwise_fma(a.hi, b.hi, c.hi),
		};
		#else
		return {
			.lo = (a.lo * b.lo) + c.lo,
			.hi = (a.hi * b.hi) + c.hi,
		};
		#endif
	#else
		#if AZOTH_HAS_BUILTIN(__builtin_elementwise_fma)
		return { __builtin_elementwise_fma(a.v, b.v, c.v) };
		#else
		return { (a.v * b.v) + c.v };
		#endif
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vfmaq_f64(c.lo, a.lo, b.lo),
			.hi = vfmaq_f64(c.hi, a.hi, b.hi),
		};
#elif AZOTH_CPU_X64
		return { _mm256_fmadd_pd(a.v, b.v, c.v) };
#else
		return { { a.v[0] * b.v[0] + c.v[0], a.v[1] * b.v[1] + c.v[1], a.v[2] * b.v[2] + c.v[2], a.v[3] * b.v[3] + c.v[3] } };
#endif
	}

	/**
	 * \brief Returns c - a * b. Rounds once with backend FMA and may round twice without it.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t nmul_add(vec4d_simd_t const a, vec4d_simd_t const b, vec4d_simd_t const c)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		#if AZOTH_COMPILER_CLANG
				// fp contract lets c - a * b fuse without the negation __builtin_elementwise_fma needs.
			#pragma clang fp contract(fast)
		return {
			.lo = c.lo - (a.lo * b.lo),
			.hi = c.hi - (a.hi * b.hi),
		};
		#elif AZOTH_HAS_BUILTIN(__builtin_elementwise_fma)
		return {
			.lo = __builtin_elementwise_fma(-a.lo, b.lo, c.lo),
			.hi = __builtin_elementwise_fma(-a.hi, b.hi, c.hi),
		};
		#else
		return {
			.lo = c.lo - (a.lo * b.lo),
			.hi = c.hi - (a.hi * b.hi),
		};
		#endif
	#else
		#if AZOTH_COMPILER_CLANG
				// fp contract lets c - a * b fuse without the negation __builtin_elementwise_fma needs.
			#pragma clang fp contract(fast)
		return { c.v - (a.v * b.v) };
		#elif AZOTH_HAS_BUILTIN(__builtin_elementwise_fma)
		return { __builtin_elementwise_fma(-a.v, b.v, c.v) };
		#else
		return { c.v - (a.v * b.v) };
		#endif
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vfmsq_f64(c.lo, a.lo, b.lo),
			.hi = vfmsq_f64(c.hi, a.hi, b.hi),
		};
#elif AZOTH_CPU_X64
		return { _mm256_fnmadd_pd(a.v, b.v, c.v) };
#else
		return { { c.v[0] - (a.v[0] * b.v[0]), c.v[1] - (a.v[1] * b.v[1]), c.v[2] - (a.v[2] * b.v[2]), c.v[3] - (a.v[3] * b.v[3]) } };
#endif
	}

	/**
	 * \brief Returns a where a < b and otherwise b. NaN or two zeros give b on every backend.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t (min)(vec4d_simd_t const a, vec4d_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = a.lo < b.lo ? a.lo : b.lo,
			.hi = a.hi < b.hi ? a.hi : b.hi,
		};
	#else
		return { a.v < b.v ? a.v : b.v };
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vbslq_f64(vcltq_f64(a.lo, b.lo), a.lo, b.lo),
			.hi = vbslq_f64(vcltq_f64(a.hi, b.hi), a.hi, b.hi),
		};
#elif AZOTH_CPU_X64
		return { _mm256_min_pd(a.v, b.v) };
#else
		return {
			{ a.v[0] < b.v[0] ? a.v[0] : b.v[0], a.v[1] < b.v[1] ? a.v[1] : b.v[1], a.v[2] < b.v[2] ? a.v[2] : b.v[2], a.v[3] < b.v[3] ? a.v[3] : b.v[3] }
		};
#endif
	}

	/**
	 * \brief Returns a where a > b and otherwise b. NaN or two zeros give b on every backend.
	 */
	[[nodiscard]] AZO_FORCE_INLINE vec4d_simd_t (max)(vec4d_simd_t const a, vec4d_simd_t const b)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return {
			.lo = a.lo > b.lo ? a.lo : b.lo,
			.hi = a.hi > b.hi ? a.hi : b.hi,
		};
	#else
		return { a.v > b.v ? a.v : b.v };
	#endif
#elif AZOTH_CPU_ARM
		return {
			.lo = vbslq_f64(vcgtq_f64(a.lo, b.lo), a.lo, b.lo),
			.hi = vbslq_f64(vcgtq_f64(a.hi, b.hi), a.hi, b.hi),
		};
#elif AZOTH_CPU_X64
		return { _mm256_max_pd(a.v, b.v) };
#else
		return {
			{ a.v[0] > b.v[0] ? a.v[0] : b.v[0], a.v[1] > b.v[1] ? a.v[1] : b.v[1], a.v[2] > b.v[2] ? a.v[2] : b.v[2], a.v[3] > b.v[3] ? a.v[3] : b.v[3] }
		};
#endif
	}

	/**
	 * \brief Sums the four lanes. The order varies by backend.
	 */
	[[nodiscard]] AZO_FORCE_INLINE double hsum(vec4d_simd_t const a)
	{
#if AZOTH_SIMD_VECTOR_EXTENSIONS
	#if AZOTH_CPU_ARM
		return (a.lo[0] + a.lo[1]) + (a.hi[0] + a.hi[1]);
	#else
		vec4d_simd_t::half_vector_t const s = __builtin_shufflevector(a.v, a.v, 0, 1) + __builtin_shufflevector(a.v, a.v, 2, 3);
		return s[0] + s[1];
	#endif
#elif AZOTH_CPU_ARM
		return vaddvq_f64(a.lo) + vaddvq_f64(a.hi);
#elif AZOTH_CPU_X64
		__m128d const s = _mm_add_pd(_mm256_castpd256_pd128(a.v), _mm256_extractf128_pd(a.v, 1));
		return _mm_cvtsd_f64(_mm_add_sd(s, _mm_unpackhi_pd(s, s)));
#else
		return a.v[0] + a.v[1] + a.v[2] + a.v[3];
#endif
	}
} // namespace azo::math
