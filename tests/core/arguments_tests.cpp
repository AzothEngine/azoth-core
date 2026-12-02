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

// Synthetic argv applies on POSIX. Windows reads GetCommandLineW.

#include "azoth/base/config/platform.hpp"
#include "azoth/core/platform/arguments.hpp"
#include "azoth/core/stl/array.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <format>
#include <string>

using namespace azo;

namespace
{

#if !AZOTH_OS_WINDOWS

	azo::array<char *, 7> & synthetic_argv()
	{
		static azo::array s_Storage
		{
			std::string("azoth_test"),
			std::string("--help"),
			std::string("café"),
			std::string("x\U0001F600"),
			std::string("some/path.txt"),
			std::string("a\xED\xA0z"),
			std::string("\xF0\x9F\x99"),
		};
		static azo::array s_Argv
		{
			s_Storage.at(0).data(),
			s_Storage.at(1).data(),
			s_Storage.at(2).data(),
			s_Storage.at(3).data(),
			s_Storage.at(4).data(),
			s_Storage.at(5).data(),
			s_Storage.at(6).data(),
		};

		return s_Argv;
	}

	TEST(Arguments, CountIncludesProgramName)
	{
		EXPECT_EQ(arguments().size(), 7u);
	}

	// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): Indices fit the fixed seven-entry argv.
	TEST(Arguments, NativeObservers)
	{
		const auto args = arguments();
		EXPECT_EQ(args[0].native(), "azoth_test");
		EXPECT_STREQ(args[1].c_str(), "--help");
		EXPECT_EQ(args[1].native_string(), std::string("--help"));
	}

	TEST(Arguments, Utf8IsUnchangedOnPosix)
	{
		EXPECT_EQ(arguments()[2].string(), "café");
		EXPECT_EQ(arguments()[2].u8string(), u8"café");
	}

	TEST(Arguments, TranscodesToUtf16AndUtf32)
	{
		EXPECT_EQ(arguments()[2].u16string(), u"café");
		EXPECT_EQ(arguments()[2].u32string(), U"café");
	}

	TEST(Arguments, HandlesAstralCodePoints)
	{
		EXPECT_EQ(arguments()[3].u16string(), u"x\U0001F600"); // surrogate pair
		EXPECT_EQ(arguments()[3].u32string(), U"x\U0001F600");
	}

	TEST(Arguments, ReplacesIllFormedUtf8ByMaximalSubpart)
	{
		// ED A0 has two maximal subparts. The truncated prefix F0 9F 99 has one.
		// https://www.unicode.org/versions/Unicode17.0.0/core-spec/chapter-3/#G66453
		EXPECT_EQ(arguments()[5].u32string(), U"a��z");
		EXPECT_EQ(arguments()[5].u16string(), u"a��z");
		EXPECT_EQ(arguments()[6].u32string(), U"�");
	}

	TEST(Arguments, PathAccessor)
	{
		EXPECT_EQ(arguments()[4].path(), std::filesystem::path("some/path.txt"));
	}

	TEST(Arguments, ComparisonAndOrdering)
	{
		const auto args = arguments();
		EXPECT_EQ(args[1], args[1]);
		EXPECT_NE(args[1], args[2]);
		EXPECT_TRUE(args[1] < args[2]); // "--help" sorts before "café"
	}

	TEST(Arguments, Formatter)
	{
		EXPECT_EQ(std::format("{}", arguments()[1]), "--help");
	}

	// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

#else

	TEST(Arguments, NonEmptyOnWindows)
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
