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

// The os_signpost shim captures events without Instruments.

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/profiling.hpp"

#include "apple_signpost_test_support.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>

static_assert(std::is_same_v<decltype(AZO_PROFILE_PORT), std::uint32_t>);
static_assert(std::is_same_v<decltype(AZO_PROFILE_SECTION_ENTER(0, "section")), std::uint32_t>);
static_assert(std::is_same_v<decltype(AZO_PROFILE_SAMPLING_BEGIN()), bool>);
static_assert(std::is_same_v<decltype(AZO_PROFILE_AWAIT_CAPTURE()), bool>);
static_assert(AZO_PROFILE_THREAD_GROUP_NONE == 0);
static_assert(
	[]
	{
		const std::array groups{ AZO_PROFILE_THREAD_GROUP_NONE,
			AZO_PROFILE_THREAD_GROUP_JOBS,
			AZO_PROFILE_THREAD_GROUP_IO,
			AZO_PROFILE_THREAD_GROUP_SERVICE,
			AZO_PROFILE_THREAD_GROUP_BLOCKING };
		for (std::size_t first = 0; first < groups.size(); ++first)
		{
			for (std::size_t second = first + 1; second < groups.size(); ++second)
			{
				if (groups.at(first) == groups.at(second))
				{
					return false;
				}
			}
		}

		return true;
	}());

#ifndef AZOTH_CONFIG_ENABLE_TRACY
	#define STATIC_ASSERT_STATEMENT_VANISHES(statement)                                                                                                        \
		static_assert(                                                                                                                                         \
			[]                                                                                                                                                 \
			{                                                                                                                                                  \
				int calls = 0;                                                                                                                                 \
				if (calls == 0)                                                                                                                                \
					statement;                                                                                                                                 \
				else                                                                                                                                           \
					++calls;                                                                                                                                   \
				return calls;                                                                                                                                  \
			}() == 0)
	#define STATIC_ASSERT_SCOPE_VANISHES(declaration)                                                                                                          \
		static_assert(                                                                                                                                         \
			[]                                                                                                                                                 \
			{                                                                                                                                                  \
				int calls = 0;                                                                                                                                 \
				{                                                                                                                                              \
					declaration;                                                                                                                               \
				}                                                                                                                                              \
				return calls;                                                                                                                                  \
			}() == 0)

constexpr int & bumped(int & calls)
{
	++calls;

	return calls;
}

STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_SECTION_LEAVE(bumped(calls)));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_LOCK_MARK(bumped(calls)));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_SAMPLING_END());
static_assert(!AZO_PROFILE_SAMPLING_BEGIN());
static_assert(!AZO_PROFILE_AWAIT_CAPTURE());
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ZONE_TEXT_VF(zone, (++calls, "%d"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ZONE_NAME_V(zone, (++calls, "name"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ZONE_NAME_VF(zone, (++calls, "%d"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ZONE_COLOR_V(zone, ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ZONE_VALUE_V(zone, ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_MEMORY_DISCARD_S((++calls, "pool"), ++calls));
static_assert(!AZO_PROFILE_ZONE_IS_ACTIVE_V(zone));
static_assert(AZO_PROFILE_PORT == 0u);
static_assert(
	[]
	{
		int calls	  = 0;
		const auto id = AZO_PROFILE_SECTION_ENTER(++calls, (++calls, "section"));
		AZO_PROFILE_SECTION_LEAVE(id);
		return calls + static_cast<int>(id);
	}() == 0);
#endif

#ifndef AZOTH_CONFIG_PROFILE_IDLE_WAITS
static_assert(
	[]
	{
		int calls = 0;
		{
			AZO_PROFILE_IDLE_ZONE((++calls, "idle"));
			AZO_PROFILE_IDLE_ZONE_VALUE(++calls);
		}

		return calls;
	}() == 0);
#endif

#ifndef AZOTH_CONFIG_ENABLE_TRACY
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ZONE_TEXT((++calls, "text"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ZONE_TEXT_V(zone, (++calls, "text"), ++calls));
#endif

#if !defined(AZOTH_CONFIG_ENABLE_TRACY) && !defined(AZOTH_CONFIG_ENABLE_APPLE_SIGNPOSTS)
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ZONE_NAME((++calls, "name")));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_FIBER_ENTER((++calls, "fiber")));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_FIBER_ENTER_HINT((++calls, "fiber"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_FIBER_LEAVE());
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_FRAME());
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_SET_THREAD_NAME((++calls, "thread")));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_SET_THREAD_NAME_HINT((++calls, "thread"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_APP_INFO((++calls, "info")));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_MESSAGE((++calls, "message")));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_MESSAGE_C((++calls, "message"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_MESSAGE_S((++calls, "message"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_MESSAGE_CS((++calls, "message"), ++calls, ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_MESSAGE_TEXT((++calls, "message"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_MESSAGE_TEXT_C((++calls, "message"), ++calls, ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_MESSAGE_TEXT_S((++calls, "message"), ++calls, ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_MESSAGE_TEXT_CS((++calls, "message"), ++calls, ++calls, ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_PLOT((++calls, "plot"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_WARNING, ++calls, (++calls, "log"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_LOG_S(AZO_PROFILE_SEVERITY_ERROR, ++calls, ++calls, (++calls, "log"), ++calls));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ALLOC((++calls, nullptr), ++calls, (++calls, "pool")));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_FREE((++calls, nullptr), (++calls, "pool")));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_ALLOC_S((++calls, nullptr), ++calls, ++calls, (++calls, "pool")));
STATIC_ASSERT_STATEMENT_VANISHES(AZO_PROFILE_FREE_S((++calls, nullptr), ++calls, (++calls, "pool")));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE((++calls, "zone")));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_C((++calls, "zone"), ++calls));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_S((++calls, "zone"), ++calls));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_CS((++calls, "zone"), ++calls, ++calls));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_DYNAMIC((++calls, "zone")));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_DYNAMIC_C((++calls, "zone"), ++calls));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_DYNAMIC_S((++calls, "zone"), ++calls));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_FUNCTION());
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_FUNCTION_C(++calls));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_FUNCTION_S(++calls));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_FUNCTION_CS(++calls, ++calls));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_NAMED(zone, (++calls, "zone"), (++calls, true)));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_NAMED_C(zone, (++calls, "zone"), ++calls, (++calls, true)));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_NAMED_S(zone, (++calls, "zone"), ++calls, (++calls, true)));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_ZONE_NAMED_CS(zone, (++calls, "zone"), ++calls, ++calls, (++calls, true)));
STATIC_ASSERT_SCOPE_VANISHES(AZO_PROFILE_SECTION(++calls, (++calls, "section")));

