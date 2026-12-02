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

#include "printing.hpp"

#include "analysis.hpp"
#include "utils.hpp"

#include <azoth/core/debug/assert.hpp>
#include <azoth/core/debug/__assert/platform.hpp>

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace azo::debug::detail_assert
{
	namespace
	{
		struct line_content
		{
			std::size_t length{};
			std::string content;
		};

		using wrapped_column = std::vector<line_content>;

		void append_fragment(line_content & line, const highlight_block & block, std::string_view fragment, const color_scheme & scheme)
		{
			if (fragment.empty())
			{
				return;
			}

			line.content += block.highlight;
			line.content += block.color;
			line.content += fragment;
			if (!block.color.empty() || !block.highlight.empty())
			{
				line.content += scheme.reset;
			}

			line.length += fragment.size();
		}

		wrapped_column wrap_column(const column_t & column, const color_scheme & scheme)
		{
			if (column.width == 0)
			{
				AZO_ASSERT_PRIMITIVE_ASSERT(std::ranges::all_of(column.blocks,
												[](const highlight_block & block)
												{
													return block.content.empty();
												}),
					"Cannot wrap a nonempty column with zero width");
				return {};
			}

			wrapped_column lines;
			std::size_t currentLine = 0;
			bool softWrap			= false;
			for (const auto & block : column.blocks)
			{
				std::string_view remaining{ block.content };
				while (!remaining.empty())
				{
					if (softWrap && remaining.starts_with('\n'))
					{
						remaining.remove_prefix(1);
						softWrap = false;
						continue;
					}

					if (lines.size() == currentLine)
					{
						lines.emplace_back();
					}

					auto & line		   = lines.at(currentLine);
					auto fragment	   = remaining.substr(0, std::ranges::min(column.width - line.length, remaining.size()));
					const auto newline = fragment.find('\n');
					if (newline != std::string_view::npos)
					{
						fragment = fragment.substr(0, newline);
					}

					append_fragment(line, block, fragment, scheme);
					const bool explicitNewline = newline != std::string_view::npos;
					remaining.remove_prefix(fragment.size() + (explicitNewline ? 1 : 0));
					if (explicitNewline || line.length == column.width)
					{
						++currentLine;
						softWrap = !explicitNewline;
					}
				}
			}

			return lines;
		}

		void append_row(std::string & output, const std::vector<column_t> & columns, const std::vector<wrapped_column> & wrapped, std::size_t row)
		{
			std::size_t visibleColumns = 0;
			for (std::size_t index = 0; index < wrapped.size(); ++index)
			{
				const auto & lines = wrapped.at(index);
				if (row < lines.size() && !lines.at(row).content.empty())
				{
					visibleColumns = index + 1;
				}
			}

			const line_content emptyCell;
			for (std::size_t index = 0; index < visibleColumns; ++index)
			{
				const auto & lines	= wrapped.at(index);
				const auto & cell	= row < lines.size() ? lines.at(row) : emptyCell;
				const auto & column = columns.at(index);
				const auto padding	= column.width - cell.length;
				if (column.right_align)
				{
					output.append(padding, ' ');
				}

				output += cell.content;
				if (index + 1 != visibleColumns)
				{
					if (!column.right_align)
					{
						output.append(padding, ' ');
					}

					output += ' ';
				}
			}

			output += '\n';
		}
	} // namespace

	std::string wrapped_print(const std::vector<column_t> & columns, const color_scheme & scheme)
	{
		std::vector<wrapped_column> wrapped;
		wrapped.reserve(columns.size());
		std::size_t rows = 0;
		for (const auto & column : columns)
		{
			wrapped.push_back(wrap_column(column, scheme));
			rows = std::ranges::max(rows, wrapped.back().size());
		}

		std::string output;
		for (std::size_t row = 0; row < rows; ++row)
		{
			append_row(output, columns, wrapped, row);
		}

		return output;
	}
} // namespace azo::debug::detail_assert
