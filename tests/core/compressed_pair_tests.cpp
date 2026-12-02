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
#include "azoth/core/stl/compressed_pair.hpp"

#include <gtest/gtest.h>

#include <concepts>
#include <memory>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

using namespace azo;

namespace
{

	struct empty
	{
	};

	struct throwing_move
	{
		int value{};
		throwing_move()									 = default;
		throwing_move(throwing_move const &)			 = default;
		throwing_move & operator=(throwing_move const &) = default;
		~throwing_move()								 = default;

		// NOLINTNEXTLINE(bugprone-unsafe-to-allow-exceptions). Exercise throwing element construction.
		throwing_move(throwing_move && other) AZO_NOEXCEPT_COND(false) : value(other.value)
		{
			throw std::runtime_error("pair element move failed");
		}

		// NOLINTNEXTLINE(bugprone-unsafe-to-allow-exceptions). Exercise throwing element assignment.
		throwing_move & operator=(throwing_move && other) AZO_NOEXCEPT_COND(false)
		{
			value = other.value;
			throw std::runtime_error("pair element move assignment failed");
		}
	};

	struct explicit_value
	{
		int value;

		explicit explicit_value(int value) AZO_NOEXCEPT : value(value) {}
	};

	struct move_argument_reader
	{
		int value;

		explicit move_argument_reader(throwing_move const & argument) AZO_NOEXCEPT : value(argument.value) {}
	};

	struct empty_observed
	{
		static inline int s_Constructions{};
		static inline int s_Destructions{};

		empty_observed() = delete;

		explicit empty_observed([[maybe_unused]] int value) AZO_NOEXCEPT
		{
			++s_Constructions;
		}

		empty_observed([[maybe_unused]] empty_observed const & source) AZO_NOEXCEPT
		{
			++s_Constructions;
		}

		empty_observed([[maybe_unused]] empty_observed && source) AZO_NOEXCEPT
		{
			++s_Constructions;
		}

		empty_observed & operator=(empty_observed const &) = default;
		empty_observed & operator=(empty_observed &&)	   = default;

		~empty_observed()
		{
			++s_Destructions;
		}
	};

	struct immovable_swappable
	{
		int value;

		explicit immovable_swappable(int value) AZO_NOEXCEPT : value(value) {}

		immovable_swappable(immovable_swappable const &)			 = delete;
		immovable_swappable(immovable_swappable &&)					 = delete;
		immovable_swappable & operator=(immovable_swappable const &) = delete;
		immovable_swappable & operator=(immovable_swappable &&)		 = delete;
		~immovable_swappable()										 = default;

		friend void swap(immovable_swappable & lhs, immovable_swappable & rhs) AZO_NOEXCEPT
		{
			std::swap(lhs.value, rhs.value);
		}
	};

	template <class T>
	concept can_pair_with_int = requires(T && value) { make_compressed_pair(AZO_FWD(value), 0); };

	static_assert(can_pair_with_int<std::unique_ptr<int>>);
	static_assert(!can_pair_with_int<std::unique_ptr<int> &>);

} // namespace

// An empty element folds into a base and takes no space.
static_assert(sizeof(compressed_pair<empty, int>) == sizeof(int));
static_assert(sizeof(compressed_pair<int, empty>) == sizeof(int));
static_assert(sizeof(compressed_pair<empty, int>) <= sizeof(std::pair<empty, int>));

static_assert(sizeof(compressed_pair<empty, empty>) <= sizeof(std::pair<empty, empty>));

static_assert(std::tuple_size_v<compressed_pair<int, char>> == 2);
static_assert(std::is_same_v<std::tuple_element_t<0, compressed_pair<int, char>>, int>);
static_assert(std::is_same_v<std::tuple_element_t<1, compressed_pair<int, char>>, char>);

TEST(CompressedPair, BasicAccess)
{
	compressed_pair<int, std::string> p(5, "hello");
	EXPECT_EQ(p.first(), 5);
	EXPECT_EQ(p.second(), "hello");

	p.first() = 7;
	EXPECT_EQ(p.first(), 7);
}