TEST(ProfilingDisabled, InstrumentationDoesNotEvaluateArguments)
{
	int calls = 0;
	AZO_PROFILE_ZONE((++calls, "zone"));
	AZO_PROFILE_ZONE_C((++calls, "zone"), ++calls);
	AZO_PROFILE_ZONE_NAME((++calls, "name"));
	AZO_PROFILE_ZONE_TEXT((++calls, "text"), ++calls);
	AZO_PROFILE_ZONE_VALUE(++calls);
	AZO_PROFILE_FIBER_ENTER((++calls, "fiber"));
	AZO_PROFILE_FIBER_LEAVE();
	AZO_PROFILE_FRAME_NAMED((++calls, "frame"));
	AZO_PROFILE_FRAME_START((++calls, "frame"));
	AZO_PROFILE_FRAME_END((++calls, "frame"));
	AZO_PROFILE_SET_THREAD_NAME((++calls, "thread"));
	AZO_PROFILE_APP_INFO((++calls, "info"));
	AZO_PROFILE_MESSAGE((++calls, "message"));
	AZO_PROFILE_PLOT((++calls, "plot"), ++calls);
	AZO_PROFILE_PLOT_CONFIG((++calls, "plot"), ++calls, ++calls, ++calls, ++calls);
	AZO_PROFILE_ALLOC((++calls, nullptr), ++calls, (++calls, "pool"));
	AZO_PROFILE_FREE((++calls, nullptr), (++calls, "pool"));
	AZO_PROFILE_ZONE_S((++calls, "zone"), ++calls);
	AZO_PROFILE_ZONE_DYNAMIC((++calls, "zone"));
	AZO_PROFILE_ZONE_DYNAMIC_C((++calls, "zone"), ++calls);
	AZO_PROFILE_ZONE_TEXT_F((++calls, "%d"), ++calls);
	AZO_PROFILE_ZONE_NAME_F((++calls, "%d"), ++calls);
	AZO_PROFILE_ZONE_COLOR(++calls);
	AZO_PROFILE_FIBER_ENTER_HINT((++calls, "fiber"), ++calls);
	AZO_PROFILE_SET_PROGRAM_NAME((++calls, "program"));
	AZO_PROFILE_MESSAGE_C((++calls, "message"), ++calls);
	AZO_PROFILE_MESSAGE_TEXT((++calls, "message"), ++calls);
	AZO_PROFILE_MESSAGE_TEXT_C((++calls, "message"), ++calls, ++calls);
	AZO_PROFILE_MESSAGE_S((++calls, "message"), ++calls);
	AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_WARNING, ++calls, (++calls, "log"), ++calls);
	AZO_PROFILE_LOG_S(AZO_PROFILE_SEVERITY_ERROR, ++calls, ++calls, (++calls, "log"), ++calls);
	AZO_PROFILE_ALLOC_S((++calls, nullptr), ++calls, ++calls, (++calls, "pool"));
	AZO_PROFILE_FREE_S((++calls, nullptr), ++calls, (++calls, "pool"));
	AZO_PROFILE_MEMORY_DISCARD((++calls, "pool"));
	AZO_PROFILE_PARAMETER_REGISTER((++calls, nullptr), (++calls, nullptr));
	AZO_PROFILE_PARAMETER_SETUP(++calls, (++calls, "param"), AZO_PROFILE_PARAM_BOOL, ++calls);
	AZO_PROFILE_SOURCE_CALLBACK_REGISTER((++calls, nullptr), (++calls, nullptr));
	AZO_PROFILE_FRAME_IMAGE((++calls, nullptr), ++calls, ++calls, ++calls, (++calls, false));
	AZO_PROFILE_SECTION_SETUP(++calls, (++calls, "section"));
	AZO_PROFILE_SECTION(++calls, (++calls, "section"));
	AZO_PROFILE_FUNCTION();
	AZO_PROFILE_FUNCTION_C(++calls);
	AZO_PROFILE_FUNCTION_S(++calls);
	AZO_PROFILE_FUNCTION_CS(++calls, ++calls);
	AZO_PROFILE_ZONE_CS((++calls, "zone"), ++calls, ++calls);
	AZO_PROFILE_ZONE_NAMED(zone, (++calls, "zone"), (++calls, true));
	AZO_PROFILE_ZONE_NAMED_C(zone, (++calls, "zone"), ++calls, (++calls, true));
	AZO_PROFILE_ZONE_NAMED_S(zone, (++calls, "zone"), ++calls, (++calls, true));
	AZO_PROFILE_ZONE_NAMED_CS(zone, (++calls, "zone"), ++calls, ++calls, (++calls, true));
	AZO_PROFILE_ZONE_TEXT_V(zone, (++calls, "text"), ++calls);
	AZO_PROFILE_ZONE_TEXT_VF(zone, (++calls, "%d"), ++calls);
	AZO_PROFILE_ZONE_NAME_V(zone, (++calls, "name"), ++calls);
	AZO_PROFILE_ZONE_NAME_VF(zone, (++calls, "%d"), ++calls);
	AZO_PROFILE_ZONE_COLOR_V(zone, ++calls);
	AZO_PROFILE_ZONE_VALUE_V(zone, ++calls);
	AZO_PROFILE_ZONE_DYNAMIC_S((++calls, "zone"), ++calls);
	AZO_PROFILE_SET_THREAD_NAME_HINT((++calls, "thread"), ++calls);
	AZO_PROFILE_MESSAGE_CS((++calls, "message"), ++calls, ++calls);
	AZO_PROFILE_MESSAGE_TEXT_S((++calls, "message"), ++calls, ++calls);
	AZO_PROFILE_MESSAGE_TEXT_CS((++calls, "message"), ++calls, ++calls, ++calls);
	AZO_PROFILE_MEMORY_DISCARD_S((++calls, "pool"), ++calls);
	AZO_PROFILE_SECTION_LEAVE(bumped(calls));
	AZO_PROFILE_LOCK_MARK(bumped(calls));
	AZO_PROFILE_SAMPLING_END();
	EXPECT_FALSE(AZO_PROFILE_SAMPLING_BEGIN());
	EXPECT_FALSE(AZO_PROFILE_AWAIT_CAPTURE());
	EXPECT_EQ(AZO_PROFILE_SECTION_ENTER(++calls, (++calls, "section")), 0u);
	EXPECT_FALSE(AZO_PROFILE_ZONE_IS_ACTIVE);
	EXPECT_FALSE(AZO_PROFILE_ZONE_IS_ACTIVE_V(zone));
	EXPECT_FALSE(AZO_PROFILE_IS_CONNECTED);
	EXPECT_EQ(AZO_PROFILE_PORT, 0u);
	EXPECT_EQ(calls, 0);
}
#endif

