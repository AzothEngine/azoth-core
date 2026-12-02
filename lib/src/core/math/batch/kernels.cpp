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

#include "azoth/core/math/batch/kernels.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/core/math/batch/soa.hpp"
#include "azoth/core/math/frustum.hpp"
#include "azoth/core/math/__internal/types/mat4.hpp"
#include "azoth/core/math/plane.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/core/platform/cpu_features.hpp"
#include "azoth/core/profiling.hpp"

#include "transform_points_amx.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <ranges>
#include <span>

#if AZOTH_CPU_ARM
	#include <arm_neon.h>
#elif AZOTH_CPU_X64
	#include <immintrin.h>
#endif

namespace azo::math::batch
{
	void transform_points(soa_vec3_t const out, soa_vec3_const_t const in, mat4f_t const & m, std::size_t const count)
	{
		AZO_PROFILE_ZONE("math::batch::transform_points");
		AZO_PROFILE_ZONE_VALUE(count);
		float const m00 = m[0].x;
		float const m01 = m[1].x;
		float const m02 = m[2].x;
		float const m03 = m[3].x;
		float const m10 = m[0].y;
		float const m11 = m[1].y;
		float const m12 = m[2].y;
		float const m13 = m[3].y;
		float const m20 = m[0].z;
		float const m21 = m[1].z;
		float const m22 = m[2].z;
		float const m23 = m[3].z;

		std::span const inX{ in.x, count };
		std::span const inY{ in.y, count };
		std::span const inZ{ in.z, count };
		std::span const outX{ out.x, count };
		std::span const outY{ out.y, count };
		std::span const outZ{ out.z, count };

		std::size_t i = 0;
#if AZOTH_MATH_HAS_APPLE_AMX
		if (count >= detail_math::AmxMinPoints && cpu_features::get().supports(cpu_feature::eAppleAMX))
		{
			i = detail_math::transform_points_amx(out, in, m, count);
		}
#endif

#if AZOTH_CPU_ARM
		for (; i + 4 <= count; i += 4)
		{
			float32x4_t const x = vld1q_f32(inX.subspan(i, 4).data());
			float32x4_t const y = vld1q_f32(inY.subspan(i, 4).data());
			float32x4_t const z = vld1q_f32(inZ.subspan(i, 4).data());

			float32x4_t ox = vfmaq_n_f32(vfmaq_n_f32(vfmaq_n_f32(vdupq_n_f32(m03), x, m00), y, m01), z, m02);
			float32x4_t oy = vfmaq_n_f32(vfmaq_n_f32(vfmaq_n_f32(vdupq_n_f32(m13), x, m10), y, m11), z, m12);
			float32x4_t oz = vfmaq_n_f32(vfmaq_n_f32(vfmaq_n_f32(vdupq_n_f32(m23), x, m20), y, m21), z, m22);

			vst1q_f32(outX.subspan(i, 4).data(), ox);
			vst1q_f32(outY.subspan(i, 4).data(), oy);
			vst1q_f32(outZ.subspan(i, 4).data(), oz);
		}

#elif AZOTH_CPU_X64
		__m256 const r00 = _mm256_set1_ps(m00);
		__m256 const r01 = _mm256_set1_ps(m01);
		__m256 const r02 = _mm256_set1_ps(m02);
		__m256 const r03 = _mm256_set1_ps(m03);
		__m256 const r10 = _mm256_set1_ps(m10);
		__m256 const r11 = _mm256_set1_ps(m11);
		__m256 const r12 = _mm256_set1_ps(m12);
		__m256 const r13 = _mm256_set1_ps(m13);
		__m256 const r20 = _mm256_set1_ps(m20);
		__m256 const r21 = _mm256_set1_ps(m21);
		__m256 const r22 = _mm256_set1_ps(m22);
		__m256 const r23 = _mm256_set1_ps(m23);
		for (; i + 8 <= count; i += 8)
		{
			__m256 const x = _mm256_loadu_ps(inX.subspan(i, 8).data());
			__m256 const y = _mm256_loadu_ps(inY.subspan(i, 8).data());
			__m256 const z = _mm256_loadu_ps(inZ.subspan(i, 8).data());

			__m256 const ox = _mm256_fmadd_ps(z, r02, _mm256_fmadd_ps(y, r01, _mm256_fmadd_ps(x, r00, r03)));
			__m256 const oy = _mm256_fmadd_ps(z, r12, _mm256_fmadd_ps(y, r11, _mm256_fmadd_ps(x, r10, r13)));
			__m256 const oz = _mm256_fmadd_ps(z, r22, _mm256_fmadd_ps(y, r21, _mm256_fmadd_ps(x, r20, r23)));

			_mm256_storeu_ps(outX.subspan(i, 8).data(), ox);
			_mm256_storeu_ps(outY.subspan(i, 8).data(), oy);
			_mm256_storeu_ps(outZ.subspan(i, 8).data(), oz);
		}

#endif
		for (auto [dstX, dstY, dstZ, srcX, srcY, srcZ] :
			std::views::zip(outX.subspan(i), outY.subspan(i), outZ.subspan(i), inX.subspan(i), inY.subspan(i), inZ.subspan(i)))
		{
			// Read every input first because out may alias in. The fma order matches the vector paths so all round alike.
			float const x = srcX;
			float const y = srcY;
			float const z = srcZ;
			dstX		  = std::fma(z, m02, std::fma(y, m01, std::fma(x, m00, m03)));
			dstY		  = std::fma(z, m12, std::fma(y, m11, std::fma(x, m10, m13)));
			dstZ		  = std::fma(z, m22, std::fma(y, m21, std::fma(x, m20, m23)));
		}
	}

