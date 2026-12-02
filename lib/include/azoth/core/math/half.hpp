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
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/math/__detail/scalar_math.hpp"
#include "azoth/core/math/vec2.hpp"
#include "azoth/core/math/vec4.hpp"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

// platform.hpp requires F16C on x64. Define either switch as 0 to force the bit path.
#ifndef AZOTH_HALF_USE_F16C
	#define AZOTH_HALF_USE_F16C AZOTH_CPU_X64
#endif

// MSVC omits its half conversion intrinsics in distinct NEON types mode.
#ifndef AZOTH_HALF_USE_NEON
	#if AZOTH_CPU_ARM && !defined(_ARM64_DISTINCT_NEON_TYPES)
		#define AZOTH_HALF_USE_NEON 1
	#else
		#define AZOTH_HALF_USE_NEON 0
	#endif
#endif

#if AZOTH_HALF_USE_F16C && AZOTH_HALF_USE_NEON
	#error AZOTH_HALF_USE_F16C and AZOTH_HALF_USE_NEON cannot both be 1.
#elif AZOTH_HALF_USE_F16C && !AZOTH_CPU_X64
	#error AZOTH_HALF_USE_F16C needs an x86-64 target.
#elif AZOTH_HALF_USE_NEON && !AZOTH_CPU_ARM
	#error AZOTH_HALF_USE_NEON needs an AArch64 target.
#endif

#if AZOTH_HALF_USE_NEON
	#include <arm_neon.h>
#elif AZOTH_HALF_USE_F16C
	#include <immintrin.h>
#endif

#ifndef AZOTH_HALF_INLINE_BUILTIN
	#if (AZOTH_COMPILER_CLANG || AZOTH_COMPILER_GCC)
		#if AZOTH_HAS_BUILTIN(__builtin_convertvector)
			#if AZOTH_HALF_USE_NEON
				#define AZOTH_HALF_INLINE_BUILTIN 1
			#elif AZOTH_HALF_USE_F16C && defined(__FLT16_MAX__)
				#define AZOTH_HALF_INLINE_BUILTIN 1
			#else
				#define AZOTH_HALF_INLINE_BUILTIN 0
			#endif
		#else
			#define AZOTH_HALF_INLINE_BUILTIN 0
		#endif
	#else
		#define AZOTH_HALF_INLINE_BUILTIN 0
	#endif
#endif

#if AZOTH_HALF_INLINE_BUILTIN && !(AZOTH_HALF_USE_F16C || AZOTH_HALF_USE_NEON)
	#error AZOTH_HALF_INLINE_BUILTIN needs AZOTH_HALF_USE_F16C or AZOTH_HALF_USE_NEON.
#endif

namespace azo::math
{
	static_assert(sizeof(float) == sizeof(std::uint32_t));
	static_assert(std::numeric_limits<float>::is_iec559 && std::numeric_limits<float>::radix == 2 && std::numeric_limits<float>::digits == 24 &&
				  std::numeric_limits<float>::min_exponent == -125 && std::numeric_limits<float>::max_exponent == 128);

	namespace detail_math
	{
		inline constexpr bool half_native_is_hardware = AZOTH_HALF_USE_F16C || AZOTH_HALF_USE_NEON;
		inline constexpr bool half_inline_builtin	  = AZOTH_HALF_INLINE_BUILTIN;

#if AZOTH_HALF_INLINE_BUILTIN
	#if AZOTH_HALF_USE_NEON
		using native_half_t = __fp16;
	#else
		using native_half_t = _Float16;
	#endif
		using native_half4_t  = native_half_t __attribute__((__vector_size__(8)));
		using native_float4_t = float __attribute__((__vector_size__(16)));
#endif

#if AZOTH_HALF_USE_F16C || AZOTH_HALF_USE_NEON
	#if AZOTH_HALF_USE_F16C
		using simd_float4_t = __m128;
	#else
		using simd_float4_t = float32x4_t;
	#endif

		template <typename T>
		inline constexpr bool float4_members_v = requires
		{
			requires std::is_same_v<decltype(T::x), float>;
			requires std::is_same_v<decltype(T::y), float>;
			requires std::is_same_v<decltype(T::z), float>;
			requires std::is_same_v<decltype(T::w), float>;
		};