#ifdef AZOTH_CONFIG_ENABLE_TRACY
	#include "azoth/core/platform/env.hpp"

	#include <array>
	#include <chrono>

static_assert(std::is_same_v<decltype(azo::profiling::plot_value(1)), std::int64_t>);
static_assert(std::is_same_v<decltype(azo::profiling::plot_value(1u)), std::int64_t>);
static_assert(std::is_same_v<decltype(azo::profiling::plot_value(std::size_t{ 1 })), std::int64_t>);
static_assert(std::is_same_v<decltype(azo::profiling::plot_value(1.0F)), float>);
static_assert(std::is_same_v<decltype(azo::profiling::plot_value(1.0)), double>);
static_assert(std::is_same_v<decltype(azo::profiling::plot_value(1.0L)), double>);

TEST(TracyMacros, NamedZonesShareAScopeAndTakeEachArgumentOnce)
{
	int calls		   = 0;
	const auto counted = [&calls](auto value)
	{
		++calls;
		return value;
	};
	AZO_PROFILE_ZONE_NAMED(recorded, "named zone", counted(true));
	AZO_PROFILE_ZONE_NAMED(skipped, "skipped zone", counted(false));
	AZO_PROFILE_ZONE_NAMED_C(colored, "colored named zone", 0x00FF00, counted(false));
	AZO_PROFILE_ZONE_NAMED_S(stacked, "callstack named zone", 4, counted(false));
	AZO_PROFILE_ZONE_NAMED_CS(coloredStacked, "colored callstack named zone", 0x00FF00, 4, counted(false));
	EXPECT_EQ(calls, 5);
	static_assert(std::is_same_v<decltype(AZO_PROFILE_ZONE_IS_ACTIVE_V(recorded)), bool>);
	EXPECT_FALSE(AZO_PROFILE_ZONE_IS_ACTIVE_V(skipped));
	EXPECT_FALSE(AZO_PROFILE_ZONE_IS_ACTIVE_V(colored));
	EXPECT_FALSE(AZO_PROFILE_ZONE_IS_ACTIVE_V(stacked));
	EXPECT_FALSE(AZO_PROFILE_ZONE_IS_ACTIVE_V(coloredStacked));
	#ifndef TRACY_ON_DEMAND
	EXPECT_TRUE(AZO_PROFILE_ZONE_IS_ACTIVE_V(recorded));
	#endif

	calls						= 0;
	const std::string_view text = "per-instance text";
	AZO_PROFILE_ZONE_TEXT_V(recorded, counted(text.data()), counted(text.size()));
	AZO_PROFILE_ZONE_TEXT_VF(recorded, "%d of %d", counted(1), 4);
	AZO_PROFILE_ZONE_NAME_V(recorded, counted(text.data()), counted(text.size()));
	AZO_PROFILE_ZONE_NAME_VF(recorded, "%d of %d", counted(1), 4);
	AZO_PROFILE_ZONE_COLOR_V(recorded, counted(0x00FF00u));
	AZO_PROFILE_ZONE_VALUE_V(recorded, counted(1));
	EXPECT_EQ(calls, 8);

	AZO_PROFILE_ZONE_TEXT_V(skipped, text.data(), text.size());
	AZO_PROFILE_ZONE_TEXT_VF(skipped, "%d of %d", 1, 4);
	AZO_PROFILE_ZONE_NAME_V(skipped, text.data(), text.size());
	AZO_PROFILE_ZONE_NAME_VF(skipped, "%d of %d", 1, 4);
	AZO_PROFILE_ZONE_COLOR_V(skipped, 0x00FF00u);
	AZO_PROFILE_ZONE_VALUE_V(skipped, 1);
}