TEST(CompressedPair, ElementTraitsMatchOperations)
{
	using throwing_pair = compressed_pair<throwing_move, int>;
	EXPECT_FALSE(std::is_nothrow_move_constructible_v<throwing_pair>);
	EXPECT_FALSE(std::is_nothrow_move_assignable_v<throwing_pair>);
	EXPECT_FALSE((std::is_default_constructible_v<compressed_pair<empty_observed, empty>>));
	EXPECT_FALSE((std::is_constructible_v<compressed_pair<int, int>, std::string, int>));
	EXPECT_FALSE((std::is_convertible_v<std::pair<int, int>, compressed_pair<explicit_value, int>>));
	EXPECT_FALSE((std::is_convertible_v<std::pair<int, int> const &, compressed_pair<explicit_value, int>>));
	EXPECT_FALSE((std::is_swappable_v<compressed_pair<int const, int>>));
	EXPECT_TRUE((std::is_swappable_v<compressed_pair<immovable_swappable, int>>));
	EXPECT_TRUE((std::is_nothrow_move_constructible_v<compressed_pair<std::unique_ptr<int>, int>>));
}

TEST(CompressedPair, EmptyElementsOwnTheirLifetimes)
{
	static_assert(std::is_empty_v<empty_observed>);
	empty_observed::s_Constructions = 0;
	empty_observed::s_Destructions	= 0;
	{
		compressed_pair<empty_observed, empty> original{ 7, empty{} };
		compressed_pair<empty_observed, empty> copied				  = original;
		[[maybe_unused]] compressed_pair<empty_observed, empty> moved = std::move(copied);
		EXPECT_EQ(empty_observed::s_Constructions, 3);
		EXPECT_EQ(empty_observed::s_Destructions, 0);
	}

	EXPECT_EQ(empty_observed::s_Destructions, 3);
}

TEST(CompressedPair, EmptyElementsHaveDistinctAddresses)
{
	compressed_pair<empty, empty> left;
	compressed_pair<empty, empty> right;
	EXPECT_NE(std::addressof(left.first()), std::addressof(left.second()));
	EXPECT_NE(std::addressof(left.first()), std::addressof(right.first()));
	EXPECT_NE(std::addressof(left.second()), std::addressof(right.second()));
}

TEST(CompressedPair, SwapUsesElementCustomization)
{
	compressed_pair<immovable_swappable, int> left{ 1, 3 };
	compressed_pair<immovable_swappable, int> right{ 2, 4 };
	azo::swap(left, right);
	EXPECT_EQ(left.first().value, 2);
	EXPECT_EQ(left.second(), 4);
	EXPECT_EQ(right.first().value, 1);
	EXPECT_EQ(right.second(), 3);
}

TEST(CompressedPair, RvalueGetPreservesElementReferences)
{
	int referred = 7;
	compressed_pair<int &, int> pair{ referred, 3 };
	auto && reference = azo::get<0>(std::move(pair)); // NOLINT(performance-move-const-arg). Select the rvalue get overload.
	EXPECT_TRUE((std::same_as<decltype(reference), int &>));
	reference = 11;
	EXPECT_EQ(referred, 11);
	EXPECT_TRUE((std::same_as<decltype(azo::get<0>(std::declval<compressed_pair<int, int> const &&>())), int const &&>));
}

TEST(CompressedPair, MoveExceptionsPropagate)
{
	using throwing_pair = compressed_pair<throwing_move, int>;
	throwing_pair constructorSource;
	EXPECT_THROW(throwing_pair{ std::move(constructorSource) }, std::runtime_error);
	throwing_pair assignmentSource;
	throwing_pair destination;
	EXPECT_THROW(destination = std::move(assignmentSource), std::runtime_error);
}