		template <typename T>
		inline constexpr bool packed_float4_layout_v = []
		{
			if constexpr (float4_members_v<T> && std::is_standard_layout_v<T> && std::is_trivially_copyable_v<T> && sizeof(T) == sizeof(simd_float4_t))
			{
				return offsetof(T, x) == 0 && offsetof(T, y) == sizeof(float) && offsetof(T, z) == 2 * sizeof(float) && offsetof(T, w) == 3 * sizeof(float);
			}
			else
			{
				return false;
			}
		}();

		// bit_cast avoids pointer aliasing and needs no register alignment.
		template <typename T>
		requires float4_members_v<T>
		[[nodiscard]] AZO_FORCE_INLINE simd_float4_t float4_to_simd(T const & v)
		{
			if constexpr (packed_float4_layout_v<T>)
			{
				return std::bit_cast<simd_float4_t>(v);
			}
			else
			{
	#if AZOTH_HALF_USE_F16C
				return _mm_setr_ps(v.x, v.y, v.z, v.w);
	#else
				float32x4_t lanes = vdupq_n_f32(v.x);
				lanes			  = vsetq_lane_f32(v.y, lanes, 1);
				lanes			  = vsetq_lane_f32(v.z, lanes, 2);
				return vsetq_lane_f32(v.w, lanes, 3);
	#endif
			}
		}

		template <typename T>
		requires float4_members_v<T> && (packed_float4_layout_v<T> || std::is_default_constructible_v<T>)
		[[nodiscard]] AZO_FORCE_INLINE T float4_from_simd(simd_float4_t const v)
		{
			if constexpr (packed_float4_layout_v<T>)
			{
				return std::bit_cast<T>(v);
			}
			else
			{
				// Set by name because brace order follows declaration order.
				T out{};
	#if AZOTH_HALF_USE_F16C
				out.x = _mm_cvtss_f32(v);
				out.y = _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 1, 1, 1)));
				out.z = _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 2, 2, 2)));
				out.w = _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(3, 3, 3, 3)));
	#else
				out.x = vgetq_lane_f32(v, 0);
				out.y = vgetq_lane_f32(v, 1);
				out.z = vgetq_lane_f32(v, 2);
				out.w = vgetq_lane_f32(v, 3);
	#endif
				return out;
			}
		}
