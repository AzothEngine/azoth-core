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
#include "azoth/core/platform/env_entries.hpp"
#include "azoth/core/platform/user_state_dir.hpp"
#include "azoth/core/stl/vector.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

namespace
{
	using namespace std::string_view_literals;

	TEST(Env, UnsetEmptyAndSetAreDistinct)
	{
		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_STATES"));
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_STATES"), std::nullopt);

		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_STATES", ""));
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_STATES"), std::optional<std::string>(""));

		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_STATES", "value"));
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_STATES"), std::optional<std::string>("value"));

		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_STATES"));
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_STATES"), std::nullopt);
	}

	TEST(Env, SetOverwritesAndUnsetOfAnUnsetVariableSucceeds)
	{
		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_OVERWRITE", "first"));
		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_OVERWRITE", "second"));
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_OVERWRITE"), std::optional<std::string>("second"));

		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_OVERWRITE"));
		EXPECT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_OVERWRITE"));
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_OVERWRITE"), std::nullopt);
	}

	TEST(Env, NameViewNeedsNoTerminator)
	{
		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_VIEW", "short"));
		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_VIEWTAIL"));

		constexpr std::string_view longer = "AZOTH_ENV_TEST_VIEWTAIL";
		const std::string_view prefix	  = longer.substr(0, longer.size() - 4);
		EXPECT_EQ(azo::getenv(prefix), std::optional<std::string>("short"));

		const std::string_view value = "valueTAIL"sv.substr(0, 5);
		ASSERT_TRUE(azo::setenv(prefix, value));
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_VIEW"), std::optional<std::string>("value"));
		EXPECT_EQ(azo::getenv(longer), std::nullopt);

		ASSERT_TRUE(azo::unsetenv(prefix));
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_VIEW"), std::nullopt);
	}

	TEST(Env, LongNamesAndValuesRoundTrip)
	{
		const std::string name	= "AZOTH_ENV_TEST_LONG_" + std::string(600, 'N');
		const std::string value = std::string(5000, 'v');
		ASSERT_TRUE(azo::setenv(name, value));
		EXPECT_EQ(azo::getenv(name), std::optional<std::string>(value));

		ASSERT_TRUE(azo::unsetenv(name));
		EXPECT_EQ(azo::getenv(name), std::nullopt);
	}

	TEST(Env, AReadKeepsItsValueAfterTheVariableChanges)
	{
		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_COPY", "before"));
		const std::optional<std::string> before = azo::getenv("AZOTH_ENV_TEST_COPY");

		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_COPY", "after and longer than before"));
		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_COPY"));

		EXPECT_EQ(before, std::optional<std::string>("before"));
	}

	TEST(Env, InvalidNamesReadNothingAndWriteNothing)
	{
		constexpr std::string_view withNull = "AZOTH_ENV\0TEST"sv;

		EXPECT_EQ(azo::getenv(""), std::nullopt);
		EXPECT_EQ(azo::getenv("AZOTH=ENV"), std::nullopt);
		EXPECT_EQ(azo::getenv(withNull), std::nullopt);
		EXPECT_FALSE(azo::setenv("", "value"));
		EXPECT_FALSE(azo::setenv("AZOTH=ENV", "value"));
		EXPECT_FALSE(azo::setenv(withNull, "value"));
		EXPECT_FALSE(azo::unsetenv(""));
		EXPECT_FALSE(azo::unsetenv("AZOTH=ENV"));
		EXPECT_EQ(azo::getenv("AZOTH_ENV"), std::nullopt);
	}

	TEST(Env, AValueWithANullIsRefused)
	{
		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_NULL_VALUE", "kept"));
		EXPECT_FALSE(azo::setenv("AZOTH_ENV_TEST_NULL_VALUE", "a\0b"sv));
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_NULL_VALUE"), std::optional<std::string>("kept"));
		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_NULL_VALUE"));
	}

	TEST(Env, FlagsReadOffWordsAsFalseAndAnythingElseAsTrue)
	{
		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_FLAG"));
		EXPECT_FALSE(azo::getenv_flag("AZOTH_ENV_TEST_FLAG"));
		EXPECT_TRUE(azo::getenv_flag("AZOTH_ENV_TEST_FLAG", true));

		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_FLAG", ""));
		EXPECT_TRUE(azo::getenv_flag("AZOTH_ENV_TEST_FLAG", true));

		for (const std::string_view off : { "0", "false", "FALSE", "Off", "no" })
		{
			ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_FLAG", off));
			EXPECT_FALSE(azo::getenv_flag("AZOTH_ENV_TEST_FLAG", true)) << off;
		}

		for (const std::string_view on : { "1", "true", "yes", "on", "2", "anything" })
		{
			ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_FLAG", on));
			EXPECT_TRUE(azo::getenv_flag("AZOTH_ENV_TEST_FLAG")) << on;
		}

		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_FLAG"));
	}