	void normalize_points(soa_vec3_t const points, std::size_t const count)
	{
		AZO_PROFILE_ZONE("math::batch::normalize_points");
		AZO_PROFILE_ZONE_VALUE(count);
		std::span const px{ points.x, count };
		std::span const py{ points.y, count };
		std::span const pz{ points.z, count };
		auto normalizeScalar = [&](std::size_t const first, std::size_t const length)
		{
			for (auto [vx, vy, vz] : std::views::zip(px.subspan(first, length), py.subspan(first, length), pz.subspan(first, length)))
			{
				auto const unit = normalize(vec3f_t{ vx, vy, vz });
				vx				= unit.x;
				vy				= unit.y;
				vz				= unit.z;
			}
		};

		std::size_t i = 0;

#if AZOTH_CPU_ARM
		for (; i + 4 <= count; i += 4)
		{
			float32x4_t const x = vld1q_f32(px.subspan(i, 4).data());
			float32x4_t const y = vld1q_f32(py.subspan(i, 4).data());
			float32x4_t const z = vld1q_f32(pz.subspan(i, 4).data());

			float32x4_t const lenSq	 = vfmaq_f32(vfmaq_f32(vmulq_f32(x, x), y, y), z, z);
			uint32x4_t const regular = vandq_u32(
				vcgeq_f32(lenSq, vdupq_n_f32(std::numeric_limits<float>::min() * 4)), vcleq_f32(lenSq, vdupq_n_f32(std::numeric_limits<float>::max() / 4)));
			if (vminvq_u32(regular) == 0)
			{
				normalizeScalar(i, 4);
				continue;
			}

			float32x4_t inv = vrsqrteq_f32(lenSq);
			inv				= vmulq_f32(inv, vrsqrtsq_f32(vmulq_f32(lenSq, inv), inv)); // one Newton step

			vst1q_f32(px.subspan(i, 4).data(), vmulq_f32(x, inv));
			vst1q_f32(py.subspan(i, 4).data(), vmulq_f32(y, inv));
			vst1q_f32(pz.subspan(i, 4).data(), vmulq_f32(z, inv));
		}
#elif AZOTH_CPU_X64
		__m256 const halfV		  = _mm256_set1_ps(0.5f);
		__m256 const threeHalvesV = _mm256_set1_ps(1.5f);
		for (; i + 8 <= count; i += 8)
		{
			__m256 const x = _mm256_loadu_ps(px.subspan(i, 8).data());
			__m256 const y = _mm256_loadu_ps(py.subspan(i, 8).data());
			__m256 const z = _mm256_loadu_ps(pz.subspan(i, 8).data());

			__m256 const lenSq	 = _mm256_fmadd_ps(z, z, _mm256_fmadd_ps(y, y, _mm256_mul_ps(x, x)));
			__m256 const regular = _mm256_and_ps(_mm256_cmp_ps(lenSq, _mm256_set1_ps(std::numeric_limits<float>::min() * 4), _CMP_GE_OQ),
				_mm256_cmp_ps(lenSq, _mm256_set1_ps(std::numeric_limits<float>::max() / 4), _CMP_LE_OQ));
			if (_mm256_movemask_ps(regular) != 0xff)
			{
				normalizeScalar(i, 8);
				continue;
			}

			// One Newton step refines the hardware reciprocal square root.
			__m256 inv		   = _mm256_rsqrt_ps(lenSq);
			__m256 const halfX = _mm256_mul_ps(halfV, lenSq);
			inv				   = _mm256_mul_ps(inv, _mm256_sub_ps(threeHalvesV, _mm256_mul_ps(halfX, _mm256_mul_ps(inv, inv))));

			_mm256_storeu_ps(px.subspan(i, 8).data(), _mm256_mul_ps(x, inv));
			_mm256_storeu_ps(py.subspan(i, 8).data(), _mm256_mul_ps(y, inv));
			_mm256_storeu_ps(pz.subspan(i, 8).data(), _mm256_mul_ps(z, inv));
		}
#endif

		normalizeScalar(i, count - i);
	}

