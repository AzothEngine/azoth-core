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

#include "azoth/core/stl/array.hpp"
#include "azoth/core/ascii.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>
#include <span>
#include <string>
#include <string_view>

namespace
{
	using namespace std::string_view_literals;

	static_assert(azo::ascii::to_lower('A') == 'a');
	static_assert(azo::ascii::to_lower('Z') == 'z');
	static_assert(azo::ascii::to_lower('a') == 'a');
	static_assert(azo::ascii::to_lower('@') == '@');
	static_assert(azo::ascii::to_lower('[') == '[');

	static_assert(azo::ascii::equals_ignore_case("Content-Type", "content-type"));
	static_assert(!azo::ascii::equals_ignore_case("abc", "abcd"));
	static_assert(azo::ascii::equals_ignore_case("", ""));

	static_assert(azo::ascii::contains_ignore_case("render.Shadows", "SHADOW"));
	static_assert(azo::ascii::contains_ignore_case("abc", ""));
	static_assert(!azo::ascii::contains_ignore_case("ab", "abc"));
	static_assert(!azo::ascii::contains_ignore_case("render", "rendex"));

	static_assert(azo::ascii::trim_trailing_space("value \t\r\n"sv) == "value"sv);
	static_assert(azo::ascii::trim_trailing_space(" \t lead"sv) == " \t lead"sv);
	static_assert(azo::ascii::trim_trailing_space("\v\f"sv) == "\v\f"sv);
	static_assert(azo::ascii::trim_trailing_space(" \n"sv).empty());

	static_assert(azo::ascii::trim(" \r\tvalue\n "sv) == "value"sv);
	static_assert(azo::ascii::trim(" \n"sv).empty());
	static_assert(azo::ascii::trim("\t\vvalue\f "sv) == "\vvalue\f"sv);
	static_assert(azo::ascii::trim(" \t\rvalue\n\t "sv, " \t") == "\rvalue\n"sv);

	TEST(Ascii, ClassifiesEveryByte)
	{
		constexpr auto Lower = "abcdefghijklmnopqrstuvwxyz"sv;
		constexpr auto Upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"sv;
		constexpr auto LowerHex = "0123456789abcdef"sv;
		constexpr auto UpperHex = "0123456789ABCDEF"sv;
		for (int i = 0; i < 256; ++i)
		{
			const auto c = static_cast<char>(i);
			const bool digit = "0123456789"sv.contains(c);
			const bool alpha = Lower.contains(c) || Upper.contains(c);
			const auto hex = LowerHex.contains(c) ? LowerHex.find(c) : UpperHex.find(c);
			EXPECT_EQ(azo::ascii::is_digit(c), digit) << i;
			EXPECT_EQ(azo::ascii::is_lower(c), Lower.contains(c)) << i;
			EXPECT_EQ(azo::ascii::is_upper(c), Upper.contains(c)) << i;
			EXPECT_EQ(azo::ascii::is_alpha(c), alpha) << i;
			EXPECT_EQ(azo::ascii::is_alnum(c), alpha || digit) << i;
			EXPECT_EQ(azo::ascii::is_hex_digit(c), hex != std::string_view::npos) << i;
			EXPECT_EQ(azo::ascii::hex_value(c), hex == std::string_view::npos ? -1 : static_cast<int>(hex)) << i;
		}
	}

	TEST(Ascii, WritesFixedWidthHexAndAppendsBytes)
	{
		std::string digits(16, '?');
		azo::ascii::write_hex(std::span(digits), 0xfedcba9876543210ULL);
		EXPECT_EQ(digits, "fedcba9876543210");
		azo::ascii::write_hex(std::span(digits), 0x0a);
		EXPECT_EQ(digits, "000000000000000a");
		azo::ascii::write_hex(std::span(digits).first<2>(), 0x1ef);
		EXPECT_EQ(digits, "ef0000000000000a");

		const azo::array bytes{ std::byte{0}, std::byte{0x0f}, std::byte{0x80}, std::byte{0xff} };
		std::string text = "0x";
		azo::ascii::write_hex(bytes, std::back_inserter(text));
		EXPECT_EQ(text, "0x000f80ff");
		EXPECT_EQ(azo::ascii::to_hex(bytes), "000f80ff");
	}

	TEST(Ascii, ToLowerLeavesEveryNonUpperByteAlone)
	{
		for (int i = 0; i < 256; ++i)
		{
			const auto c		= static_cast<char>(static_cast<unsigned char>(i));
			const bool upper	= i >= 'A' && i <= 'Z';
			const char expected = upper ? static_cast<char>(i - 'A' + 'a') : c;
			EXPECT_EQ(azo::ascii::to_lower(c), expected) << i;
		}
	}

	TEST(Ascii, EqualsIgnoreCaseDoesNotFoldNonAsciiBytes)
	{
		EXPECT_FALSE(azo::ascii::equals_ignore_case("\xC0", "\xE0"));
		EXPECT_TRUE(azo::ascii::equals_ignore_case("\xC0", "\xC0"));
	}
} // namespace