TEST(TracyMacros, CallstackFormsRunWithoutAServer)
{
	AZO_PROFILE_FUNCTION();
	{
		AZO_PROFILE_FUNCTION_C(0x00FF00);
	}

	{
		AZO_PROFILE_FUNCTION_S(4);
	}

	{
		AZO_PROFILE_FUNCTION_CS(0x00FF00, 4);
	}

	{
		AZO_PROFILE_ZONE_CS("colored callstack zone", 0x00FF00, 4);
		const std::string name	  = "dynamic callstack zone";
		const std::uint32_t depth = 4;
		{
			AZO_PROFILE_ZONE_DYNAMIC_S(name.c_str(), depth);
		}

		{
			AZO_PROFILE_ZONE_DYNAMIC_S(nullptr, 4);
		}
	}

	int calls		   = 0;
	const auto counted = [&calls](auto value)
	{
		++calls;
		return value;
	};

	const std::string_view text = "runtime message";
	AZO_PROFILE_MESSAGE_CS(counted("literal message"), counted(0xFF0000u), counted(4));
	AZO_PROFILE_MESSAGE_TEXT_S(counted(text.data()), counted(text.size()), counted(4));
	AZO_PROFILE_MESSAGE_TEXT_CS(counted(text.data()), counted(text.size()), counted(0xFF0000u), counted(4));
	AZO_PROFILE_MEMORY_DISCARD_S(counted("DiscardPool"), counted(4));
	EXPECT_EQ(calls, 12);

	const auto section = AZO_PROFILE_SECTION_ENTER(AZO_PROFILE_CATEGORY_SUBSYSTEM, "profiling tests");
	AZO_PROFILE_SECTION_LEAVE(section);
	EXPECT_LE(AZO_PROFILE_PORT, 65535u);
}

TEST(TracyMacros, PlotTakesEveryArithmeticType)
{
	AZO_PROFILE_PLOT("profiling test plot", 60);
	AZO_PROFILE_PLOT("profiling test plot", 60u);
	AZO_PROFILE_PLOT("profiling test plot", std::size_t{ 60 });
	AZO_PROFILE_PLOT("profiling test plot", 60.5F);
	AZO_PROFILE_PLOT("profiling test plot", 60.5);
}

// Stands in for a Tracy zone and counts text calls.
struct counting_zone
{
	void Text(const char * /*text*/, std::size_t size) // NOLINT(readability-identifier-naming): the name Tracy calls.
	{
		++Calls;
		Bytes += size;
	}

	int Calls		  = 0;
	std::size_t Bytes = 0;
};

TEST(TracyMacros, ZoneTextSkipsAZeroSize)
{
	int calls		   = 0;
	const auto counted = [&calls](auto value)
	{
		++calls;
		return value;
	};

	const std::string_view empty;
	const std::string_view text = "zone text";

	counting_zone ___tracy_scoped_zone; // NOLINT(bugprone-reserved-identifier): AZO_PROFILE_ZONE_TEXT uses this name.
	AZO_PROFILE_ZONE_TEXT(counted(empty.data()), counted(empty.size()));
	EXPECT_EQ(___tracy_scoped_zone.Calls, 0);
	AZO_PROFILE_ZONE_TEXT(counted(text.data()), counted(text.size()));
	EXPECT_EQ(___tracy_scoped_zone.Calls, 1);
	EXPECT_EQ(___tracy_scoped_zone.Bytes, text.size());

	counting_zone named;
	AZO_PROFILE_ZONE_TEXT_V(named, counted(empty.data()), counted(empty.size()));
	EXPECT_EQ(named.Calls, 0);
	AZO_PROFILE_ZONE_TEXT_V(named, counted(text.data()), counted(text.size()));
	EXPECT_EQ(named.Calls, 1);
	EXPECT_EQ(named.Bytes, text.size());
	EXPECT_EQ(calls, 8);
}

TEST(TracyMacros, AwaitCaptureReturnsAtOnceWithoutTheVariable)
{
	ASSERT_TRUE(azo::unsetenv("AZOTH_PROFILE_WAIT_FOR_CAPTURE"));
	const auto start	= std::chrono::steady_clock::now();
	const bool attached = AZO_PROFILE_AWAIT_CAPTURE();
	const auto took		= std::chrono::steady_clock::now() - start;
	EXPECT_EQ(attached, AZO_PROFILE_IS_CONNECTED);
	EXPECT_LT(took, std::chrono::milliseconds(500));
}

TEST(TracyMacros, AwaitCaptureWaitsTheSecondsTheVariableNames)
{
	if (!azo::setdevenv("AZOTH_PROFILE_WAIT_FOR_CAPTURE", "1"))
	{
		GTEST_SKIP() << "the engine reads AZOTH_PROFILE_WAIT_FOR_CAPTURE only in a dev build";
	}

	const auto start	= std::chrono::steady_clock::now();
	const bool attached = AZO_PROFILE_AWAIT_CAPTURE();
	const auto took		= std::chrono::steady_clock::now() - start;
	EXPECT_TRUE(azo::unsetdevenv("AZOTH_PROFILE_WAIT_FOR_CAPTURE"));
	EXPECT_EQ(attached, AZO_PROFILE_IS_CONNECTED);
	if (!attached)
	{
		EXPECT_GE(took, std::chrono::seconds(1));
	}
}

TEST(TracyPoolNames, EqualTextInternsToOnePointer)
{
	const std::array<char, 14> first{ "InternPoolOne" };
	const std::array<char, 14> second{ "InternPoolOne" };
	const std::array<char, 14> other{ "InternPoolTwo" };
	ASSERT_NE(first.data(), second.data());

	const char * const canonical = azo::profiling::intern_pool_name(first.data());
	ASSERT_NE(canonical, nullptr);
	EXPECT_STREQ(canonical, "InternPoolOne");
	EXPECT_EQ(azo::profiling::intern_pool_name(second.data()), canonical);
	EXPECT_EQ(azo::profiling::intern_pool_name(canonical), canonical);
	EXPECT_NE(azo::profiling::intern_pool_name(other.data()), canonical);
	EXPECT_EQ(azo::profiling::intern_pool_name(nullptr), nullptr);
}

namespace
{
	int g_PollsLeft = 0;

	bool finished_after_its_polls() AZO_NOEXCEPT
	{
		return --g_PollsLeft <= 0;
	}
} // namespace

