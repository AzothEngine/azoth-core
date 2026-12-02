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
#include "azoth/core/math/simd/vec4f_simd.hpp"
#include "azoth/core/stl/unchecked_access.hpp"

#if AZOTH_CPU_X64 && !AZOTH_SIMD_VECTOR_EXTENSIONS
	#include <immintrin.h>
#endif

namespace azo::math
{
#if AZOTH_CPU_X64 && AZOTH_SIMD_VECTOR_EXTENSIONS
	namespace detail_math
	{
		using v8f_t	  = float __attribute__((__vector_size__(32)));
		// Clang ignores an aligned attribute beside vector_size.
		using v8f_u_t __attribute__((__aligned__(16))) = v8f_t;
		static_assert(alignof(v8f_u_t) == 16, "an unaligned pair of columns must load from a 16-aligned matrix");

		[[nodiscard]] AZO_FORCE_INLINE v8f_t broadcast_col(float const * col)
		{
			// NOLINTNEXTLINE(*-pro-type-reinterpret-cast)
			vec4f_simd_t::vector_t const c = *reinterpret_cast<vec4f_simd_t::vector_t const *>(col);

			return __builtin_shufflevector(c, c, 0, 1, 2, 3, 0, 1, 2, 3);
		}

		[[nodiscard]] AZO_FORCE_INLINE v8f_t fma8(v8f_t const x, v8f_t const y, v8f_t const z)
		{
	#if AZOTH_HAS_BUILTIN(__builtin_elementwise_fma)
			return __builtin_elementwise_fma(x, y, z);
	#else
			return (x * y) + z;
	#endif
		}
	} // namespace detail_math
#endif

	/**
	 * \brief out = a * b for 16-byte aligned column-major matrices. out must not alias a or b.
	 */
	AZO_FORCE_INLINE void mul_mat4(float const * a, float const * b, float * out)
	{
		// NOLINTBEGIN(*-pro-type-reinterpret-cast)
#if AZOTH_CPU_X64 && AZOTH_SIMD_VECTOR_EXTENSIONS
		// Each 128-bit half holds one output column.
		detail_math::v8f_t const a0 = detail_math::broadcast_col(a);
		detail_math::v8f_t const a1 = detail_math::broadcast_col(&azo::unchecked_access(a, 4));
		detail_math::v8f_t const a2 = detail_math::broadcast_col(&azo::unchecked_access(a, 8));
		detail_math::v8f_t const a3 = detail_math::broadcast_col(&azo::unchecked_access(a, 12));
		for (int pair = 0; pair < 16; pair += 8)
		{
			detail_math::v8f_t const columns					  = *reinterpret_cast<detail_math::v8f_u_t const *>(&azo::unchecked_access(b, pair));
			detail_math::v8f_t r								  = a0 * __builtin_shufflevector(columns, columns, 0, 0, 0, 0, 4, 4, 4, 4);
			r													  = detail_math::fma8(a1, __builtin_shufflevector(columns, columns, 1, 1, 1, 1, 5, 5, 5, 5), r);
			r													  = detail_math::fma8(a2, __builtin_shufflevector(columns, columns, 2, 2, 2, 2, 6, 6, 6, 6), r);
			r													  = detail_math::fma8(a3, __builtin_shufflevector(columns, columns, 3, 3, 3, 3, 7, 7, 7, 7), r);
			*reinterpret_cast<detail_math::v8f_u_t *>(&azo::unchecked_access(out, pair)) = r;
		}
#elif AZOTH_CPU_X64
		// Each 128-bit half holds one output column.
		__m256 const a0 = _mm256_broadcast_ps(reinterpret_cast<__m128 const *>(a));
		__m256 const a1 = _mm256_broadcast_ps(reinterpret_cast<__m128 const *>(&azo::unchecked_access(a, 4)));
		__m256 const a2 = _mm256_broadcast_ps(reinterpret_cast<__m128 const *>(&azo::unchecked_access(a, 8)));
		__m256 const a3 = _mm256_broadcast_ps(reinterpret_cast<__m128 const *>(&azo::unchecked_access(a, 12)));
		for (int pair = 0; pair < 16; pair += 8)
		{
			__m256 const columns = _mm256_loadu_ps(&azo::unchecked_access(b, pair));
			__m256 r			 = _mm256_mul_ps(a0, _mm256_permute_ps(columns, 0x00));
			r					 = _mm256_fmadd_ps(a1, _mm256_permute_ps(columns, 0x55), r);
			r					 = _mm256_fmadd_ps(a2, _mm256_permute_ps(columns, 0xAA), r);
			r					 = _mm256_fmadd_ps(a3, _mm256_permute_ps(columns, 0xFF), r);
			_mm256_storeu_ps(&azo::unchecked_access(out, pair), r);
		}
#else
		vec4f_simd_t const a0 = load(a);
		vec4f_simd_t const a1 = load(&azo::unchecked_access(a, 4));
		vec4f_simd_t const a2 = load(&azo::unchecked_access(a, 8));
		vec4f_simd_t const a3 = load(&azo::unchecked_access(a, 12));
		for (int column = 0; column < 16; column += 4)
		{
			vec4f_simd_t const bc = load(&azo::unchecked_access(b, column));
			vec4f_simd_t r		  = a0 * swizzle<0, 0, 0, 0>(bc);
			r					  = mul_add(a1, swizzle<1, 1, 1, 1>(bc), r);
			r					  = mul_add(a2, swizzle<2, 2, 2, 2>(bc), r);
			r					  = mul_add(a3, swizzle<3, 3, 3, 3>(bc), r);
			store(&azo::unchecked_access(out, column), r);
		}
#endif
		// NOLINTEND(*-pro-type-reinterpret-cast)
	}
} // namespace azo::math