TEST(CompressedPair, PiecewiseDoesNotMoveTheArgumentTupleAgain)
{
	using reading_pair = compressed_pair<move_argument_reader, int>;
	EXPECT_EQ(noexcept(reading_pair{ std::piecewise_construct, std::tuple<throwing_move>{}, std::tuple<int>{ 3 } }), !AZOTH_CONFIG_DISABLE_NOEXCEPT);
	reading_pair pair{ std::piecewise_construct, std::tuple<throwing_move>{}, std::tuple<int>{ 3 } };
	EXPECT_EQ(pair.first().value, 0);
	EXPECT_EQ(pair.second(), 3);
}

TEST(CompressedPair, StdPairMovesElementsAndRetainsReferences)
{
	int referred = 11;
	std::pair<std::unique_ptr<int>, int &> constructorSource{ std::make_unique<int>(13), referred };
	using referencing_pair = compressed_pair<std::unique_ptr<int>, int &>;
	referencing_pair constructed{ std::move(constructorSource) };
	ASSERT_NE(constructed.first(), nullptr);
	EXPECT_EQ(*constructed.first(), 13);
	EXPECT_EQ(std::addressof(constructed.second()), std::addressof(referred));

	int assignmentReferred = 3;
	referencing_pair assigned{ std::make_unique<int>(1), assignmentReferred };
	std::pair<std::unique_ptr<int>, int &> assignmentSource{ std::make_unique<int>(7), referred };
	assigned = std::move(assignmentSource);
	ASSERT_NE(assigned.first(), nullptr);
	EXPECT_EQ(*assigned.first(), 7);
	EXPECT_EQ(assignmentReferred, 11);
	EXPECT_EQ(std::addressof(assigned.second()), std::addressof(assignmentReferred));
}

TEST(CompressedPair, FromStdPairAndAssign)
{
	std::pair<int, std::string> sp(10, "world");
	compressed_pair<int, std::string> p(sp);
	EXPECT_EQ(p.first(), 10);
	EXPECT_EQ(p.second(), "world");

	p = std::pair<int, std::string>(20, "again");
	EXPECT_EQ(p.first(), 20);
	EXPECT_EQ(p.second(), "again");
}

TEST(CompressedPair, Piecewise)
{
	compressed_pair<int, std::string> p(std::piecewise_construct, std::make_tuple(100), std::make_tuple("piecewise"));
	EXPECT_EQ(p.first(), 100);
	EXPECT_EQ(p.second(), "piecewise");
}

TEST(CompressedPair, CopyMoveSwap)
{
	compressed_pair<int, std::string> a(1, "a");
	compressed_pair<int, std::string> b(2, "b");

	compressed_pair<int, std::string> c(a);
	EXPECT_EQ(c.first(), 1);

	a.swap(b);
	EXPECT_EQ(a.first(), 2);
	EXPECT_EQ(b.first(), 1);

	azo::swap(a, b);
	EXPECT_EQ(a.first(), 1);
	EXPECT_EQ(a.second(), "a");
}

TEST(CompressedPair, Comparisons)
{
	compressed_pair<int, int> a(1, 2);
	compressed_pair<int, int> b(1, 3);

	EXPECT_TRUE(a == a);
	EXPECT_TRUE(a != b);
	EXPECT_TRUE(a < b);
	EXPECT_TRUE(b > a);
	EXPECT_TRUE((a <=> b) < 0);
}

TEST(CompressedPair, ToStdPairAndMake)
{
	auto p = make_compressed_pair(5, std::string("make"));
	static_assert(std::is_same_v<decltype(p), compressed_pair<int, std::string>>);

	std::pair<int, std::string> sp = p;
	EXPECT_EQ(sp.first, 5);
	EXPECT_EQ(sp.second, "make");
}

TEST(CompressedPair, StructuredBindings)
{
	compressed_pair<int, char> p(9, 'z');
	auto & [first, second] = p;
	EXPECT_EQ(first, 9);
	EXPECT_EQ(second, 'z');

	first = 11;
	EXPECT_EQ(p.first(), 11);
}
