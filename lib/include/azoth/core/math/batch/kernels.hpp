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

#include "azoth/core/export/api.hpp"
#include "azoth/core/math/batch/soa.hpp"
#include "azoth/core/math/frustum.hpp"
#include "azoth/core/math/__internal/types/mat4.hpp"

#include <cstddef>
#include <cstdint>

namespace azo::math::batch
{
	/**
	 * \brief Transforms points with w = 1. Each output array may alias its own input array.
	 */
	AZO_CORE_API void transform_points(soa_vec3_t out, soa_vec3_const_t in, mat4f_t const & m, std::size_t count);

	AZO_CORE_API void normalize_points(soa_vec3_t points, std::size_t count);

	/**
	 * \brief visible[i] is 1 if kept and 0 if fully culled.
	 */
	AZO_CORE_API void frustum_cull_spheres(std::uint8_t * visible, soa_vec3_const_t centers, float const * radii, frustumf_t const & f, std::size_t count);
} // namespace azo::math::batch