	void frustum_cull_spheres(
		std::uint8_t * const visible, soa_vec3_const_t const centers, float const * const radii, frustumf_t const & f, std::size_t const count)
	{
		AZO_PROFILE_ZONE("math::batch::frustum_cull_spheres");
		AZO_PROFILE_ZONE_VALUE(count);
		std::span const visibleSpan{ visible, count };
		std::span const radiiSpan{ radii, count };
		std::span const centerX{ centers.x, count };
		std::span const centerY{ centers.y, count };
		std::span const centerZ{ centers.z, count };

		std::size_t i = 0;
#if AZOTH_CPU_ARM
		for (; i + 4 <= count; i += 4)
		{
			float32x4_t const cx		= vld1q_f32(centerX.subspan(i, 4).data());
			float32x4_t const cy		= vld1q_f32(centerY.subspan(i, 4).data());
			float32x4_t const cz		= vld1q_f32(centerZ.subspan(i, 4).data());
			float32x4_t const negRadius = vnegq_f32(vld1q_f32(radiiSpan.subspan(i, 4).data()));

			uint32x4_t culled = vdupq_n_u32(0);
			for (planef_t const & p : f.planes)
			{
				float32x4_t const dist = vfmaq_n_f32(vfmaq_n_f32(vfmaq_n_f32(vdupq_n_f32(p.d), cx, p.normal.x), cy, p.normal.y), cz, p.normal.z);
				culled				   = vorrq_u32(culled, vcltq_f32(dist, negRadius));
			}

			uint16x4_t const kept16	 = vmovn_u32(vandq_u32(vmvnq_u32(culled), vdupq_n_u32(1)));
			std::uint32_t const kept = vget_lane_u32(vreinterpret_u32_u8(vmovn_u16(vcombine_u16(kept16, kept16))), 0);
			std::memcpy(visibleSpan.subspan(i, 4).data(), &kept, sizeof(kept));
		}

#elif AZOTH_CPU_X64
		for (; i + 8 <= count; i += 8)
		{
			__m256 const cx		   = _mm256_loadu_ps(centerX.subspan(i, 8).data());
			__m256 const cy		   = _mm256_loadu_ps(centerY.subspan(i, 8).data());
			__m256 const cz		   = _mm256_loadu_ps(centerZ.subspan(i, 8).data());
			__m256 const negRadius = _mm256_sub_ps(_mm256_setzero_ps(), _mm256_loadu_ps(radiiSpan.subspan(i, 8).data()));

			__m256 culled = _mm256_setzero_ps();
			for (planef_t const & p : f.planes)
			{
				__m256 const dist = _mm256_fmadd_ps(cz,
					_mm256_set1_ps(p.normal.z),
					_mm256_fmadd_ps(cy, _mm256_set1_ps(p.normal.y), _mm256_fmadd_ps(cx, _mm256_set1_ps(p.normal.x), _mm256_set1_ps(p.d))));
				culled			  = _mm256_or_ps(culled, _mm256_cmp_ps(dist, negRadius, _CMP_LT_OQ));
			}

			__m256i const kept	 = _mm256_andnot_si256(_mm256_castps_si256(culled), _mm256_set1_epi32(1));
			__m128i const kept16 = _mm_packs_epi32(_mm256_castsi256_si128(kept), _mm256_extracti128_si256(kept, 1));
			_mm_storel_epi64(reinterpret_cast<__m128i *>(visibleSpan.subspan(i, 8).data()), _mm_packus_epi16(kept16, kept16)); // NOLINT(*-reinterpret-cast)
		}
#endif

		for (auto [out, cx, cy, cz, radius] :
			std::views::zip(visibleSpan.subspan(i), centerX.subspan(i), centerY.subspan(i), centerZ.subspan(i), radiiSpan.subspan(i)))
		{
			std::uint8_t kept = 1;
			for (planef_t const & p : f.planes)
			{
				if ((p.normal.x * cx) + (p.normal.y * cy) + (p.normal.z * cz) + p.d < -radius)
				{
					kept = 0;
					break;
				}
			}

			out = kept;
		}
	}

} // namespace azo::math::batch
