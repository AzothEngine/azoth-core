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

// Separate process because only the first store_arguments call builds the view.

#include "azoth/base/config/platform.hpp"
#include "azoth/core/platform/arguments.hpp"
#include "azoth/core/stl/array.hpp"

#include <gtest/gtest.h>

#include <string>

using namespace azo;

namespace
{

#if !AZOTH_OS_WINDOWS

	TEST(ArgumentsGuard, StopsAtNullEntry)
	{
		// argc claims three entries but the second is null. The view stops there.
		ASSERT_EQ(arguments().size(), 1u);
		// NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): the line above asserts the size.
		EXPECT_EQ(arguments()[0].string(), "prog");
	}

#else

	TEST(ArgumentsGuard, NonEmptyOnWindows)
	{
		EXPECT_FALSE(arguments().empty());
	}

#endif

} // namespace

int main(int argc, char ** argv)
{
#if !AZOTH_OS_WINDOWS
	static std::string s_Prog("prog");
	static std::string s_Tail("x");
	azo::array<char *, 3> malformed{ s_Prog.data(), nullptr, s_Tail.data() };
	detail_platform::store_arguments(3, malformed.data());
#endif
	testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
