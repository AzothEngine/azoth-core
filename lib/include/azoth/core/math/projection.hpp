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
#include "azoth/core/math/mat4.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/core/math/vec4.hpp"

namespace azo::math
{
	namespace detail_math
	{
		template <class Matrix, bool ReverseZ, class Scalar>
		[[nodiscard]] AZO_FORCE_INLINE constexpr Matrix perspective_projection(Scalar fovy, Scalar aspect, Scalar nearZ, Scalar farZ)
		{
			AZO_ENFORCE(aspect != 0 && nearZ != farZ);
			Scalar const tanHalfFovy = detail_math::tan(fovy * Scalar{ 0.5 });
			AZO_ENFORCE(tanHalfFovy != 0);
			Scalar const focal = 1 / tanHalfFovy;

			Scalar const depthScale = ReverseZ ? nearZ / (farZ - nearZ) : farZ / (nearZ - farZ);
			Scalar const depthOffset = ReverseZ ? (farZ * nearZ) / (farZ - nearZ) : -(farZ * nearZ) / (farZ - nearZ);

			return {
				{ focal / aspect, 0, 0, 0 },
				{ 0, focal, 0, 0 },
				{ 0, 0, depthScale, -1 },
				{ 0, 0, depthOffset, 0 },
			};
		}

		template <class Matrix, class Scalar>
		[[nodiscard]] AZO_FORCE_INLINE constexpr Matrix orthographic_projection(Scalar left, Scalar right, Scalar bottom, Scalar top, Scalar nearZ, Scalar farZ)
		{
			AZO_ENFORCE(right != left && top != bottom && farZ != nearZ);
			Scalar const width = right - left;
			Scalar const height = top - bottom;
			Scalar const depth = farZ - nearZ;

			return {
				{ 2 / width, 0, 0, 0 },
				{ 0, 2 / height, 0, 0 },
				{ 0, 0, -1 / depth, 0 },
				{ -(right + left) / width, -(top + bottom) / height, -nearZ / depth, 1 },
			};
		}

		template <class Matrix, class Vector>
		[[nodiscard]] AZO_FORCE_INLINE constexpr Matrix look_at_matrix(Vector const eye, Vector const center, Vector const up)
		{
			Vector const forward = normalize(center - eye);
			Vector const side = normalize(cross(forward, up));
			Vector const cameraUp = cross(side, forward);

			return {
				{ side.x, cameraUp.x, -forward.x, 0 },
				{ side.y, cameraUp.y, -forward.y, 0 },
				{ side.z, cameraUp.z, -forward.z, 0 },
				{ -dot(side, eye), -dot(cameraUp, eye), dot(forward, eye), 1 },
			};
		}
	}

	/**
	 * \brief Right-handed with zero-to-one depth and y-up clip space (rhi::clip_space_convention::eYUp).
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t perspective_vk(float const fovy, float const aspect, float const nearZ, float const farZ)
	{
		return detail_math::perspective_projection<mat4f_t, false>(fovy, aspect, nearZ, farZ);
	}

	/**
	 * \brief Right-handed y-up reverse-Z. Maps near to 1 and far to 0 for better far precision.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t perspective_vk_reverse_z(float const fovy, float const aspect, float const nearZ, float const farZ)
	{
		return detail_math::perspective_projection<mat4f_t, true>(fovy, aspect, nearZ, farZ);
	}

	/**
	 * \brief Right-handed with zero-to-one depth and y-up clip space (rhi::clip_space_convention::eYUp).
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t ortho_vk(
		float const left, float const right, float const bottom, float const top, float const nearZ, float const farZ)
	{
		return detail_math::orthographic_projection<mat4f_t>(left, right, bottom, top, nearZ, farZ);
	}

	/**
	 * \brief Right-handed look-at. The camera looks down negative z in view space.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t look_at(vec3f_t const eye, vec3f_t const center, vec3f_t const up)
	{
		return detail_math::look_at_matrix<mat4f_t>(eye, center, up);
	}

	/**
	 * \brief Right-handed with zero-to-one depth and y-up clip space (rhi::clip_space_convention::eYUp).
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t perspective_vk(double const fovy, double const aspect, double const nearZ, double const farZ)
	{
		return detail_math::perspective_projection<mat4d_t, false>(fovy, aspect, nearZ, farZ);
	}

	/**
	 * \brief Right-handed y-up reverse-Z. Maps near to 1 and far to 0 for better far precision.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t perspective_vk_reverse_z(double const fovy, double const aspect, double const nearZ, double const farZ)
	{
		return detail_math::perspective_projection<mat4d_t, true>(fovy, aspect, nearZ, farZ);
	}

	/**
	 * \brief Right-handed with zero-to-one depth and y-up clip space (rhi::clip_space_convention::eYUp).
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t ortho_vk(
		double const left, double const right, double const bottom, double const top, double const nearZ, double const farZ)
	{
		return detail_math::orthographic_projection<mat4d_t>(left, right, bottom, top, nearZ, farZ);
	}

	/**
	 * \brief Right-handed look-at. The camera looks down negative z in view space.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t look_at(vec3d_t const eye, vec3d_t const center, vec3d_t const up)
	{
		return detail_math::look_at_matrix<mat4d_t>(eye, center, up);
	}
} // namespace azo::math
