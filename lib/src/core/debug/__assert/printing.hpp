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

// Copyright (c) 2021-2025 Jeremy Rifkin under the MIT license
// https://github.com/jeremy-rifkin/libassert

#ifndef PRINTING_HPP
#define PRINTING_HPP

#include "analysis.hpp"

#include <azoth/core/debug/assert.hpp>
#include <azoth/core/debug/__assert/platform.hpp>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace azo::debug
{

	namespace detail_assert
	{
		struct column_t
		{
			std::size_t width;
			std::vector<highlight_block> blocks;
			bool right_align = false;

			column_t(std::size_t width, std::vector<highlight_block> blocks, bool rightAlign = false)
				: width(width),
				  blocks(std::move(blocks)),
				  right_align(rightAlign)
			{
			}
		};

		std::string wrapped_print(const std::vector<column_t> & columns, const color_scheme & scheme);
	} // namespace detail_assert

} // namespace azo::debug

#endif
