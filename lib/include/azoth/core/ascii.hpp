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

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <span>
#include <string>
#include <string_view>

namespace azo::ascii
{
	[[nodiscard]] constexpr bool is_digit(char c) AZO_NOEXCEPT
	{
		return c >= '0' && c <= '9';
	}

	[[nodiscard]] constexpr bool is_lower(char c) AZO_NOEXCEPT
	{
		return c >= 'a' && c <= 'z';
	}

	[[nodiscard]] constexpr bool is_upper(char c) AZO_NOEXCEPT
	{
		return c >= 'A' && c <= 'Z';
	}

	[[nodiscard]] constexpr bool is_alpha(char c) AZO_NOEXCEPT
	{
		return is_lower(c) || is_upper(c);
	}

	[[nodiscard]] constexpr bool is_alnum(char c) AZO_NOEXCEPT
	{
		return is_alpha(c) || is_digit(c);
	}

	/**
	 * \brief Lowercases A to Z only. std::tolower reads the C locale and is undefined for negative char.
	 */
	[[nodiscard]] constexpr char to_lower(char c) AZO_NOEXCEPT
	{
		return is_upper(c) ? static_cast<char>(c - 'A' + 'a') : c;
	}

	[[nodiscard]] constexpr int hex_value(char c) AZO_NOEXCEPT
	{
		if (is_digit(c))
		{
			return c - '0';
		}

		const char lower = to_lower(c);

		return lower >= 'a' && lower <= 'f' ? lower - 'a' + 10 : -1;
	}

	[[nodiscard]] constexpr bool is_hex_digit(char c) AZO_NOEXCEPT
	{
		return hex_value(c) >= 0;
	}

	[[nodiscard]] constexpr char low_hex_digit(std::uint64_t value) AZO_NOEXCEPT
	{
		const auto digit = static_cast<int>(value & 0xfU);

		return static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10);
	}

	[[nodiscard]] constexpr bool equals_ignore_case(std::string_view a, std::string_view b) AZO_NOEXCEPT
	{
		return std::ranges::equal(a, b, {}, to_lower, to_lower);
	}

	[[nodiscard]] constexpr bool contains_ignore_case(std::string_view text, std::string_view part) AZO_NOEXCEPT
	{
		return std::ranges::contains_subrange(text, part, {}, to_lower, to_lower);
	}

	inline constexpr std::string_view TrimWhitespace = " \t\r\n";

	[[nodiscard]] constexpr std::string_view trim(std::string_view text, std::string_view chars = TrimWhitespace) AZO_NOEXCEPT
	{
		const auto first = text.find_first_not_of(chars);
		if (first == std::string_view::npos)
		{
			return text.substr(text.size());
		}

		return text.substr(first, text.find_last_not_of(chars) - first + 1);
	}

	/**
	 * \brief Strips trailing characters from the set (space tab CR LF).
	 */
	[[nodiscard]] constexpr std::string_view trim_trailing_space(std::string_view text) AZO_NOEXCEPT
	{
		const auto last = text.find_last_not_of(TrimWhitespace);

		return text.substr(0, last == std::string_view::npos ? 0 : last + 1);
	}

	constexpr void write_hex(std::span<char> digits, std::uint64_t value) AZO_NOEXCEPT
	{
		for (auto it = digits.rbegin(); it != digits.rend(); ++it)
		{
			*it = low_hex_digit(value);
			value >>= 4;
		}
	}

	template <std::output_iterator<char> Output>
	constexpr void write_hex(std::span<const std::byte> bytes, Output out)
	{
		for (const std::byte byte : bytes)
		{
			const auto value = std::to_integer<unsigned>(byte);
			*out++ = low_hex_digit(value >> 4);
			*out++ = low_hex_digit(value);
		}
	}

	[[nodiscard]] AZO_CORE_API std::string to_hex(std::span<const std::byte> bytes);
} // namespace azo::ascii
