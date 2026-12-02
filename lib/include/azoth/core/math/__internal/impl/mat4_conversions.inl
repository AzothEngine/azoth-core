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

#include "azoth/core/math/__internal/types/mat3.hpp"
#include "azoth/core/math/__internal/types/mat4.hpp"
#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	constexpr mat4f_t::mat4f_t(mat4d_t const & v) AZO_NOEXCEPT
		: col{ static_cast<vec4f_t>(v[0]), static_cast<vec4f_t>(v[1]), static_cast<vec4f_t>(v[2]), static_cast<vec4f_t>(v[3]) }
	{
	}

	constexpr mat4d_t::mat4d_t(mat4f_t const & v) AZO_NOEXCEPT
		: col{ static_cast<vec4d_t>(v[0]), static_cast<vec4d_t>(v[1]), static_cast<vec4d_t>(v[2]), static_cast<vec4d_t>(v[3]) }
	{
	}

	inline mat4f_t::mat4f_t(mat3f_t const & m) AZO_NOEXCEPT : col{ vec4f_t{ m[0], 0 }, vec4f_t{ m[1], 0 }, vec4f_t{ m[2], 0 }, vec4f_t{ 0, 0, 0, 1 } } {}

	inline mat4d_t::mat4d_t(mat3d_t const & m) AZO_NOEXCEPT : col{ vec4d_t{ m[0], 0 }, vec4d_t{ m[1], 0 }, vec4d_t{ m[2], 0 }, vec4d_t{ 0, 0, 0, 1 } } {}

} // namespace azo::math
