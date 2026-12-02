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

#include "azoth/core/platform/env.hpp"
#include "azoth/core/platform/user_state_dir.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace
{
	void set_state_dir_variable(const std::string & value)
	{
		ASSERT_TRUE(azo::setenv("AZOTH_STATE_DIR", value));
	}

	TEST(TestStateDir, CtestPinsEveryTestToThePerBuildFolder)
	{
		EXPECT_EQ(azo::user_state_dir(), std::filesystem::path(AZOTH_TEST_STATE_DIR))
			<< "ctest must set AZOTH_STATE_DIR for this test";
	}

	TEST(TestStateDir, CtestPinsEveryTestToThePerBuildTempFolder)
	{
		std::error_code error;
		EXPECT_TRUE(std::filesystem::equivalent(std::filesystem::temp_directory_path(), AZOTH_TEST_TEMP_DIR, error))
			<< std::filesystem::temp_directory_path() << " is not " << AZOTH_TEST_TEMP_DIR << ": ctest must set TMPDIR, TMP and TEMP for this test";
	}

	// A process running as SYSTEM reads SystemTemp. It must not share the folder other users can write.
	TEST(TestStateDir, CtestPointsSystemTempAwayFromTheUserTempFolder)
	{
		const std::string_view expected = AZOTH_TEST_SYSTEM_TEMP_DIR;
		const std::optional<std::string> systemTemp = azo::getenv("SystemTemp");
		if (expected.empty())
		{
			EXPECT_EQ(systemTemp, std::nullopt) << "only a Windows build points SystemTemp anywhere";
			return;
		}

		ASSERT_TRUE(systemTemp.has_value()) << "ctest must set SystemTemp for this test";
		EXPECT_EQ(std::string_view(*systemTemp), expected);
		for (const char * name : { "TMP", "TEMP" })
		{
			const std::optional<std::string> userTemp = azo::getenv(name);
			ASSERT_TRUE(userTemp.has_value()) << name;
			EXPECT_NE(std::filesystem::path(*userTemp).lexically_normal(), std::filesystem::path(expected).lexically_normal()) << name;
		}
	}

	TEST(TestStateDir, OnlyAnAbsoluteOverrideReplacesTheUserFolder)
	{
		const std::filesystem::path pinned = std::filesystem::temp_directory_path() / "azoth-state-dir-test";
		set_state_dir_variable(pinned.string());
		EXPECT_EQ(azo::user_state_dir(), pinned);

		set_state_dir_variable("relative/state");
		const std::filesystem::path fallback = azo::user_state_dir();
		EXPECT_NE(fallback, std::filesystem::path("relative/state"));
		EXPECT_TRUE(fallback.empty() || (fallback.is_absolute() && fallback.filename() == "azoth")) << fallback;

		set_state_dir_variable(AZOTH_TEST_STATE_DIR);
	}

	TEST(TestStateDir, EachApplicationGetsItsOwnStateFolder)
	{
		const std::filesystem::path pinned = std::filesystem::temp_directory_path() / "azoth-state-dir-test";
		set_state_dir_variable(pinned.string());
		const std::filesystem::path app = azo::application_state_dir();
		set_state_dir_variable(AZOTH_TEST_STATE_DIR);
		EXPECT_EQ(app.parent_path(), pinned);
		EXPECT_NE(app.filename(), std::filesystem::path("azoth"));
		if (std::string_view(AZOTH_TEST_PRODUCT_NAME).empty())
		{
			EXPECT_TRUE(app.filename().string().ends_with("state_dir_tests")) << app;
		}
		else
		{
			EXPECT_EQ(app.filename(), std::filesystem::path(AZOTH_TEST_PRODUCT_NAME)) << "the product name must reach the library";
		}
	}

	TEST(TestStateDir, ProductNameReplacesTheExecutableName)
	{
		const std::filesystem::path state = std::filesystem::temp_directory_path() / "azoth-state";
		const std::filesystem::path exe	  = std::filesystem::path("apps") / "bin" / "app.exe";
		EXPECT_EQ(azo::application_state_dir(state, "", exe), state / "app");
		EXPECT_EQ(azo::application_state_dir(state, "Product", exe), state / "Product");
		EXPECT_TRUE(azo::application_state_dir({}, "Product", exe).empty());
		EXPECT_TRUE(azo::application_state_dir(state, "", {}).empty());
	}

	TEST(TestStateDir, DevelopmentLayoutKeepsTheDevelopmentPath)
	{
		const std::filesystem::path state = std::filesystem::temp_directory_path() / "azoth-state";
		EXPECT_EQ(azo::writable_path(azo::build_layout::eDevelopment, state, "build/captures", "captures"), std::filesystem::path("build/captures"));
		EXPECT_EQ(azo::writable_path(azo::build_layout::eDevelopment, {}, "azoth.cfg", "azoth.cfg"), std::filesystem::path("azoth.cfg"));
	}

	TEST(TestStateDir, PackagedLayoutWritesUnderTheStateDir)
	{
		const std::filesystem::path state = std::filesystem::temp_directory_path() / "azoth-state";
		EXPECT_EQ(azo::writable_path(azo::build_layout::ePackaged, state, "build/captures", "captures"), state / "captures");
		EXPECT_EQ(azo::writable_path(azo::build_layout::ePackaged, state, "azoth.cfg", "azoth.cfg"), state / "azoth.cfg");
		EXPECT_TRUE(azo::writable_path(azo::build_layout::ePackaged, {}, "build/captures", "captures").empty());
	}

	TEST(TestStateDir, BuildLayoutFollowsTheDevBuildSwitch)
	{
#if defined(AZOTH_DEV_BUILD) && AZOTH_DEV_BUILD
		EXPECT_EQ(azo::current_build_layout(), azo::build_layout::eDevelopment);
		EXPECT_EQ(azo::writable_path("build/captures", "captures"), std::filesystem::path("build/captures"));
#else
		EXPECT_EQ(azo::current_build_layout(), azo::build_layout::ePackaged);
		EXPECT_EQ(azo::writable_path("build/captures", "captures"), azo::application_state_dir() / "captures");
#endif
	}
} // namespace
