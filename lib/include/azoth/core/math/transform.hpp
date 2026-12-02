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
#include "azoth/core/math/mat3.hpp"
#include "azoth/core/math/mat4.hpp"
#include "azoth/core/math/quat.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/core/math/vec4.hpp"
#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	struct transformd_t;

	/**
	 * \brief Maps points as rotate(scale * p) + translation.
	 */
	struct transformf_t
	{
		quatf_t rotation{};
		vec3f_t translation{};
		vec3f_t scale{ 1.0f };

		constexpr transformf_t() = default;

		constexpr explicit transformf_t(transformd_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(transformf_t const &) const = default;

		constexpr transformf_t(quatf_t const r, vec3f_t const t, vec3f_t const s) : rotation(r), translation(t), scale(s) {}

		[[nodiscard]] static constexpr transformf_t identity()
		{
			return {};
		}
	};

	/**
	 * \brief Maps points as rotate(scale * p) + translation.
	 */
	struct transformd_t
	{
		quatd_t rotation{};
		vec3d_t translation{};
		vec3d_t scale{ 1.0 };

		constexpr transformd_t() = default;

		constexpr explicit transformd_t(transformf_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(transformd_t const &) const = default;

		constexpr transformd_t(quatd_t const r, vec3d_t const t, vec3d_t const s) : rotation(r), translation(t), scale(s) {}

		[[nodiscard]] static constexpr transformd_t identity()
		{
			return {};
		}
	};

	constexpr transformf_t::transformf_t(transformd_t const & v) AZO_NOEXCEPT
		: rotation(static_cast<quatf_t>(v.rotation)),
		  translation(static_cast<vec3f_t>(v.translation)),
		  scale(static_cast<vec3f_t>(v.scale))
	{
	}

	constexpr transformd_t::transformd_t(transformf_t const & v) AZO_NOEXCEPT
		: rotation(static_cast<quatd_t>(v.rotation)),
		  translation(static_cast<vec3d_t>(v.translation)),
		  scale(static_cast<vec3d_t>(v.scale))
	{
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t transform_point(transformf_t const & x, vec3f_t const p)
	{
		return rotate(x.rotation, x.scale * p) + x.translation;
	}

	/**
	 * \brief Transforms vectors by scale and rotation without translation.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3f_t transform_vector(transformf_t const & x, vec3f_t const v)
	{
		return rotate(x.rotation, x.scale * v);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4f_t to_mat4(transformf_t const & x)
	{
		mat3f_t const r	 = to_mat3(x.rotation);
		vec3f_t const c0 = r[0] * x.scale.x;
		vec3f_t const c1 = r[1] * x.scale.y;
		vec3f_t const c2 = r[2] * x.scale.z;

		return { vec4f_t{ c0, 0.0f }, vec4f_t{ c1, 0.0f }, vec4f_t{ c2, 0.0f }, vec4f_t{ x.translation, 1.0f } };
	}

	/**
	 * \brief Applies b then a. Exact for uniform scale and approximate otherwise (QVV cannot hold shear).
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr transformf_t operator*(transformf_t const & a, transformf_t const & b)
	{
		return { a.rotation * b.rotation, transform_point(a, b.translation), a.scale * b.scale };
	}

	/**
	 * \brief Exact for uniform nonzero scale. Non-uniform scale generally needs a matrix.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr transformf_t inverse(transformf_t const & x)
	{
		if (x.scale.x == 0.0f || x.scale.y == 0.0f || x.scale.z == 0.0f) [[unlikely]]
		{
			AZO_ENFORCE(x.scale.x != 0.0f && x.scale.y != 0.0f && x.scale.z != 0.0f);
		}

		quatf_t const invRotation	 = conjugate(x.rotation);
		vec3f_t const invScale		 = { 1.0f / x.scale.x, 1.0f / x.scale.y, 1.0f / x.scale.z };
		vec3f_t const invTranslation = invScale * rotate(invRotation, -x.translation);

		return { invRotation, invTranslation, invScale };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t transform_point(transformd_t const & x, vec3d_t const p)
	{
		return rotate(x.rotation, x.scale * p) + x.translation;
	}

	/**
	 * \brief Transforms vectors by scale and rotation without translation.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr vec3d_t transform_vector(transformd_t const & x, vec3d_t const v)
	{
		return rotate(x.rotation, x.scale * v);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr mat4d_t to_mat4(transformd_t const & x)
	{
		mat3d_t const r	 = to_mat3(x.rotation);
		vec3d_t const c0 = r[0] * x.scale.x;
		vec3d_t const c1 = r[1] * x.scale.y;
		vec3d_t const c2 = r[2] * x.scale.z;

		return { vec4d_t{ c0, 0.0 }, vec4d_t{ c1, 0.0 }, vec4d_t{ c2, 0.0 }, vec4d_t{ x.translation, 1.0 } };
	}

	/**
	 * \brief Applies b then a. Exact for uniform scale and approximate otherwise (QVV cannot hold shear).
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr transformd_t operator*(transformd_t const & a, transformd_t const & b)
	{
		return { a.rotation * b.rotation, transform_point(a, b.translation), a.scale * b.scale };
	}

	/**
	 * \brief Exact for uniform nonzero scale. Non-uniform scale generally needs a matrix.
	 */
	[[nodiscard]] AZO_FORCE_INLINE constexpr transformd_t inverse(transformd_t const & x)
	{
		if (x.scale.x == 0.0 || x.scale.y == 0.0 || x.scale.z == 0.0) [[unlikely]]
		{
			AZO_ENFORCE(x.scale.x != 0.0 && x.scale.y != 0.0 && x.scale.z != 0.0);
		}

		quatd_t const invRotation	 = conjugate(x.rotation);
		vec3d_t const invScale		 = { 1.0 / x.scale.x, 1.0 / x.scale.y, 1.0 / x.scale.z };
		vec3d_t const invTranslation = invScale * rotate(invRotation, -x.translation);

		return { invRotation, invTranslation, invScale };
	}

	using transform_t = transformf_t;

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(transformf_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.rotation) && is_finite(v.translation) && is_finite(v.scale);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		transformf_t const & a, transformf_t const & b, float const absoluteTolerance, float const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.rotation, b.rotation, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.translation, b.translation, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.scale, b.scale, absoluteTolerance, relativeTolerance);
	}

	AZO_FORCE_INLINE constexpr transformf_t & operator*=(transformf_t & a, transformf_t const & b)
	{
		a = a * b;

		return a;
	}

	[[nodiscard]] inline mat3f_t to_mat3(transformf_t const & x)
	{
		mat3f_t const rotation = to_mat3(x.rotation);

		return { rotation[0] * x.scale.x, rotation[1] * x.scale.y, rotation[2] * x.scale.z };
	}

	[[nodiscard]] inline mat3f_t normal_matrix(transformf_t const & x)
	{
		return inverse_transpose(to_mat3(x));
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool is_finite(transformd_t const & v) AZO_NOEXCEPT
	{
		return is_finite(v.rotation) && is_finite(v.translation) && is_finite(v.scale);
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool approx_equal(
		transformd_t const & a, transformd_t const & b, double const absoluteTolerance, double const relativeTolerance) AZO_NOEXCEPT
	{
		return approx_equal(a.rotation, b.rotation, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.translation, b.translation, absoluteTolerance, relativeTolerance) &&
			   approx_equal(a.scale, b.scale, absoluteTolerance, relativeTolerance);
	}

	AZO_FORCE_INLINE constexpr transformd_t & operator*=(transformd_t & a, transformd_t const & b)
	{
		a = a * b;

		return a;
	}

	[[nodiscard]] inline mat3d_t to_mat3(transformd_t const & x)
	{
		mat3d_t const rotation = to_mat3(x.rotation);

		return { rotation[0] * x.scale.x, rotation[1] * x.scale.y, rotation[2] * x.scale.z };
	}

	[[nodiscard]] inline mat3d_t normal_matrix(transformd_t const & x)
	{
		return inverse_transpose(to_mat3(x));
	}

} // namespace azo::math
