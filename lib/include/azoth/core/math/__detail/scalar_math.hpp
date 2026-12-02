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
#include "azoth/base/pp/noexcept.hpp"

// A plain windows.h defines small as char through rpcndr.h. ccmath names a local small.
#pragma push_macro("small")
#undef small
// Without NOMINMAX it also defines min and max. ccmath calls std::min and std::max bare.
#pragma push_macro("min")
#pragma push_macro("max")
#undef min
#undef max
#include <ccmath/math/basic/fabs.hpp>
#include <ccmath/math/basic/fma.hpp>
#include <ccmath/math/compare/isfinite.hpp>
#include <ccmath/math/nearest/floor.hpp>
#include <ccmath/math/power/sqrt.hpp>
#include <ccmath/math/trig/acos.hpp>
#include <ccmath/math/trig/asin.hpp>
#include <ccmath/math/trig/atan2.hpp>
#include <ccmath/math/trig/cos.hpp>
#include <ccmath/math/trig/sin.hpp>
#include <ccmath/math/trig/tan.hpp>
#pragma pop_macro("max")
#pragma pop_macro("min")
#pragma pop_macro("small")

#include <cmath>
#include <concepts>
#include <limits>

#ifndef AZOTH_SCALAR_RSQRT_BUILTIN
	#if (AZOTH_COMPILER_CLANG || AZOTH_COMPILER_GCC) && defined(__has_builtin)
		#if AZOTH_CPU_ARM && __has_builtin(__builtin_neon_vrsqrte_v) && __has_builtin(__builtin_neon_vrsqrts_v)
			#define AZOTH_SCALAR_RSQRT_BUILTIN 1
		#elif AZOTH_CPU_X64 && __has_builtin(__builtin_ia32_rsqrtss)
			#define AZOTH_SCALAR_RSQRT_BUILTIN 1
		#else
			#define AZOTH_SCALAR_RSQRT_BUILTIN 0
		#endif
	#else
		#define AZOTH_SCALAR_RSQRT_BUILTIN 0
	#endif
#endif

#if !AZOTH_SCALAR_RSQRT_BUILTIN
	#if AZOTH_CPU_ARM
		#include <arm_neon.h>
	#elif AZOTH_CPU_X64
		#include <immintrin.h>
	#endif
#endif

namespace azo::math::detail_math
{
	template <std::floating_point Scalar>
	[[nodiscard]] constexpr bool is_finite(Scalar const value) AZO_NOEXCEPT
	{
		return ccm::isfinite(value);
	}

