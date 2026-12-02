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

// IWYU pragma: always_keep


#include "azoth/core/math/half.hpp"
#include "azoth/core/math/mat3.hpp"
#include "azoth/core/math/mat4.hpp"
#include "azoth/core/math/quat.hpp"
#include "azoth/core/math/vec2.hpp"
#include "azoth/core/math/vec3.hpp"
#include "azoth/core/math/vec4.hpp"
#include "azoth/core/math/vec4i.hpp"

namespace azo::math
{
	static_assert(sizeof(vec2f_t) == 8 && alignof(vec2f_t) == 4);
	static_assert(sizeof(vec3f_t) == 12 && alignof(vec3f_t) == 4);
	static_assert(sizeof(vec4f_t) == 16 && alignof(vec4f_t) == 16);
	static_assert(sizeof(quatf_t) == 16 && alignof(quatf_t) == 16);
	static_assert(sizeof(mat3f_t) == 36);
	static_assert(sizeof(mat4f_t) == 64 && alignof(mat4f_t) == 16);
	static_assert(sizeof(vec4i_t) == 16 && alignof(vec4i_t) == 16);
	static_assert(sizeof(vec4u_t) == 16 && alignof(vec4u_t) == 16);
	static_assert(sizeof(half_t) == 2 && alignof(half_t) == 2);
	static_assert(sizeof(vec2h_t) == 4 && alignof(vec2h_t) == 4);
	static_assert(sizeof(vec4h_t) == 8 && alignof(vec4h_t) == 8);
} // namespace azo::math
