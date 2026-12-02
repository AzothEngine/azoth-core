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

#ifndef ANALYSIS_HPP
#define ANALYSIS_HPP

#include "azoth/core/debug/__assert/platform.hpp"

#include <azoth/core/debug/assert.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>



	namespace azo::debug::detail_assert
	{
		struct highlight_block
		{
			std::string_view color;
			std::string_view highlight; // used for the diff highlight
			std::string content;

			highlight_block(std::string_view color, std::string_view content) : color(color), content(content) {}

			highlight_block(std::string_view color, std::string_view highlight, std::string_view content) : color(color), highlight(highlight), content(content)
			{
			}
		};

		AZO_CORE_API
			std::string
			highlight(std::string_view expression, const color_scheme & scheme);

		std::vector<highlight_block> highlight_blocks(std::string_view expression, const color_scheme & scheme);

		std::string combine_blocks(const std::vector<highlight_block> & blocks, const color_scheme & scheme);

		std::size_t length(const std::vector<highlight_block> & blocks);

		std::optional<std::vector<highlight_block>> diff(
			const std::vector<highlight_block> & a, const std::vector<highlight_block> & b, const color_scheme & scheme);

		literal_format get_literal_format(std::string_view expression);

		std::string_view trim_suffix(std::string_view expression);

		bool is_bitwise(std::string_view op);
	} // namespace azo::debug::detail_assert



#endif