	template <std::floating_point Scalar>
	[[nodiscard]] constexpr bool approx_equal(Scalar const a, Scalar const b, Scalar const absoluteTolerance, Scalar const relativeTolerance) AZO_NOEXCEPT
	{
		if (!(absoluteTolerance >= 0) || !(relativeTolerance >= 0) || !is_finite(absoluteTolerance) || !is_finite(relativeTolerance))
		{
			return false;
		}

		if (a == b)
		{
			return true;
		}

		if (!is_finite(a) || !is_finite(b))
		{
			return false;
		}

		Scalar const magnitudeA = a < 0 ? -a : a;
		Scalar const magnitudeB = b < 0 ? -b : b;
		if ((a < 0) != (b < 0))
		{
			if (magnitudeA <= absoluteTolerance && magnitudeB <= absoluteTolerance - magnitudeA)
			{
				return true;
			}
		}
		else
		{
			Scalar const difference = magnitudeA > magnitudeB ? magnitudeA - magnitudeB : magnitudeB - magnitudeA;
			if (difference <= absoluteTolerance)
			{
				return true;
			}
		}

		Scalar const scale				= magnitudeA > magnitudeB ? magnitudeA : magnitudeB;
		Scalar const relativeDifference = (a / scale) - (b / scale);

		return (relativeDifference < 0 ? -relativeDifference : relativeDifference) <= relativeTolerance;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float abs(float const x)
	{
		return ccm::abs(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double abs(double const x)
	{
		return ccm::abs(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float floor(float const x)
	{
		if consteval
		{
			return ccm::floor(x);
		}

		return std::floor(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double floor(double const x)
	{
		if consteval
		{
			return ccm::floor(x);
		}

		return std::floor(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double fma(double const x, double const y, double const z)
	{
		if consteval
		{
			return ccm::fma(x, y, z);
		}

		return std::fma(x, y, z);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float sqrt(float const x)
	{
		if consteval
		{
			return ccm::sqrt(x);
		}

#if (AZOTH_COMPILER_CLANG || AZOTH_COMPILER_GCC) && defined(__has_builtin)
	#if __has_builtin(__builtin_sqrtf)
		return __builtin_sqrtf(x);
	#else
		return std::sqrt(x);
	#endif
#elif AZOTH_CPU_ARM
		return vget_lane_f32(vsqrt_f32(vdup_n_f32(x)), 0);
#elif AZOTH_CPU_X64
		return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x)));
#else
		return std::sqrt(x);
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double sqrt(double const x)
	{
		return ccm::sqrt(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float rsqrt(float const x)
	{
		if consteval
		{
			return 1.0f / ccm::sqrt(x);
		}

#if AZOTH_SCALAR_RSQRT_BUILTIN && AZOTH_CPU_ARM
		using simd_i8x8_t  = signed char __attribute__((__vector_size__(8)));
		using simd_f32x2_t = float __attribute__((__vector_size__(8)));

		simd_f32x2_t const xv{ x, x };
		auto e					= __builtin_bit_cast(simd_f32x2_t, __builtin_neon_vrsqrte_v(__builtin_bit_cast(simd_i8x8_t, xv), 9));
		simd_f32x2_t const prod = xv * e;
		auto const step =
			__builtin_bit_cast(simd_f32x2_t, __builtin_neon_vrsqrts_v(__builtin_bit_cast(simd_i8x8_t, prod), __builtin_bit_cast(simd_i8x8_t, e), 9));
		e = e * step;
		return e[0];
#elif AZOTH_SCALAR_RSQRT_BUILTIN && AZOTH_CPU_X64
		using simd_f32x4_t = float __attribute__((__vector_size__(16)));

		simd_f32x4_t const xv{ x, 0.0f, 0.0f, 0.0f };
		float const e = __builtin_ia32_rsqrtss(xv)[0];
		return e * (1.5f - (0.5f * x * e * e));
#elif AZOTH_CPU_ARM
		float32x2_t const xv = vdup_n_f32(x);
		float32x2_t e		 = vrsqrte_f32(xv);
		e					 = vmul_f32(e, vrsqrts_f32(vmul_f32(xv, e), e));
		return vget_lane_f32(e, 0);
#elif AZOTH_CPU_X64
		__m128 const xv			 = _mm_set_ss(x);
		__m128 e				 = _mm_rsqrt_ss(xv);
		__m128 const halfX		 = _mm_mul_ss(_mm_set_ss(0.5f), xv);
		__m128 const threeHalves = _mm_set_ss(1.5f);
		e						 = _mm_mul_ss(e, _mm_sub_ss(threeHalves, _mm_mul_ss(halfX, _mm_mul_ss(e, e))));
		return _mm_cvtss_f32(e);
#else
		return 1.0f / std::sqrt(x);
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double rsqrt(double const x)
	{
		if consteval
		{
			return 1.0 / ccm::sqrt(x);
		}

		return 1.0 / std::sqrt(x);
	}

	template <class Vector>
	[[nodiscard]] AZO_FORCE_INLINE constexpr auto normalization_scale(Vector const a)
	{
		using Scalar = decltype(a.x);
		Scalar scale = abs(a.x);
		auto include = [&](Scalar const component)
		{
			Scalar const magnitude = abs(component);
			if (magnitude > scale)
			{
				scale = magnitude;
			}
		};

		include(a.y);
		if constexpr (requires { a.z; })
		{
			include(a.z);
		}

		if constexpr (requires { a.w; })
		{
			include(a.w);
		}

		return scale > 0 && is_finite(scale) ? scale : Scalar{ 1 };
	}

	template <class Vector>
	[[nodiscard]] AZO_FORCE_INLINE constexpr Vector normalize_vector(Vector const a)
	{
		using Scalar			 = decltype(a.x);
		auto const lengthSquared = dot(a, a);
		if (lengthSquared >= (std::numeric_limits<Scalar>::min)() * 4 && lengthSquared <= (std::numeric_limits<Scalar>::max)() / 4)
		{
			return a * rsqrt(lengthSquared);
		}

		auto const scaled			   = a / normalization_scale(a);
		auto const scaledLengthSquared = dot(scaled, scaled);
		if (scaledLengthSquared <= 0)
		{
			return a;
		}

		return scaled * rsqrt(scaledLengthSquared);
	}

	template <class Plane>
	[[nodiscard]] AZO_FORCE_INLINE constexpr Plane normalize_plane(Plane const p)
	{
		using Scalar			 = decltype(p.d);
		auto const lengthSquared = dot(p.normal, p.normal);
		if (lengthSquared >= (std::numeric_limits<Scalar>::min)() * 4 && lengthSquared <= (std::numeric_limits<Scalar>::max)() / 4)
		{
			auto const inv = rsqrt(lengthSquared);
			return { p.normal * inv, p.d * inv };
		}

		auto const scale			   = normalization_scale(p.normal);
		auto const normal			   = p.normal / scale;
		auto const scaledLengthSquared = dot(normal, normal);
		if (scaledLengthSquared <= 0)
		{
			return p;
		}

		auto const inv		= rsqrt(scaledLengthSquared);
		auto const distance = scale < 1 && abs(p.d) >= (std::numeric_limits<Scalar>::max)() * scale ? (p.d * inv) / scale : (p.d / scale) * inv;

		return { normal * inv, distance };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float sin(float const x)
	{
		return ccm::sin(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double sin(double const x)
	{
		return ccm::sin(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float cos(float const x)
	{
		return ccm::cos(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double cos(double const x)
	{
		return ccm::cos(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float tan(float const x)
	{
		return ccm::tan(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double tan(double const x)
	{
		return ccm::tan(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float atan2(float const y, float const x)
	{
		return ccm::atan2(y, x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double atan2(double const y, double const x)
	{
		return ccm::atan2(y, x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float asin(float const x)
	{
		return ccm::asin(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double asin(double const x)
	{
		return ccm::asin(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr float acos(float const x)
	{
		return ccm::acos(x);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr double acos(double const x)
	{
		return ccm::acos(x);
	}
} // namespace azo::math::detail_math