TEST(TracyExitDrain, APollGivesUpAtItsLimit)
{
	g_PollsLeft			= 200;
	const auto start	= std::chrono::steady_clock::now();
	const bool finished = azo::profiling::poll_until(&finished_after_its_polls, 50);
	const auto took		= std::chrono::steady_clock::now() - start;
	EXPECT_FALSE(finished) << "a poll outlived its limit";
	EXPECT_GE(took, std::chrono::milliseconds(50));
}

TEST(TracyExitDrain, APollThatHasFinishedHoldsWithNoTimeLeft)
{
	g_PollsLeft = 1;
	EXPECT_TRUE(azo::profiling::poll_until(&finished_after_its_polls, 0)) << "a finished shutdown was reported as a timeout";
}
#endif

#if defined(AZOTH_CONFIG_ENABLE_APPLE_SIGNPOSTS) && defined(__APPLE__) && defined(__clang__) && !defined(__RESHARPER__) && !defined(__CLION_IDE__)

	#include <os/log.h>
	#include <os/signpost.h>

namespace
{

	namespace sp = azo::test::apple_signpost;
	using azo::profiling::apple_signpost_alloc;
	using azo::profiling::apple_signpost_frame;
	using azo::profiling::apple_signpost_free;
	using azo::profiling::apple_signpost_interval;
	using azo::profiling::apple_signpost_message;
	using azo::profiling::apple_signpost_named_event;
	using azo::profiling::apple_signpost_plot;

	// Each case starts with an empty buffer and signposts enabled.
	class apple_signpost : public testing::Test
	{
	protected:
		void SetUp() override
		{
			sp::reset();
		}
	};

	TEST_F(apple_signpost, IntervalEmitsBeginOnConstructionAndEndOnScopeExit)
	{
		{
			apple_signpost_interval interval("Render");
			EXPECT_EQ(sp::records().size(), 1u) << "begin should emit while the interval is alive";
		}

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 2u);

		EXPECT_EQ(records.at(0).Kind, sp::record_kind::eIntervalBegin);
		EXPECT_EQ(records.at(0).Name, "Zone");
		EXPECT_EQ(records.at(0).Payload, "Render");

		EXPECT_EQ(records.at(1).Kind, sp::record_kind::eIntervalEnd);
		EXPECT_EQ(records.at(1).Name, "Zone");
		EXPECT_EQ(records.at(1).Payload, "Render");

