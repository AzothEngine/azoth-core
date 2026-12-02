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

#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/compressed_tuple.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

using namespace azo;

namespace
{

	constexpr std::size_t align_up(std::size_t n, std::size_t a) AZO_NOEXCEPT
	{
		const std::size_t r = n % a;

		return (r != 0u) ? (n + (a - r)) : n;
	}

	struct empty
	{
	};

	struct point
	{
		int x = 0;
		int y = 0;
	};

	struct swappable_reference
	{
		int & value;

		friend constexpr void swap(swappable_reference & left, swappable_reference & right) AZO_NOEXCEPT
		{
			std::swap(left.value, right.value);
		}
	};

	template <class T, class Tuple>
	concept can_make_from_tuple = requires(Tuple && t) { MakeFromTuple<T>(AZO_FWD(t)); };

	static_assert(can_make_from_tuple<point, compressed_tuple<int, int>>);
	static_assert(can_make_from_tuple<long, std::tuple<int>>);
	static_assert(!can_make_from_tuple<int *, std::tuple<void *>>);
	static_assert(!std::is_swappable_v<compressed_tuple<const int>>);

} // namespace

static_assert(std::is_same_v<decltype(get<0>(std::declval<compressed_tuple<int> &>())), int &>);
static_assert(std::is_same_v<decltype(get<0>(std::declval<const compressed_tuple<int> &>())), const int &>);
static_assert(std::is_same_v<decltype(get<0>(std::declval<compressed_tuple<int> &&>())), int &&>);
static_assert(std::is_same_v<decltype(get<0>(std::declval<const compressed_tuple<int> &&>())), const int &&>);
static_assert(std::is_same_v<decltype(get<0>(std::declval<compressed_tuple<int &&> &>())), int &>);
static_assert(std::is_same_v<decltype(get<0>(std::declval<const compressed_tuple<int &&> &>())), int &>);
static_assert(std::is_same_v<decltype(get<0>(std::declval<compressed_tuple<int &&> &&>())), int &&>);
static_assert(std::is_same_v<decltype(get<0>(std::declval<const compressed_tuple<int &&> &&>())), int &&>);

// Reordering storage by alignment cuts the padding of the declared layout.
static_assert(sizeof(compressed_tuple<char, double, char>) == align_up(sizeof(char) + sizeof(double) + sizeof(char), alignof(double)));
static_assert(sizeof(compressed_tuple<char, double, char>) < sizeof(std::tuple<char, double, char>));
static_assert(sizeof(compressed_tuple<int, short, short>) == align_up(sizeof(int) + sizeof(short) + sizeof(short), alignof(int)));
static_assert(sizeof(compressed_tuple<char, short, char>) == sizeof(char) + sizeof(short) + sizeof(char));
static_assert(sizeof(compressed_tuple<std::uint64_t, std::uint32_t, std::uint32_t>) ==
			  align_up(sizeof(std::uint64_t) + sizeof(std::uint32_t) + sizeof(std::uint32_t), alignof(std::uint64_t)));

// empty, non-final element types fold away with EBO.
static_assert(sizeof(compressed_tuple<int, empty>) == sizeof(int));

// The interface keeps declaration order.
static_assert(std::tuple_size_v<compressed_tuple<int, short>> == 2);
static_assert(std::is_same_v<std::tuple_element_t<0, compressed_tuple<int, short>>, int>);
static_assert(std::is_same_v<std::tuple_element_t<1, compressed_tuple<int, short>>, short>);

TEST(CompressedTuple, GetByIndex)
{
	compressed_tuple<int, double, char> t(1, 2.5, 'z');
	EXPECT_EQ(get<0>(t), 1);
	EXPECT_EQ(get<1>(t), 2.5);
	EXPECT_EQ(get<2>(t), 'z');

	get<0>(t) = 7;
	EXPECT_EQ(get<0>(t), 7);
}

TEST(CompressedTuple, GetByType)
{
	compressed_tuple<int, double, std::string> t(3, 4.0, std::string{ "hi" });
	EXPECT_EQ(get<int>(t), 3);
	EXPECT_EQ(get<double>(t), 4.0);
	EXPECT_EQ(get<std::string>(t), "hi");
}

TEST(CompressedTuple, StructuredBindings)
{
	compressed_tuple<int, char> t(5, 'a');
	auto & [number, letter] = t;
	EXPECT_EQ(number, 5);
	EXPECT_EQ(letter, 'a');

	number = 9;
	EXPECT_EQ(get<0>(t), 9);
}