	TEST(Env, NumbersParseTheWholeValueOrNothing)
	{
		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_NUMBER"));
		EXPECT_EQ(azo::getenv_number<std::uint32_t>("AZOTH_ENV_TEST_NUMBER"), std::nullopt);

		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_NUMBER", "42"));
		EXPECT_EQ(azo::getenv_number<std::uint32_t>("AZOTH_ENV_TEST_NUMBER"), std::optional<std::uint32_t>(42));

		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_NUMBER", "-7"));
		EXPECT_EQ(azo::getenv_number<std::int64_t>("AZOTH_ENV_TEST_NUMBER"), std::optional<std::int64_t>(-7));
		EXPECT_EQ(azo::getenv_number<std::uint32_t>("AZOTH_ENV_TEST_NUMBER"), std::nullopt);

		for (const std::string_view bad : { "", "12abc", "abc", " 1", "4294967296" })
		{
			ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_NUMBER", bad));
			EXPECT_EQ(azo::getenv_number<std::uint32_t>("AZOTH_ENV_TEST_NUMBER"), std::nullopt) << bad;
		}

		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_NUMBER"));
	}

	TEST(Env, EntriesHoldEachVariableOnceAsNameEqualsValue)
	{
		constexpr std::string_view entry = "AZOTH_ENV_TEST_ENTRIES=a=b";
		const azo::env_string expected(entry.begin(), entry.end());
		const azo::env_string prefix(entry.begin(), entry.begin() + entry.find('=') + 1);

		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_ENTRIES", "a=b"));
		const std::optional<azo::vector<azo::env_string>> set = azo::getenv_entries();
		ASSERT_TRUE(set.has_value());
		EXPECT_EQ(std::ranges::count(*set, expected), 1);

		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_ENTRIES"));
		const std::optional<azo::vector<azo::env_string>> unset = azo::getenv_entries();
		ASSERT_TRUE(unset.has_value());
		EXPECT_EQ(std::ranges::count_if(*unset,
					  [&](const azo::env_string & each)
					  {
						  return each.starts_with(prefix);
					  }),
			0);
		EXPECT_EQ(std::ranges::count(*set, expected), 1);
	}

	TEST(Env, ConcurrentReadsAndWritesNeverSeeATornEnvironment)
	{
		constexpr int threadCount = 8;
		constexpr int rounds	  = 4000;
		std::atomic<int> torn{ 0 };
		const auto digits = [](const std::optional<std::string> & text)
		{
			return text && !text->empty() &&
				   std::ranges::all_of(*text,
					   [](char letter)
					   {
						   return letter >= '0' && letter <= '9';
					   });
		};

		azo::vector<std::thread> threads;
		for (int index = 0; index < threadCount; ++index)
		{
			threads.emplace_back(
				[index, &torn, &digits]
				{
					const std::string own = "AZOTH_ENV_TEST_RACE_" + std::to_string(index);
					for (int round = 0; round < rounds; ++round)
					{
						const std::string value = std::to_string(round);
						if (!azo::setenv(own, value) || azo::getenv(own) != value)
						{
							++torn;
						}

						if (!azo::setenv("AZOTH_ENV_TEST_RACE_SHARED", value) || !digits(azo::getenv("AZOTH_ENV_TEST_RACE_SHARED")))
						{
							++torn;
						}

						const std::optional<azo::vector<azo::env_string>> entries = azo::getenv_entries();
						if (!entries || std::ranges::any_of(*entries,
											[](const azo::env_string & entry)
											{
												return entry.find('=') == azo::env_string::npos;
											}))
						{
							++torn;
						}

						if (!azo::unsetenv(own) || azo::getenv(own).has_value())
						{
							++torn;
						}
					}
				});
		}

		for (std::thread & thread : threads)
		{
			thread.join();
		}

		EXPECT_EQ(torn.load(), 0);
		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_RACE_SHARED"));
	}

	// Core decides dev once for all of its sources. The layout is the run-time view of the same switch.
	TEST(Env, DevVariantsFollowTheBuildCoreWasCompiledFor)
	{
		const bool dev = azo::current_build_layout() == azo::build_layout::eDevelopment;

		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_DEV", "17"));
		EXPECT_EQ(azo::getdevenv("AZOTH_ENV_TEST_DEV"), dev ? std::optional<std::string>("17") : std::nullopt);
		EXPECT_EQ(azo::getdevenv_number<int>("AZOTH_ENV_TEST_DEV"), dev ? std::optional<int>(17) : std::nullopt);
		EXPECT_EQ(azo::getdevenv_flag("AZOTH_ENV_TEST_DEV"), dev);

		EXPECT_EQ(azo::setdevenv("AZOTH_ENV_TEST_DEV", "18"), dev);
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_DEV"), std::optional<std::string>(dev ? "18" : "17"));

		EXPECT_EQ(azo::unsetdevenv("AZOTH_ENV_TEST_DEV"), dev);
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_DEV"), dev ? std::nullopt : std::optional<std::string>("17"));

		ASSERT_TRUE(azo::setenv("AZOTH_ENV_TEST_DEV", "0"));
		EXPECT_EQ(azo::getdevenv_flag("AZOTH_ENV_TEST_DEV", true), !dev);

		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_DEV_NEW"));
		EXPECT_EQ(azo::setdevenv("AZOTH_ENV_TEST_DEV_NEW", "created"), dev);
		EXPECT_EQ(azo::getenv("AZOTH_ENV_TEST_DEV_NEW"), dev ? std::optional<std::string>("created") : std::nullopt);

		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_DEV"));
		ASSERT_TRUE(azo::unsetenv("AZOTH_ENV_TEST_DEV_NEW"));
	}
} // namespace