		EXPECT_EQ(records.at(0).Id, records.at(1).Id) << "end must carry the id begin generated";
		EXPECT_NE(records.at(0).Id, 0u);
	}

	TEST_F(apple_signpost, NestedIntervalsGetDistinctIds)
	{
		apple_signpost_interval outer("Outer");
		apple_signpost_interval inner("Inner");

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 2u);
		EXPECT_NE(records.at(0).Id, records.at(1).Id) << "each interval owns a freshly generated id";
	}

	TEST_F(apple_signpost, NamedEventJoinsNameAndText)
	{
		apple_signpost_named_event("Upload", "512 KiB");

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 1u);
		EXPECT_EQ(records.at(0).Kind, sp::record_kind::eEvent);
		EXPECT_EQ(records.at(0).Name, "Event");
		EXPECT_EQ(records.at(0).Payload, "Upload: 512 KiB");
	}

	TEST_F(apple_signpost, MessageEmitsTextPayload)
	{
		apple_signpost_message("scene loaded");

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 1u);
		EXPECT_EQ(records.at(0).Kind, sp::record_kind::eEvent);
		EXPECT_EQ(records.at(0).Name, "Message");
		EXPECT_EQ(records.at(0).Payload, "scene loaded");
	}

	TEST_F(apple_signpost, FrameEventCarriesNoPayload)
	{
		apple_signpost_frame();

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 1u);
		EXPECT_EQ(records.at(0).Kind, sp::record_kind::eEvent);
		EXPECT_EQ(records.at(0).Name, "Frame");
		EXPECT_TRUE(records.at(0).Payload.empty());
	}

	TEST_F(apple_signpost, PlotFormatsNameAndValue)
	{
		apple_signpost_plot("fps", 60.0);

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 1u);
		EXPECT_EQ(records.at(0).Name, "Plot");
		EXPECT_EQ(records.at(0).Payload, "fps=60.000000");
	}

	TEST_F(apple_signpost, AllocAndFreeReportPoolAndPointer)
	{
		int marker		 = 0;
		void const * ptr = &marker;

		apple_signpost_alloc(ptr, 128u, "frame");
		apple_signpost_free(ptr, "frame");

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 2u);

		// The pointer value varies. Check only the prefix and size.
		EXPECT_EQ(records.at(0).Name, "Alloc");
		EXPECT_EQ(records.at(0).Payload.rfind("frame ptr=0x", 0), 0u);
		EXPECT_NE(records.at(0).Payload.find("size=128"), std::string::npos);

		EXPECT_EQ(records.at(1).Name, "Free");
		EXPECT_EQ(records.at(1).Payload.rfind("frame ptr=0x", 0), 0u);
	}

	TEST_F(apple_signpost, DisabledBackendEmitsNothing)
	{
		sp::set_enabled(false);

		{
			apple_signpost_interval interval("Render");
		}

		apple_signpost_frame();
		apple_signpost_message("ignored");
		apple_signpost_plot("fps", 60.0);

		EXPECT_TRUE(sp::records().empty()) << "no records should be captured while signposts are disabled";
	}

	TEST_F(apple_signpost, NullNamesAreTreatedAsEmpty)
	{
		{
			apple_signpost_interval interval(nullptr);
		}

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 2u);
		EXPECT_TRUE(records.at(0).Payload.empty());
		EXPECT_TRUE(records.at(1).Payload.empty());
	}

	TEST_F(apple_signpost, NullAndInvalidIdsEmitNothing)
	{
		os_log_t log = os_log_create("com.azoth.tests", "signpost");

		for (os_signpost_id_t const id : { OS_SIGNPOST_ID_NULL, OS_SIGNPOST_ID_INVALID })
		{
			os_signpost_interval_begin(log, id, "Zone", "%s", "Render");
			os_signpost_interval_end(log, id, "Zone", "%s", "Render");
			os_signpost_event_emit(log, id, "Frame");
			os_signpost_event_emit(log, id, "Message", "%s", "ignored");
		}

		EXPECT_TRUE(sp::records().empty()) << "os_signpost drops a signpost whose id is null or invalid";
	}

	TEST_F(apple_signpost, ExclusiveIdEmits)
	{
		apple_signpost_frame();
		apple_signpost_message("scene loaded");

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 2u);
		EXPECT_EQ(records.at(0).Id, OS_SIGNPOST_ID_EXCLUSIVE);
		EXPECT_EQ(records.at(1).Id, OS_SIGNPOST_ID_EXCLUSIVE);
	}

	void expect_interval(std::size_t begin, std::size_t end, std::string_view name)
	{
		auto const & records = sp::records();
		ASSERT_GT(records.size(), end);
		EXPECT_EQ(records.at(begin).Kind, sp::record_kind::eIntervalBegin);
		EXPECT_EQ(records.at(begin).Payload, name);
		EXPECT_EQ(records.at(end).Kind, sp::record_kind::eIntervalEnd);
		EXPECT_EQ(records.at(end).Payload, name);
		EXPECT_EQ(records.at(begin).Id, records.at(end).Id);
	}

	void function_zone_probe()
	{
		AZO_PROFILE_FUNCTION();
	}

	void function_color_zone_probe()
	{
		AZO_PROFILE_FUNCTION_C(0x00FF00);
	}

	void function_callstack_zone_probe()
	{
		AZO_PROFILE_FUNCTION_S(4);
	}

	void function_color_callstack_zone_probe()
	{
		AZO_PROFILE_FUNCTION_CS(0x00FF00, 4);
	}

	TEST_F(apple_signpost, FunctionZonesAreNamedAfterTheirFunction)
	{
		function_zone_probe();
		function_color_zone_probe();
		function_callstack_zone_probe();
		function_color_callstack_zone_probe();

		ASSERT_EQ(sp::records().size(), 8u);
		expect_interval(0, 1, "function_zone_probe");
		expect_interval(2, 3, "function_color_zone_probe");
		expect_interval(4, 5, "function_callstack_zone_probe");
		expect_interval(6, 7, "function_color_callstack_zone_probe");
	}

	TEST_F(apple_signpost, ColoredCallstackZoneOpensAnInterval)
	{
		{
			AZO_PROFILE_ZONE_CS("Shadows", 0x00FF00, 4);
			EXPECT_EQ(sp::records().size(), 1u) << "begin should emit while the zone is open";
		}

		ASSERT_EQ(sp::records().size(), 2u);
		expect_interval(0, 1, "Shadows");
	}

	TEST_F(apple_signpost, DynamicCallstackZoneOpensAnIntervalUnderItsRuntimeName)
	{
		const std::string name = "Upload " + std::to_string(7);
		{
			AZO_PROFILE_ZONE_DYNAMIC_S(name.c_str(), 4);
			EXPECT_EQ(sp::records().size(), 1u) << "begin should emit while the zone is open";
		}

		ASSERT_EQ(sp::records().size(), 2u);
		expect_interval(0, 1, "Upload 7");
	}

	TEST_F(apple_signpost, IntervalKeepsItsOwnCopyOfTheName)
	{
		const std::string original = "Streaming chunk 7 of the outdoor level";
		auto name				   = std::make_unique<std::string>(original);
		{
			apple_signpost_interval interval(name->c_str());
			name->assign(name->size(), 'x');
			name.reset();
		}

		ASSERT_EQ(sp::records().size(), 2u);
		expect_interval(0, 1, original);
	}

	TEST_F(apple_signpost, IntervalNameLongerThanItsCopyIsCut)
	{
		const std::string name(300, 'n');
		{
			apple_signpost_interval interval(name.c_str());
		}

		{
			AZO_PROFILE_ZONE_DYNAMIC(name.c_str());
		}

		ASSERT_EQ(sp::records().size(), 4u);
		expect_interval(0, 1, std::string(127, 'n'));
		expect_interval(2, 3, std::string(127, 'n'));
	}

	TEST_F(apple_signpost, IntervalThatNeverBeganEmitsNoEnd)
	{
		sp::set_enabled(false);
		{
			AZO_PROFILE_ZONE("Late");
			sp::set_enabled(true);
		}

		EXPECT_TRUE(sp::records().empty()) << "an end with no begin would be unbalanced";
	}

	TEST_F(apple_signpost, ActiveNamedZonesOpenIntervals)
	{
		{
			AZO_PROFILE_ZONE_NAMED(plain, "Named", true);
			AZO_PROFILE_ZONE_NAMED_C(colored, "NamedColored", 0x00FF00, true);
			AZO_PROFILE_ZONE_NAMED_S(stacked, "NamedCallstack", 4, true);
			AZO_PROFILE_ZONE_NAMED_CS(coloredStacked, "NamedColoredCallstack", 0x00FF00, 4, true);
			EXPECT_EQ(sp::records().size(), 4u) << "each begin should emit while its zone is open";
		}

		ASSERT_EQ(sp::records().size(), 8u);
		expect_interval(0, 7, "Named");
		expect_interval(1, 6, "NamedColored");
		expect_interval(2, 5, "NamedCallstack");
		expect_interval(3, 4, "NamedColoredCallstack");
	}

	TEST_F(apple_signpost, InactiveNamedZonesEmitNothing)
	{
		{
			AZO_PROFILE_ZONE_NAMED(plain, "Named", false);
			AZO_PROFILE_ZONE_NAMED_C(colored, "NamedColored", 0x00FF00, false);
			AZO_PROFILE_ZONE_NAMED_S(stacked, "NamedCallstack", 4, false);
			AZO_PROFILE_ZONE_NAMED_CS(coloredStacked, "NamedColoredCallstack", 0x00FF00, 4, false);
		}

		EXPECT_TRUE(sp::records().empty());
	}

	TEST_F(apple_signpost, EveryMessageMacroReachesSignposts)
	{
		const std::string_view text = "scene loaded and then some";
		const std::size_t size		= 12;

		AZO_PROFILE_MESSAGE("plain");
		AZO_PROFILE_MESSAGE_C("colored", 0xFF0000);
		AZO_PROFILE_MESSAGE_S("callstack", 4);
		AZO_PROFILE_MESSAGE_CS("colored callstack", 0xFF0000, 4);
		AZO_PROFILE_MESSAGE_TEXT(text.data(), size);
		AZO_PROFILE_MESSAGE_TEXT_C(text.data(), size, 0xFF0000);
		AZO_PROFILE_MESSAGE_TEXT_S(text.data(), size, 4);
		AZO_PROFILE_MESSAGE_TEXT_CS(text.data(), size, 0xFF0000, 4);

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 8u);
		for (auto const & record : records)
		{
			EXPECT_EQ(record.Kind, sp::record_kind::eEvent);
			EXPECT_EQ(record.Name, "Message");
		}

		EXPECT_EQ(records.at(0).Payload, "plain");
		EXPECT_EQ(records.at(1).Payload, "colored");
		EXPECT_EQ(records.at(2).Payload, "callstack");
		EXPECT_EQ(records.at(3).Payload, "colored callstack");
		for (std::size_t index = 4; index < records.size(); ++index)
		{
			EXPECT_EQ(records.at(index).Payload, "scene loaded") << "a sized message stops at its size";
		}
	}

	TEST_F(apple_signpost, MessageTextLongerThanItsBufferIsCut)
	{
		const std::string text(600, 'm');
		AZO_PROFILE_MESSAGE_TEXT(text.data(), text.size());

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 1u);
		EXPECT_EQ(records.at(0).Payload, std::string(511, 'm'));
	}

	TEST_F(apple_signpost, PlotAcceptsEveryArithmeticType)
	{
		AZO_PROFILE_PLOT("fps", 60);
		AZO_PROFILE_PLOT("fps", 60u);
		AZO_PROFILE_PLOT("fps", std::size_t{ 60 });
		AZO_PROFILE_PLOT("fps", 60.5F);
		AZO_PROFILE_PLOT("fps", 60.5);

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 5u);
		EXPECT_EQ(records.at(0).Payload, "fps=60.000000");
		EXPECT_EQ(records.at(1).Payload, "fps=60.000000");
		EXPECT_EQ(records.at(2).Payload, "fps=60.000000");
		EXPECT_EQ(records.at(3).Payload, "fps=60.500000");
		EXPECT_EQ(records.at(4).Payload, "fps=60.500000");
	}

	TEST_F(apple_signpost, LogMacrosReachSignposts)
	{
		const std::string_view text = "scene loaded and then some";
		const std::size_t size		= 12;

		AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_WARNING, 0xFF0000, text.data(), size);
		AZO_PROFILE_LOG_S(AZO_PROFILE_SEVERITY_ERROR, 0xFF0000, 4, text.data(), size);

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 2u);
		for (auto const & record : records)
		{
			EXPECT_EQ(record.Kind, sp::record_kind::eEvent);
			EXPECT_EQ(record.Name, "Message");
			EXPECT_EQ(record.Payload, "scene loaded");
		}
	}

	std::string runtime_text(std::string_view label)
	{
		return std::string(label) + " text built at run time and kept off the stack";
	}

	TEST_F(apple_signpost, TemporaryArgumentsOutliveTheCall)
	{
		int marker = 0;
		AZO_PROFILE_ZONE("temporaries probe");
		AZO_PROFILE_MESSAGE_TEXT(runtime_text("message").c_str(), runtime_text("message").size());
		AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_INFO, 0xFFFFFF, runtime_text("log").c_str(), runtime_text("log").size());
		AZO_PROFILE_APP_INFO(runtime_text("info").c_str());
		AZO_PROFILE_ZONE_NAME(runtime_text("name").c_str());
		AZO_PROFILE_ALLOC(&marker, sizeof(marker), runtime_text("pool").c_str());
		AZO_PROFILE_FREE(&marker, runtime_text("pool").c_str());
		{
			AZO_PROFILE_ZONE_DYNAMIC(runtime_text("dynamic").c_str());
		}

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 9u);
		EXPECT_EQ(records.at(1).Payload, runtime_text("message"));
		EXPECT_EQ(records.at(2).Payload, runtime_text("log"));
		EXPECT_EQ(records.at(3).Payload, "AppInfo: " + runtime_text("info"));
		EXPECT_EQ(records.at(4).Payload, "ZoneName: " + runtime_text("name"));
		EXPECT_EQ(records.at(5).Payload.rfind(runtime_text("pool") + " ptr=0x", 0), 0u);
		EXPECT_EQ(records.at(6).Payload.rfind(runtime_text("pool") + " ptr=0x", 0), 0u);
		expect_interval(7, 8, runtime_text("dynamic"));
	}

	TEST_F(apple_signpost, NullAllocationIsSkipped)
	{
		int marker			 = 0;
		void * const missing = nullptr;

		AZO_PROFILE_ALLOC(missing, sizeof(marker), "NullPool");
		AZO_PROFILE_ALLOC_S(missing, sizeof(marker), 4, "NullPool");
		EXPECT_TRUE(sp::records().empty());

		AZO_PROFILE_ALLOC(&marker, sizeof(marker), "NullPool");
		EXPECT_EQ(sp::records().size(), 1u);
		AZO_PROFILE_FREE(&marker, "NullPool");
		AZO_PROFILE_ALLOC_S(&marker, sizeof(marker), 4, "NullPool");
		EXPECT_EQ(sp::records().size(), 3u);
		AZO_PROFILE_FREE_S(&marker, 4, "NullPool");
	}

	TEST_F(apple_signpost, ThreadNameHintEmitsTheNameEvent)
	{
		AZO_PROFILE_SET_THREAD_NAME_HINT("profiling tests", AZO_PROFILE_THREAD_GROUP_SERVICE);

		auto const & records = sp::records();
		ASSERT_EQ(records.size(), 1u);
		EXPECT_EQ(records.at(0).Name, "Event");
		EXPECT_EQ(records.at(0).Payload, "ThreadName: profiling tests");
	}

	TEST_F(apple_signpost, EachBoundArgumentIsEvaluatedOnce)
	{
		int calls		   = 0;
		const auto counted = [&calls](auto value)
		{
			++calls;
			return value;
		};

		int marker = 0;

		AZO_PROFILE_FIBER_ENTER(counted("probe fiber"));
		AZO_PROFILE_FIBER_LEAVE();
		AZO_PROFILE_FIBER_ENTER_HINT(counted("probe fiber"), 1);
		AZO_PROFILE_FIBER_LEAVE();
		EXPECT_EQ(calls, 2);

		calls = 0;
		AZO_PROFILE_ZONE("evaluation probe");
		AZO_PROFILE_ZONE_NAME(counted("renamed"));
		AZO_PROFILE_SET_THREAD_NAME(counted("profiling tests"));
		AZO_PROFILE_SET_THREAD_NAME_HINT(counted("profiling tests"), 1);
		AZO_PROFILE_APP_INFO(counted("info"));
		EXPECT_EQ(calls, 4);

		calls = 0;
		AZO_PROFILE_MESSAGE(counted("message"));
		AZO_PROFILE_MESSAGE_C(counted("message"), 0xFF0000);
		AZO_PROFILE_MESSAGE_S(counted("message"), 4);
		AZO_PROFILE_MESSAGE_CS(counted("message"), 0xFF0000, 4);
		AZO_PROFILE_MESSAGE_TEXT(counted("message"), counted(7));
		AZO_PROFILE_MESSAGE_TEXT_C(counted("message"), counted(7), 0xFF0000);
		AZO_PROFILE_MESSAGE_TEXT_S(counted("message"), counted(7), 4);
		AZO_PROFILE_MESSAGE_TEXT_CS(counted("message"), counted(7), 0xFF0000, 4);
		AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_INFO, 0xFFFFFF, counted("message"), counted(7));
		AZO_PROFILE_LOG_S(AZO_PROFILE_SEVERITY_INFO, 0xFFFFFF, 4, counted("message"), counted(7));
		EXPECT_EQ(calls, 16);

		calls = 0;
		AZO_PROFILE_PLOT(counted("plot"), counted(60));
		AZO_PROFILE_ALLOC(counted(&marker), counted(sizeof(marker)), counted("EvaluationPool"));
		AZO_PROFILE_FREE(counted(&marker), counted("EvaluationPool"));
		AZO_PROFILE_ALLOC_S(counted(&marker), counted(sizeof(marker)), 4, counted("EvaluationPool"));
		AZO_PROFILE_FREE_S(counted(&marker), 4, counted("EvaluationPool"));
		EXPECT_EQ(calls, 12);

		calls = 0;

		{
			AZO_PROFILE_ZONE_DYNAMIC(counted("dynamic"));
		}

		{
			AZO_PROFILE_ZONE_DYNAMIC_C(counted("dynamic"), 0x00FF00);
		}

		{
			AZO_PROFILE_ZONE_DYNAMIC_S(counted("dynamic"), 4);
		}

		AZO_PROFILE_ZONE_NAMED(named, "named", counted(true));
		EXPECT_EQ(calls, 4);
	}

	TEST_F(apple_signpost, StatementMacrosStayUnderAnUnbracedIf)
	{
		int marker	= 0;
		int skipped = 0;
		AZO_PROFILE_ZONE("guard probe");
		const bool taken = sp::records().size() != 1u;

		if (taken)
			AZO_PROFILE_ZONE_NAME("guarded");
		else
			++skipped;

		if (taken)
			AZO_PROFILE_FIBER_ENTER("guarded");
		else
			++skipped;

		if (taken)
			AZO_PROFILE_FIBER_ENTER_HINT("guarded", 1);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_FRAME();
		else
			++skipped;

		if (taken)
			AZO_PROFILE_SET_THREAD_NAME("guarded");
		else
			++skipped;

		if (taken)
			AZO_PROFILE_SET_THREAD_NAME_HINT("guarded", 1);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_APP_INFO("guarded");
		else
			++skipped;

		if (taken)
			AZO_PROFILE_MESSAGE("guarded");
		else
			++skipped;

		if (taken)
			AZO_PROFILE_MESSAGE_C("guarded", 0xFF0000);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_MESSAGE_S("guarded", 4);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_MESSAGE_CS("guarded", 0xFF0000, 4);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_MESSAGE_TEXT("guarded", 7);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_MESSAGE_TEXT_C("guarded", 7, 0xFF0000);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_MESSAGE_TEXT_S("guarded", 7, 4);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_MESSAGE_TEXT_CS("guarded", 7, 0xFF0000, 4);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_INFO, 0xFFFFFF, "guarded", 7);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_LOG_S(AZO_PROFILE_SEVERITY_INFO, 0xFFFFFF, 4, "guarded", 7);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_PLOT("guarded", 60);
		else
			++skipped;

		if (taken)
			AZO_PROFILE_ALLOC(&marker, sizeof(marker), "GuardedPool");
		else
			++skipped;

		if (taken)
			AZO_PROFILE_FREE(&marker, "GuardedPool");
		else
			++skipped;

		if (taken)
			AZO_PROFILE_ALLOC_S(&marker, sizeof(marker), 4, "GuardedPool");
		else
			++skipped;

		if (taken)
			AZO_PROFILE_FREE_S(&marker, 4, "GuardedPool");
		else
			++skipped;

		EXPECT_EQ(skipped, 22);
	}

} // namespace

#endif
