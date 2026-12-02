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

#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/core/diagnostics/__print/print_format.hpp"
#include "azoth/core/diagnostics/__print/print_output.hpp"
#include "azoth/core/diagnostics/__print/print_value.hpp"
#include "azoth/core/export/api.hpp"

#include <array>
#include <cerrno>
#include <climits>
#include <cstddef>
#include <cstdio>
#include <string_view>
#include <tuple>
#include <utility>

namespace azo
{
	namespace detail_print
	{
		template <typename... Args, typename Visitor>
		void visit_print_arg(std::size_t index, const std::tuple<Args &...> & args, Visitor && visit)
		{
			[&]<std::size_t... I>(std::index_sequence<I...>)
			{
				AZO_DISCARD(((I == index && (visit(std::get<I>(args)), true)) || ...));
			}(std::index_sequence_for<Args...>{});
		}

		template <typename Output, typename... Args>
		void write_print(Output & output, std::string_view format, Args &... args)
		{
			constexpr std::array<print_kind, sizeof...(Args)> kinds{ print_kind_of<Args &>()... }; // NOLINT(*-prefer-azo-array)
			const auto values	 = std::tie(args...);
			const auto dimension = [&](int index, int & size)
			{
				if (index < 0)
				{
					return true;
				}

				bool valid = false;
				visit_print_arg(static_cast<std::size_t>(index),
					values,
					[&]<typename T0>(T0 & value)
					{
						constexpr print_kind kind = print_kind_of<T0>();
						if constexpr (kind == print_kind::eSigned || kind == print_kind::eUnsigned)
						{
							if (std::cmp_less(value, 0))
							{
								output.fail(EINVAL);
							}
							else if (std::cmp_greater(value, INT_MAX))
							{
								output.fail(EOVERFLOW);
							}
							else
							{
								size  = static_cast<int>(value);
								valid = true;
							}
						}
					});

				return valid;
			};

			if (!walk_print_format(format,
					kinds,
					[&](std::string_view text)
					{
						output.bytes(text);
					},
					[&](std::size_t index, print_spec spec)
					{
						if (!output.failed() && dimension(spec.width_arg, spec.width) && dimension(spec.precision_arg, spec.precision))
						{
							visit_print_arg(index,
								values,
								[&](auto & value)
								{
									write_print_value(output, spec, value);
								});
						}
					}))
			{
				output.fail(EINVAL);
			}
		}
	} // namespace detail

	template <typename... Args>
	void print(std::FILE * stream, print_format_string<Args...> format, Args &&... args)
	{
		detail_print::print_stream output(stream);
		detail_print::write_print(output, format.get(), args...);
	}

	template <typename... Args>
	void print(print_format_string<Args...> format, Args &&... args)
	{
		azo::print(stdout, format, AZO_FWD(args)...);
	}

	template <typename... Args>
	void println(std::FILE * stream, print_format_string<Args...> format, Args &&... args)
	{
		detail_print::print_stream output(stream);
		detail_print::write_print(output, format.get(), args...);
		output.newline();
	}

	template <typename... Args>
	void println(print_format_string<Args...> format, Args &&... args)
	{
		azo::println(stdout, format, AZO_FWD(args)...);
	}

	template <typename... Args>
	int snprintf(char * buffer, std::size_t capacity, print_format_string<Args...> format, Args &&... args)
	{
		detail_print::print_buffer output(buffer, capacity);
		detail_print::write_print(output, format.get(), args...);

		return output.finish();
	}

	AZO_CORE_API void println(std::FILE * stream);

	AZO_CORE_API void println();
} // namespace azo
