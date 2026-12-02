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

#include "azoth/base/pp/discard.hpp"
#include "azoth/core/stl/cstring_view.hpp"

#include <gtest/gtest.h>

#include <compare>
#include <cstddef>
#include <cstring>
#include <format>
#include <functional>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_set>

using namespace azo;
using namespace azo::literals;

static_assert(sizeof(c_string_view) == sizeof(const char *) + sizeof(std::size_t));
static_assert(std::is_trivially_copyable_v<c_string_view>);

static_assert(std::ranges::view<c_string_view>);
static_assert(std::ranges::borrowed_range<c_string_view>);
static_assert(std::ranges::random_access_range<c_string_view>);

static_assert(
	[]
	{
		c_string_view cv = "hello";
		return cv.size() == 5 && !cv.empty() && cv.front() == 'h' && cv.back() == 'o';
	}());
static_assert(c_string_view("hello").substr(1, 3) == std::string_view("ell"));
static_assert("hello"_csv == "hello");

// string_view has no guaranteed terminator so it must not convert.
static_assert(std::is_constructible_v<c_string_view, const char *>);
static_assert(std::is_constructible_v<c_string_view, std::string>);
static_assert(!std::is_constructible_v<c_string_view, std::nullptr_t>);
static_assert(!std::is_constructible_v<c_string_view, std::string_view>);

TEST(CStringView, DefaultConstructedIsEmptyButTerminated)
{
	c_string_view cv;
	EXPECT_TRUE(cv.empty());
	EXPECT_EQ(cv.size(), 0u);
	EXPECT_EQ(*cv.c_str(), '\0');
	EXPECT_EQ(std::strlen(cv.c_str()), 0u);
}

TEST(CStringView, CStrHandsAValidPointerToCApis)
{
	c_string_view cv = "engine";
	EXPECT_STREQ(cv.c_str(), "engine");
	EXPECT_EQ(std::strlen(cv.c_str()), cv.size());
	// pos == size() names the terminator and stays in range.
	EXPECT_EQ(cv[cv.size()], '\0'); // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
}

TEST(CStringView, ConstructsFromStdString)
{
	std::string owner = "from a std::string";
	c_string_view cv  = owner;
	EXPECT_EQ(cv.size(), owner.size());
	EXPECT_STREQ(cv.c_str(), owner.c_str());
}

TEST(CStringView, LiteralSuffix)
{
	auto cv = "literal"_csv;
	static_assert(std::is_same_v<decltype(cv), c_string_view>);
	EXPECT_EQ(cv, c_string_view("literal"));
}

TEST(CStringView, ElementAccess)
{
	c_string_view cv = "abc";
	EXPECT_EQ(cv.front(), 'a');
	EXPECT_EQ(cv.back(), 'c');
	EXPECT_EQ(cv.at(0), 'a');
	// at() permits the terminator index but traps past it.
	EXPECT_EQ(cv.at(cv.size()), '\0');
	EXPECT_DEATH(AZO_DISCARD(cv.at(cv.size() + 1)), "basic_c_string_view::at pos past size");
}

TEST(CStringView, RemovePrefixKeepsTermination)
{
	c_string_view cv = "prefixed";
	cv.remove_prefix(6);
	EXPECT_EQ(cv, c_string_view("ed"));
	EXPECT_STREQ(cv.c_str(), "ed");
	EXPECT_EQ(std::strlen(cv.c_str()), cv.size());
}

TEST(CStringView, SubstrDegradesToStringView)
{
	c_string_view cv = "abcdef";
	static_assert(std::is_same_v<decltype(cv.substr(1, 2)), std::string_view>);
	EXPECT_EQ(cv.substr(2), std::string_view("cdef"));
}

TEST(CStringView, Comparisons)
{
	c_string_view a = "alpha";
	c_string_view b = "beta";
	EXPECT_TRUE(a == "alpha");
	EXPECT_TRUE(a != b);
	EXPECT_TRUE(a < b);
	EXPECT_EQ(a <=> a, std::strong_ordering::equal);
	EXPECT_EQ((a <=> b), std::strong_ordering::less);
}

TEST(CStringView, SearchAndPredicates)
{
	c_string_view cv = "the quick brown fox";
	EXPECT_TRUE(cv.starts_with("the"));
	EXPECT_TRUE(cv.ends_with("fox"));
	EXPECT_TRUE(cv.contains("quick"));
	EXPECT_EQ(cv.find("brown"), 10u);
	EXPECT_EQ(cv.find('z'), c_string_view::npos);
}

TEST(CStringView, ConvertsToStringView)
{
	c_string_view cv	= "convertible";
	std::string_view sv = cv;
	EXPECT_EQ(sv, std::string_view("convertible"));
}

TEST(CStringView, HashesLikeStringView)
{
	c_string_view cv = "keyed";
	EXPECT_EQ(std::hash<c_string_view>{}(cv), std::hash<std::string_view>{}(std::string_view("keyed")));

	std::unordered_set<c_string_view> set;
	set.insert("keyed");
	EXPECT_TRUE(set.contains(c_string_view("keyed")));
}

TEST(CStringView, Formats)
{
	c_string_view cv = "world";
	EXPECT_EQ(std::format("hello {}", cv), "hello world");
	EXPECT_EQ(std::format("{:>7}", cv), "  world");
}