TEST(CompressedTuple, Comparisons)
{
	compressed_tuple<int, int> a(1, 2);
	compressed_tuple<int, int> b(1, 3);

	EXPECT_TRUE(a == a);
	EXPECT_TRUE(a != b);
	EXPECT_TRUE(a < b);
	EXPECT_TRUE(b > a);
	EXPECT_TRUE(a <= a);
	EXPECT_TRUE(b >= a);
}

TEST(CompressedTuple, MemberAndFreeSwap)
{
	compressed_tuple<int, char> a(1, 'a');
	compressed_tuple<int, char> b(2, 'b');

	a.swap(b);
	EXPECT_EQ(get<0>(a), 2);
	EXPECT_EQ(get<0>(b), 1);

	// Free swap must exchange once, not return to the original.
	azo::swap(a, b);
	EXPECT_EQ(get<0>(a), 1);
	EXPECT_EQ(get<1>(a), 'a');
}

TEST(CompressedTuple, SwapUsesElementCustomization)
{
	int left  = 1;
	int right = 2;
	compressed_tuple<swappable_reference> a{ swappable_reference{ left } };
	compressed_tuple<swappable_reference> b{ swappable_reference{ right } };
	static_assert(noexcept(azo::swap(a, b)) == !AZOTH_CONFIG_DISABLE_NOEXCEPT);
	azo::swap(a, b);
	EXPECT_EQ(left, 2);
	EXPECT_EQ(right, 1);
}

TEST(CompressedTuple, MakeTie)
{
	auto made = MakeTuple(1, 2.5, 'x');
	static_assert(std::is_same_v<decltype(made), compressed_tuple<int, double, char>>);
	EXPECT_EQ(get<2>(made), 'x');

	int x	  = 0;
	char y	  = 0;
	Tie(x, y) = MakeTuple(3, 'q');
	EXPECT_EQ(x, 3);
	EXPECT_EQ(y, 'q');
}

TEST(CompressedTuple, ApplyAndMakeFrom)
{
	using arguments = compressed_tuple<int, int>;
	static_assert(noexcept(Apply([](int, int) AZO_NOEXCEPT {}, std::declval<arguments &>())) == !AZOTH_CONFIG_DISABLE_NOEXCEPT);
	static_assert(!noexcept(Apply([](int, int) {}, std::declval<arguments &>())));
	static_assert(noexcept(MakeFromTuple<point>(std::declval<arguments &>())) == !AZOTH_CONFIG_DISABLE_NOEXCEPT);
	static_assert(!noexcept(MakeFromTuple<std::string>(std::declval<std::tuple<const char *> &>())));

	const int sum = Apply(
		[](int a, int b, int c)
		{
			return a + b + c;
		},
		MakeTuple(1, 2, 3));
	EXPECT_EQ(sum, 6);

	auto p = MakeFromTuple<point>(MakeTuple(4, 5));
	EXPECT_EQ(p.x, 4);
	EXPECT_EQ(p.y, 5);
}

TEST(CompressedTuple, Cat)
{
	auto t = TupleCat(MakeTuple(1, 2), MakeTuple('a', 3.0));
	static_assert(std::is_same_v<decltype(t), compressed_tuple<int, int, char, double>>);
	EXPECT_EQ(get<0>(t), 1);
	EXPECT_EQ(get<2>(t), 'a');
	EXPECT_EQ(get<3>(t), 3.0);
}

TEST(CompressedTuple, ConvertingConstruct)
{
	compressed_tuple<long, double> from(1, 2);
	compressed_tuple<long long, double> to(from);
	EXPECT_EQ(get<0>(to), 1);
	EXPECT_EQ(get<1>(to), 2.0);
}

TEST(CompressedTuple, TieAssignsThroughFromSameTypeTie)
{
	int sx			 = 0;
	int sy			 = 0;
	int sa			 = 1;
	int sb			 = 2;
	std::tie(sx, sy) = std::tie(sa, sb);
	ASSERT_EQ(sx, 1) << "std::tie";
	ASSERT_EQ(sy, 2) << "std::tie";

	int x	  = 0;
	int y	  = 0;
	int a	  = 1;
	int b	  = 2;
	Tie(x, y) = Tie(a, b);
	EXPECT_EQ(x, 1);
	EXPECT_EQ(y, 2);

	int u	 = 0;
	int v	 = 7;
	auto lhs = Tie(u);
	auto rhs = Tie(v);
	lhs		 = rhs;
	EXPECT_EQ(u, 7);
	EXPECT_EQ(&get<0>(lhs), &u) << "assignment rebound the reference element";

	int p		   = 0;
	int q		   = 9;
	auto forwardTo = ForwardAsTuple(std::move(p));
	forwardTo	   = ForwardAsTuple(std::move(q));
	EXPECT_EQ(p, 9) << "rvalue reference element";
}
