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

// Decoder cases use a synthetic POSIX argv. Windows reads the process command line.

#include "azoth/base/config/platform.hpp"
#include "azoth/core/platform/arguments.hpp"
#include "azoth/core/stl/array.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

using namespace azo;

namespace
{

#if !AZOTH_OS_WINDOWS

	// Keep each index beside its byte sequence in storage().
	constexpr std::size_t Overlong2		= 1;  // C0 80        overlong two-byte form of U+0000
	constexpr std::size_t Overlong3		= 2;  // E0 80 80     overlong three-byte form
	constexpr std::size_t Overlong4		= 3;  // F0 80 80 80  overlong four-byte form
	constexpr std::size_t AboveMax		= 4;  // F4 90 80 80  first code point past U+10FFFF
	constexpr std::size_t BadLeadF5		= 5;  // F5 80 80 80  F5..FF can never lead
	constexpr std::size_t StrayCont		= 6;  // 80           a continuation byte with no lead
	constexpr std::size_t MinTwoByte	= 7;  // C2 80        U+0080, smallest two-byte
	constexpr std::size_t MaxTwoByte	= 8;  // DF BF        U+07FF, largest two-byte
	constexpr std::size_t MinThreeByte	= 9;  // E0 A0 80     U+0800, smallest three-byte
	constexpr std::size_t MaxThreeByte	= 10; // EF BF BF     U+FFFF, largest three-byte (BMP)
	constexpr std::size_t MinFourByte	= 11; // F0 90 80 80  U+10000, smallest astral
	constexpr std::size_t MaxFourByte	= 12; // F4 8F BF BF  U+10FFFF, largest valid code point
	constexpr std::size_t SubpartAscii	= 13; // E0 A0 'A'    valid subpart then an ASCII byte
	constexpr std::size_t LeadAfterLead = 14; // C2 C2 80     a lead interrupted by the start of a valid sequence
	constexpr std::size_t SurrogateRun	= 15; // 'a' ED A0 'z' surrogate lead plus stray, used for the pass-through check
	constexpr std::size_t Count			= 16;

	azo::array<std::string, Count> & storage()
	{
		static azo::array<std::string, Count> s_Storage
		{
			std::string("arguments_unicode"),
			std::string("\xC0\x80"),
			std::string("\xE0\x80\x80"),
			std::string("\xF0\x80\x80\x80"),
			std::string("\xF4\x90\x80\x80"),
			std::string("\xF5\x80\x80\x80"),
			std::string("\x80"),
			std::string("\xC2\x80"),
			std::string("\xDF\xBF"),
			std::string("\xE0\xA0\x80"),
			std::string("\xEF\xBF\xBF"),
			std::string("\xF0\x90\x80\x80"),
			std::string("\xF4\x8F\xBF\xBF"),
			std::string("\xE0\xA0"
						"A"),
			std::string("\xC2\xC2\x80"),
			std::string("a\xED\xA0z"),
		};

		return s_Storage;
	}

	azo::array<char *, Count> & synthetic_argv()
	{
		static azo::array<char *, Count> s_Argv = []
		{
			azo::array<char *, Count> a{};
			for (std::size_t i = 0; i < Count; ++i)
			{
				a.at(i) = storage().at(i).data();
			}

			return a;
		}();

		return s_Argv;
	}

	// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): Indices fit the fixed synthetic argv.

	TEST(ArgumentsUnicode, ArgvHasEveryCase)
	{
		EXPECT_EQ(arguments().size(), Count);
	}

	// Each rejected lead or stray continuation adds one U+FFFD.
	TEST(ArgumentsUnicode, OverlongFormsBecomeReplacementPerByte)
	{
		EXPECT_EQ(arguments()[Overlong2].u32string(), U"��");
		EXPECT_EQ(arguments()[Overlong3].u32string(), U"���");
		EXPECT_EQ(arguments()[Overlong4].u32string(), U"����");
	}

	TEST(ArgumentsUnicode, OutOfRangeAndBadLeadsBecomeReplacement)
	{
		// F4 caps the first continuation at 8F. All four bytes are junk.
		EXPECT_EQ(arguments()[AboveMax].u32string(), U"����");
		// F5..FF never classify as a lead.
		EXPECT_EQ(arguments()[BadLeadF5].u32string(), U"����");
		// A lone continuation byte is a single ill-formed subpart.
		EXPECT_EQ(arguments()[StrayCont].u32string(), U"�");
	}

	// Boundary code points check the continuation ranges in classify_utf8_lead.
	TEST(ArgumentsUnicode, LengthBoundariesDecodeExactly)
	{
		EXPECT_EQ(arguments()[MinTwoByte].u32string(), U"");
		EXPECT_EQ(arguments()[MaxTwoByte].u32string(), U"߿");
		EXPECT_EQ(arguments()[MinThreeByte].u32string(), U"ࠀ");
		EXPECT_EQ(arguments()[MaxThreeByte].u32string(), U"￿");
		EXPECT_EQ(arguments()[MinFourByte].u32string(), U"\U00010000");
		EXPECT_EQ(arguments()[MaxFourByte].u32string(), U"\U0010FFFF");
	}

	// U+10FFFF needs the surrogate pair DBFF DFFF.
	TEST(ArgumentsUnicode, MaxCodePointSynthesizesHighSurrogatePair)
	{
		const std::u16string u16 = arguments()[MaxFourByte].u16string();
		ASSERT_EQ(u16.size(), 2u);
		EXPECT_EQ(u16[0], static_cast<char16_t>(0xDBFF));
		EXPECT_EQ(u16[1], static_cast<char16_t>(0xDFFF));
		EXPECT_EQ(u16, u"\U0010FFFF");
	}

	// Re-examine the byte that breaks a sequence so the next character survives.
	TEST(ArgumentsUnicode, ReExaminesTheOffendingByte)
	{
		EXPECT_EQ(arguments()[SubpartAscii].u32string(),
			U"�"
			"A");
		EXPECT_EQ(arguments()[LeadAfterLead].u32string(), U"�");
	}

	// POSIX string() and u8string() keep malformed bytes. Wider forms replace them with U+FFFD.
	TEST(ArgumentsUnicode, U8AndNarrowStringPassIllFormedBytesThrough)
	{
		const argument & a = arguments()[SurrogateRun];

		const std::u8string u8 = a.u8string();
		ASSERT_EQ(u8.size(), 4u);
		EXPECT_EQ(u8[1], static_cast<char8_t>(0xED));
		EXPECT_EQ(u8[2], static_cast<char8_t>(0xA0));

		EXPECT_EQ(a.string(), std::string("a\xED\xA0z"));

		// A sanitizing form of the same argument is well-formed.
		EXPECT_EQ(a.u32string(), U"a��z");
	}

	// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

#else

	TEST(ArgumentsUnicode, NonEmptyOnWindows)
	{
		EXPECT_FALSE(arguments().empty());
	}

#endif

} // namespace

int main(int argc, char ** argv)
{
#if !AZOTH_OS_WINDOWS
	auto & synthetic = synthetic_argv();
	detail_platform::store_arguments(static_cast<int>(synthetic.size()), synthetic.data());
#endif
	testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
