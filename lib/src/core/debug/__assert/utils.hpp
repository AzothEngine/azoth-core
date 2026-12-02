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

#ifndef UTILS_HPP
#define UTILS_HPP

#include "azoth/core/debug/__assert/platform.hpp"
#include "azoth/core/debug/__assert/utilities.hpp"

#include "common.hpp"

#include <azoth/core/debug/assert.hpp>

#include <cstddef>
#include <ranges>
#include <regex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace azo::debug
{

	namespace detail_assert
	{
// Present in release builds. Aborts on failure.
#define AZO_ASSERT_PRIMITIVE_ASSERT(c, ...)                                                                                                                    \
	::azo::debug::detail_assert::primitive_assert_impl(                                                                                                        \
		c, true, #c, std::span{ AZO_ASSERT_PFUNC }.data(), std::source_location::current() AZO_ASSERT_VA_ARGS(__VA_ARGS__))

		AZO_ASSERT_EXPORT_TESTING
		std::vector<std::string_view> split(std::string_view s, std::string_view delims);

		template <typename C>
		std::string join(const C & container, const std::string_view delim)
		{
			auto iter = std::ranges::begin(container);
			auto end  = std::ranges::end(container);
			std::string str;
			if (iter != end)
			{
				str += *iter;
				while (++iter != end)
				{
					str += delim;
					str += *iter;
				}
			}

			return str;
		}

		template <typename T>
		std::vector<T> concat(std::vector<T> a, std::vector<T> b)
		{
			a.append_range(std::views::as_rvalue(b));

			return a;
		}

		constexpr const char * const WhitespaceChars = " \t\n\r\f\v";

		std::string_view trim(std::string_view s);

		void replace_all_dynamic(std::string & str, std::string_view text, std::string_view replacement);

		AZO_ASSERT_EXPORT_TESTING
		void replace_all(std::string & str, const std::regex & re, std::string_view replacement);

		AZO_ASSERT_EXPORT_TESTING
		void replace_all(std::string & str, std::string_view substr, std::string_view replacement);

		void replace_all_template(std::string & str, const std::pair<std::regex, std::string_view> & rule);

		std::string indent(std::string_view str, std::size_t depth, char c = ' ', bool ignoreFirst = false);

		template <typename N>
		class needle
		{
			N m_needleValue;

		public:
			explicit constexpr needle(N n) : m_needleValue(std::move(n)) {}

			template <typename K, typename V, typename... Rest>
			[[nodiscard]] constexpr V lookup(const K & option, const V & result, const Rest &... rest) const
			{
				if (m_needleValue == option)
				{
					return result;
				}

				if constexpr (sizeof...(Rest) > 0)
				{
					return lookup(rest...);
				}
				else
				{
					AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(false);
					std::unreachable();
				}
			}

			template <typename... Args>
			[[nodiscard]] constexpr bool is_in(const Args &... option) const
			{
				return ((m_needleValue == option) || ... || false);
			}
		};

		template <typename T>
		static constexpr T n_digits(T value)
		{
			T digits = 1;
			while (value >= 10)
			{
				value /= 10;
				++digits;
			}

			return digits;
		}

		static_assert(n_digits(0) == 1);
		static_assert(n_digits(1) == 1);
		static_assert(n_digits(9) == 1);
		static_assert(n_digits(10) == 2);
		static_assert(n_digits(11) == 2);
		static_assert(n_digits(1024) == 4);

	} // namespace detail_assert

} // namespace azo::debug

#endif