#endif

		[[nodiscard]] constexpr std::uint16_t float_to_half_bits(float const f)
		{
			auto x					 = std::bit_cast<std::uint32_t>(f);
			std::uint32_t const sign = (x >> 16) & 0x8000u;
			x &= 0x7fffffffu;

			if (x >= 0x47800000u)
			{
				// Preserve the sign and high payload bits when quieting a NaN.
				return static_cast<std::uint16_t>(sign | (x > 0x7f800000u ? 0x7e00u | ((x >> 13) & 0x3ffu) : 0x7c00u));
			}

			if (x >= 0x38800000u)
			{
				// Rebias the exponent and round to nearest even. A mantissa carry rounds 65520 and up to infinity.
				x += (static_cast<std::uint32_t>(15 - 127) << 23) + 0xfffu + ((x >> 13) & 1u);
				return static_cast<std::uint16_t>(sign | (x >> 13));
			}

			std::uint32_t const exponent = x >> 23;
			if (exponent < 102u)
			{
				return static_cast<std::uint16_t>(sign);
			}

			// Subnormal half: the 24-bit significand in units of 2^-24 rounded to nearest even.
			std::uint32_t const significand = (x & 0x7fffffu) | 0x800000u;
			std::uint32_t const shift		= 126u - exponent;
			std::uint32_t const quotient	= significand >> shift;
			std::uint32_t const remainder	= significand & ((1u << shift) - 1u);
			std::uint32_t const halfway		= 1u << (shift - 1u);
			std::uint32_t const roundUp		= (remainder > halfway || (remainder == halfway && (quotient & 1u) != 0u)) ? 1u : 0u;

			return static_cast<std::uint16_t>(sign | (quotient + roundUp));
		}

		[[nodiscard]] constexpr float half_bits_to_float(std::uint16_t const h)
		{
			std::uint32_t const bits	 = h;
			std::uint32_t const sign	 = (bits & 0x8000u) << 16;
			std::uint32_t const exponent = (bits >> 10) & 0x1fu;
			std::uint32_t mantissa		 = bits & 0x3ffu;
			if (exponent == 0x1fu)
			{
				// Infinity or NaN quieted with its payload kept.
				return std::bit_cast<float>(sign | 0x7f800000u | (mantissa != 0u ? 0x400000u : 0u) | (mantissa << 13));
			}

			if (exponent != 0u)
			{
				return std::bit_cast<float>(sign | ((exponent + 112u) << 23) | (mantissa << 13));
			}

			if (mantissa == 0u)
			{
				return std::bit_cast<float>(sign);
			}

			std::uint32_t biased = 113u;
			while ((mantissa & 0x400u) == 0u)
			{
				mantissa <<= 1;
				--biased;
			}

			return std::bit_cast<float>(sign | (biased << 23) | ((mantissa & 0x3ffu) << 13));
		}

		[[nodiscard]] inline std::uint16_t float_to_half_native(float const f)
		{
#if AZOTH_HALF_USE_F16C
			return static_cast<std::uint16_t>(_cvtss_sh(f, _MM_FROUND_TO_NEAREST_INT));
#elif AZOTH_HALF_USE_NEON
			// Every compiler has the vector intrinsic. MSVC has no __fp16.
			return static_cast<std::uint16_t>(std::bit_cast<std::uint64_t>(vcvt_f16_f32(vdupq_n_f32(f))));
#else
			return float_to_half_bits(f);
#endif
		}

		[[nodiscard]] inline float half_to_float_native(std::uint16_t const h)
		{
#if AZOTH_HALF_USE_F16C
			return _cvtsh_ss(h);
#elif AZOTH_HALF_USE_NEON
			return vgetq_lane_f32(vcvt_f32_f16(std::bit_cast<float16x4_t>(std::uint64_t{ h })), 0);
#else
			return half_bits_to_float(h);
#endif
		}
	} // namespace detail_math

	/**
	 * \brief IEEE 754 binary16 storage for GPU data.
	 */
	struct half_t
	{
		constexpr half_t() = default;

		constexpr explicit half_t(float const f) : m_bits(fromFloat(f)) {}

		[[nodiscard]] AZO_FORCE_INLINE constexpr std::uint16_t to_bits() const
		{
			return m_bits;
		}

		[[nodiscard]] static constexpr half_t from_bits(std::uint16_t const b)
		{
			half_t h;
			h.m_bits = b;

			return h;
		}

		[[nodiscard]] AZO_FORCE_INLINE constexpr explicit operator float() const
		{
			if consteval
			{
				return detail_math::half_bits_to_float(m_bits);
			}

#if AZOTH_HALF_INLINE_BUILTIN
			return static_cast<float>(std::bit_cast<detail_math::native_half_t>(m_bits));
#else
			return detail_math::half_to_float_native(m_bits);
#endif
		}

		[[nodiscard]] AZO_FORCE_INLINE constexpr bool operator==(half_t const other) const
		{
			return (((m_bits | other.m_bits) & 0x7fffu) == 0u) || (m_bits == other.m_bits && (m_bits & 0x7fffu) <= 0x7c00u);
		}

	private:
		[[nodiscard]] AZO_FORCE_INLINE static constexpr std::uint16_t fromFloat(float const f)
		{
			if consteval
			{
				return detail_math::float_to_half_bits(f);
			}

#if AZOTH_HALF_INLINE_BUILTIN
			return std::bit_cast<std::uint16_t>(static_cast<detail_math::native_half_t>(f));
#else
			return detail_math::float_to_half_native(f);
#endif
		}

		std::uint16_t m_bits { 0 };
	};

	/**
	 * \brief Two halves laid out as shader half2 and format::eRG16Float.
	 */
	struct alignas(4) vec2h_t
	{
		half_t x;
		half_t y;

		[[nodiscard]] constexpr bool operator==(vec2h_t const &) const = default;

		[[nodiscard]] constexpr half_t & operator[](int const i) &
		{
			AZO_ASSERT(i >= 0 && i < 2);
			if (i == 0)
			{
				return x;
			}

			return y;
		}

		[[nodiscard]] constexpr half_t const & operator[](int const i) const &
		{
			AZO_ASSERT(i >= 0 && i < 2);
			if (i == 0)
			{
				return x;
			}

			return y;
		}

		[[nodiscard]] constexpr half_t && operator[](int const i) &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] constexpr half_t const && operator[](int const i) const &&
		{
			return std::move((*this)[i]);
		}
	};

	/**
	 * \brief Four halves laid out as shader half4 and format::eRGBA16Float.
	 */
	struct alignas(8) vec4h_t
	{
		half_t x;
		half_t y;
		half_t z;
		half_t w;

		[[nodiscard]] constexpr bool operator==(vec4h_t const &) const = default;

		[[nodiscard]] constexpr half_t & operator[](int const i) &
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

		[[nodiscard]] constexpr half_t const & operator[](int const i) const &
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

		[[nodiscard]] constexpr half_t && operator[](int const i) &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] constexpr half_t const && operator[](int const i) const &&
		{
			return std::move((*this)[i]);
		}
	};

	namespace detail_math
	{
		[[nodiscard]] inline vec4h_t to_half_native(vec4f_t const & v)
		{
#if AZOTH_HALF_USE_F16C
			__m128i const packed = _mm_cvtps_ph(float4_to_simd(v), _MM_FROUND_TO_NEAREST_INT);
			return std::bit_cast<vec4h_t>(_mm_cvtsi128_si64(packed));
#elif AZOTH_HALF_USE_NEON
			return std::bit_cast<vec4h_t>(vcvt_f16_f32(float4_to_simd(v)));
#else
			return { half_t{ v.x }, half_t{ v.y }, half_t{ v.z }, half_t{ v.w } };
#endif
		}

		[[nodiscard]] inline vec4f_t to_float_native(vec4h_t const v)
		{
#if AZOTH_HALF_USE_F16C
			return float4_from_simd<vec4f_t>(_mm_cvtph_ps(_mm_cvtsi64_si128(std::bit_cast<std::int64_t>(v))));
#elif AZOTH_HALF_USE_NEON
			return float4_from_simd<vec4f_t>(vcvt_f32_f16(std::bit_cast<float16x4_t>(v)));
#else
			return { static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z), static_cast<float>(v.w) };
#endif
		}
	} // namespace detail_math

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2h_t to_half(vec2f_t const v)
	{
		return {
			.x = half_t{ v.x },
			.y = half_t{ v.y },
		};
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec2f_t to_float(vec2h_t const v)
	{
		return { static_cast<float>(v.x), static_cast<float>(v.y) };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4h_t to_half(vec4f_t const v)
	{
		if consteval
		{
			return {
				.x = half_t{ v.x },
				.y = half_t{ v.y },
				.z = half_t{ v.z },
				.w = half_t{ v.w },
			};
		}

#if AZOTH_HALF_INLINE_BUILTIN
		auto const fv = std::bit_cast<detail_math::native_float4_t>(v);
		return std::bit_cast<vec4h_t>(__builtin_convertvector(fv, detail_math::native_half4_t));
#else
		return detail_math::to_half_native(v);
#endif
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4f_t to_float(vec4h_t const v)
	{
		if consteval
		{
			return { static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z), static_cast<float>(v.w) };
		}

#if AZOTH_HALF_INLINE_BUILTIN
		auto const hv = std::bit_cast<detail_math::native_half4_t>(v);
		return std::bit_cast<vec4f_t>(__builtin_convertvector(hv, detail_math::native_float4_t));
#else
		return detail_math::to_float_native(v);
#endif
	}

	[[nodiscard]] constexpr bool is_finite(half_t const value) AZO_NOEXCEPT
	{
		return (value.to_bits() & 0x7c00U) != 0x7c00U;
	}

	[[nodiscard]] constexpr bool approx_equal(half_t const a, half_t const b, float const absoluteTolerance, float const relativeTolerance)
	{
		return detail_math::approx_equal(static_cast<float>(a), static_cast<float>(b), absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] constexpr bool is_finite(vec2h_t const v) AZO_NOEXCEPT
	{
		return is_finite(v.x) && is_finite(v.y);
	}

	[[nodiscard]] constexpr bool approx_equal(vec2h_t const a, vec2h_t const b, float const absoluteTolerance, float const relativeTolerance)
	{
		return approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) && approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance);
	}

	[[nodiscard]] constexpr bool is_finite(vec4h_t const v) AZO_NOEXCEPT
	{
		return is_finite(v.x) && is_finite(v.y) && is_finite(v.z) && is_finite(v.w);
	}

	[[nodiscard]] constexpr bool approx_equal(vec4h_t const a, vec4h_t const b, float const absoluteTolerance, float const relativeTolerance)
	{
		return approx_equal(a.x, b.x, absoluteTolerance, relativeTolerance) && approx_equal(a.y, b.y, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.z, b.z, absoluteTolerance, relativeTolerance) && approx_equal(a.w, b.w, absoluteTolerance, relativeTolerance);
	}

} // namespace azo::math

#undef AZOTH_HALF_USE_F16C
#undef AZOTH_HALF_USE_NEON
#undef AZOTH_HALF_INLINE_BUILTIN
