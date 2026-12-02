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
#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/variant.hpp"

#include <gtest/gtest.h>

#include <concepts>
#include <cstddef>
#include <cstdlib>
#include <expected>
#include <functional>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

using namespace azo;

namespace
{

	// Distinct standard-layout tag types for variants with many alternatives.
	template <int N>
	struct tag
	{
		int value								   = N;
		friend constexpr bool operator==(tag, tag) = default;
	};

	template <std::size_t... Is>
	auto make_big(std::index_sequence<Is...>) -> variant<tag<static_cast<int>(Is)>...>;

	// Exercises the tree union with the default threshold.
	using big = decltype(make_big(std::make_index_sequence<50>{}));

	// Two 17-alternative variants give 289 states and select function-pointer-table visitation.
	using med = decltype(make_big(std::make_index_sequence<17>{}));

	struct throw_on_construction
	{
		throw_on_construction(throw_on_construction const &)			 = default;
		throw_on_construction(throw_on_construction &&)					 = default;
		throw_on_construction & operator=(throw_on_construction const &) = default;
		throw_on_construction & operator=(throw_on_construction &&)		 = default;
		virtual ~throw_on_construction()								 = default;

		explicit throw_on_construction([[maybe_unused]] int argument)
		{
			throw std::runtime_error("alternative construction failed");
		}
	};

	template <std::size_t... Is>
	auto make_throwing(std::index_sequence<Is...>) -> variant<tag<static_cast<int>(Is)>..., throw_on_construction>;

	using throwing_med	 = decltype(make_throwing(std::make_index_sequence<16>{}));
	using throwing_small = decltype(make_throwing(std::make_index_sequence<1>{}));

	constexpr auto ExitIfVisited = [](const auto &...) -> int
	{
		std::_Exit(0);
	};

	struct standard_throw_on_construction
	{
		explicit standard_throw_on_construction([[maybe_unused]] int argument)
		{
			throw std::runtime_error("standard-layout alternative construction failed");
		}
	};

	template <std::size_t... Is>
	auto make_standard_throwing(std::index_sequence<Is...>) -> variant<tag<static_cast<int>(Is)>..., standard_throw_on_construction>;

	using throwing_recursive = decltype(make_standard_throwing(std::make_index_sequence<16>{}));
	using throwing_tree		 = decltype(make_standard_throwing(std::make_index_sequence<49>{}));

	static_assert(std::is_standard_layout_v<standard_throw_on_construction>);

	struct throw_on_copy
	{
		int value;

		explicit throw_on_copy(int v) : value(v) {}

		throw_on_copy(const throw_on_copy & other) : value(other.value)
		{
			throw std::runtime_error("alternative copy failed");
		}

		// NOLINTNEXTLINE(bugprone-unsafe-to-allow-exceptions): Exercises recovery after a throwing move.
		throw_on_copy(throw_on_copy && other) AZO_NOEXCEPT_COND(false) : value(other.value)
		{
			throw std::runtime_error("alternative move failed");
		}

		throw_on_copy & operator=(throw_on_copy const &) = default;
		throw_on_copy & operator=(throw_on_copy &&)		 = default;
		~throw_on_copy()								 = default;

		friend bool operator==(throw_on_copy const & lhs, throw_on_copy const & rhs)
		{
			return lhs.value == rhs.value;
		}

		friend bool operator<(throw_on_copy const & lhs, throw_on_copy const & rhs)
		{
			return lhs.value < rhs.value;
		}

		friend bool operator>(throw_on_copy const & lhs, throw_on_copy const & rhs)
		{
			return lhs.value > rhs.value;
		}

		friend bool operator<=(throw_on_copy const & lhs, throw_on_copy const & rhs)
		{
			return lhs.value <= rhs.value;
		}

		friend bool operator>=(throw_on_copy const & lhs, throw_on_copy const & rhs)
		{
			return lhs.value >= rhs.value;
		}
	};

	static_assert(std::is_standard_layout_v<throw_on_copy>);

	struct overloaded
	{
		int operator()(int v) const
		{
			return v;
		}

		int operator()(double v) const
		{
			return static_cast<int>(v) + 1000;
		}

		int operator()(std::string const & v) const
		{
			return static_cast<int>(v.size()) + 2000;
		}
	};

	struct throw_on_conversion
	{
		throw_on_conversion([[maybe_unused]] char const * source) // NOLINT(*-explicit-constructor, *-explicit-conversions)
		{
			throw std::runtime_error("alternative conversion failed");
		}
	};

	struct explicit_only
	{
		explicit explicit_only(int v) : value(v) {}

		int value;
	};

	struct direct_conversion_refused
	{
		direct_conversion_refused([[maybe_unused]] int const & v) {} // NOLINT(*-explicit-constructor, *-explicit-conversions)

		explicit direct_conversion_refused(int && v) = delete;
	};

	struct assignment_refused
	{
		assignment_refused([[maybe_unused]] int v) {} // NOLINT(*-explicit-constructor, *-explicit-conversions)

		assignment_refused & operator=(int v) = delete;
	};

	template <typename... Args>
	inline constexpr bool builds_in_place_like_std = std::is_constructible_v<variant<int, std::string, std::string>, Args...> ==
													 std::is_constructible_v<std::variant<int, std::string, std::string>, Args...>;

	template <typename V, std::size_t Idx, typename... Args>
	concept emplaceable = requires(V & v, Args &&... args) { v.template emplace<Idx>(AZO_FWD(args)...); };

	template <typename V, typename T, typename... Args>
	concept emplaceable_as = requires(V & v, Args &&... args) { v.template emplace<T>(AZO_FWD(args)...); };

	template <typename V, std::size_t Idx>
	concept list_emplaceable = requires(V & v) { v.template emplace<Idx>({ 'a', 'b' }); };

	template <typename V, typename T>
	concept list_emplaceable_as = requires(V & v) { v.template emplace<T>({ 'a', 'b' }); };

	// std::variant is the oracle for which sources convert.
	template <typename Source, typename... Ts>
	inline constexpr bool converts_like_std =
		std::is_constructible_v<variant<Ts...>, Source> == std::is_constructible_v<std::variant<Ts...>, Source> &&
		std::is_convertible_v<Source, variant<Ts...>> == std::is_convertible_v<Source, std::variant<Ts...>> &&
		std::is_assignable_v<variant<Ts...> &, Source> == std::is_assignable_v<std::variant<Ts...> &, Source> &&
		(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_constructible_v<variant<Ts...>, Source> == std::is_nothrow_constructible_v<std::variant<Ts...>, Source>) &&
		(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_assignable_v<variant<Ts...> &, Source> == std::is_nothrow_assignable_v<std::variant<Ts...> &, Source>);

	template <typename V, std::size_t Idx>
	void expect_direct_initialization()
	{
		V built{ std::in_place_index<Idx>, 3u, 7 };
		EXPECT_EQ(get<Idx>(built), std::vector<int>(3, 7));
		EXPECT_EQ(built.template emplace<Idx>(2u, 9), std::vector<int>(2, 9));
		EXPECT_EQ(built.template emplace<Idx>({ 2, 9 }), (std::vector<int>{ 2, 9 }));
	}

	template <std::size_t Position, typename Other, std::size_t... Is>
	auto make_around_vector(std::index_sequence<Is...>) -> variant<
		std::conditional_t<Is == Position, std::vector<int>, std::conditional_t<Is == (Position == 0 ? 1 : 0), Other, tag<static_cast<int>(Is)>>>...>;

	template <typename Other, std::size_t Count, std::size_t... Positions>
	void expect_direct_initialization_at()
	{
		(expect_direct_initialization<decltype(make_around_vector<Positions, Other>(std::make_index_sequence<Count>{})), Positions>(), ...);
	}

} // namespace

static_assert(converts_like_std<int, int, std::string>);
static_assert(converts_like_std<char const *, int, std::string>);
static_assert(converts_like_std<char const *, bool, std::string>);
static_assert(converts_like_std<char const *, std::string, std::string>);
static_assert(converts_like_std<std::string &, int, std::string>);
static_assert(converts_like_std<std::string const &, int, std::string>);
static_assert(converts_like_std<std::string_view, int, std::string>);
static_assert(converts_like_std<double, int, float>);
static_assert(converts_like_std<double, int, double>);
static_assert(converts_like_std<int, explicit_only>);
static_assert(converts_like_std<explicit_only, int, explicit_only>);
static_assert(converts_like_std<int, int const>);
static_assert(converts_like_std<std::unique_ptr<int>, int, std::unique_ptr<int>>);
static_assert(converts_like_std<std::unique_ptr<int> &, int, std::unique_ptr<int>>);
static_assert(converts_like_std<char const *, int, throw_on_conversion>);
static_assert(converts_like_std<int, direct_conversion_refused>);
static_assert(converts_like_std<int, assignment_refused>);
static_assert(builds_in_place_like_std<std::in_place_index_t<0>, char const *>);
static_assert(builds_in_place_like_std<std::in_place_index_t<1>, char const *>);
static_assert(builds_in_place_like_std<std::in_place_index_t<3>, char const *>);
static_assert(builds_in_place_like_std<std::in_place_index_t<0>, std::initializer_list<char>>);
static_assert(builds_in_place_like_std<std::in_place_index_t<1>, std::initializer_list<char>, std::allocator<char>>);
static_assert(builds_in_place_like_std<std::in_place_index_t<0>, std::initializer_list<char>, std::allocator<char>>);
static_assert(builds_in_place_like_std<std::in_place_type_t<int>, int>);
static_assert(builds_in_place_like_std<std::in_place_type_t<int>, char const *>);
static_assert(builds_in_place_like_std<std::in_place_type_t<int>, std::initializer_list<char>>);
static_assert(builds_in_place_like_std<std::in_place_type_t<std::string>, char const *>);
static_assert(builds_in_place_like_std<std::in_place_type_t<std::string>, std::initializer_list<char>>);
static_assert(builds_in_place_like_std<std::in_place_type_t<double>, double>);
static_assert(emplaceable<variant<int, std::string>, 1, char const *>);
static_assert(!emplaceable<variant<int, std::string>, 0, char const *>);
static_assert(emplaceable_as<variant<int, std::string>, std::string, char const *>);
static_assert(!emplaceable_as<variant<int, std::string>, int, char const *>);
static_assert(list_emplaceable<variant<int, std::string>, 1>);
static_assert(!list_emplaceable<variant<int, std::string>, 0>);
static_assert(list_emplaceable_as<variant<int, std::string>, std::string>);
static_assert(!list_emplaceable_as<variant<int, std::string>, int>);
static_assert(std::is_convertible_v<char const *, variant<int, std::string>>);
static_assert(std::is_assignable_v<variant<int, std::string> &, char const *>);
static_assert(!std::is_constructible_v<variant<std::string, std::string>, char const *>);
static_assert(std::same_as<decltype(std::declval<variant<int, std::string> &>().emplace<0>(1)), int &>);
static_assert(std::same_as<decltype(std::declval<variant<int, std::string> &>().emplace<std::string>("a")), std::string &>);
static_assert(std::same_as<decltype(std::declval<variant<int, int const> &>().emplace<1>(1)), int const &>);

static_assert(variant_size_v<variant<int, double, std::string>> == 3);
static_assert(std::is_same_v<variant_alternative_t<0, variant<int, double>>, int>);
static_assert(std::is_same_v<variant_alternative_t<1, variant<int, double>>, double>);
static_assert(std::is_swappable_v<variant<int, std::string>>);
static_assert(std::is_swappable_v<variant<std::unique_ptr<int>>>);
static_assert(!std::is_swappable_v<variant<int const>>);
static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_assignable_v<variant<int, std::string>>);
static_assert(!std::is_nothrow_move_assignable_v<variant<int, throw_on_copy>>);

TEST(Variant, DefaultConstructsFirstAlternative)
{
	variant<int, std::string> v;
	EXPECT_EQ(v.index(), 0u);
	EXPECT_TRUE(holds_alternative<int>(v));
	EXPECT_EQ(get<int>(v), 0);
}

TEST(Variant, InPlaceIndexAndType)
{
	variant<int, double, std::string> byIndex{ std::in_place_index<1>, 2.5 };
	EXPECT_EQ(byIndex.index(), 1u);
	EXPECT_DOUBLE_EQ(get<1>(byIndex), 2.5);

	variant<int, double, std::string> byType{ std::in_place_type<std::string>, "hello" };
	EXPECT_EQ(byType.index(), 2u);
	EXPECT_EQ(get<std::string>(byType), "hello");
}

TEST(Variant, ConvertingConstructionSelectsBestAlternative)
{
	variant<int, std::string> v{ std::string("abc") };
	EXPECT_EQ(v.index(), 1u);
	EXPECT_EQ(get<std::string>(v), "abc");
}

TEST(VariantDeathTest, GetTrapsOnWrongAlternative)
{
	variant<int, std::string> v{ std::in_place_index<0>, 7 };
	EXPECT_EQ(get<0>(v), 7);
	EXPECT_DEATH(get<1>(v), "wrong index for variant");
	EXPECT_DEATH(get<std::string>(v), "wrong index for variant");
}

TEST(Variant, GetIfMatchesActiveAlternative)
{
	variant<int, std::string> v{ std::in_place_index<0>, -5 };
	ASSERT_NE(get_if<int>(&v), nullptr);
	EXPECT_EQ(*get_if<int>(&v), -5);
	EXPECT_EQ(get_if<std::string>(&v), nullptr);
	EXPECT_EQ(get_if<0>(static_cast<variant<int, std::string> *>(nullptr)), nullptr);
}

TEST(Variant, EmplaceReplacesAlternative)
{
	variant<int, std::string> v;
	v.emplace<std::string>("replaced");
	EXPECT_EQ(v.index(), 1u);
	EXPECT_EQ(get<std::string>(v), "replaced");

	v.emplace<0>(99);
	EXPECT_EQ(get<int>(v), 99);
}

TEST(Variant, EmplaceReturnsTheAlternative)
{
	variant<int, std::string> v;
	EXPECT_EQ(&v.emplace<std::string>("text"), get_if<std::string>(&v));
	EXPECT_EQ(&v.emplace<0>(4), get_if<int>(&v));
	EXPECT_EQ(v.emplace<std::string>({ 'a', 'b' }), "ab");
}

TEST(Variant, ConvertsImplicitly)
{
	variant<int, std::string> const text = "abc";
	EXPECT_EQ(get<std::string>(text), "abc");

	auto const build = [](bool fails) -> std::expected<variant<int, std::string>, int>
	{
		if (fails)
		{
			return std::unexpected(1);
		}

		return std::string("built");
	};
	EXPECT_EQ(get<std::string>(build(false).value()), "built");
	EXPECT_EQ(build(true).error(), 1);

	variant<int, std::unique_ptr<int>> const owner = std::make_unique<int>(5);
	EXPECT_EQ(*get<1>(owner), 5);
}

TEST(Variant, ConvertingAssignmentSelectsTheAlternative)
{
	variant<int, std::string> v;
	v = "abc";
	ASSERT_TRUE(holds_alternative<std::string>(v));
	get<std::string>(v).reserve(100);
	char const * const buffer = get<std::string>(v).data();
	v						  = "def";
	EXPECT_EQ(get<std::string>(v), "def");
	EXPECT_EQ(get<std::string>(v).data(), buffer);
	v = 7;
	EXPECT_EQ(get<int>(v), 7);

	variant<int, std::unique_ptr<int>> owner;
	owner = std::make_unique<int>(5);
	EXPECT_EQ(*get<1>(owner), 5);
}

TEST(Variant, ThrowingConversionKeepsTheCurrentValue)
{
	variant<int, throw_on_conversion> v = 7;
	EXPECT_THROW(v = "abc", std::runtime_error);
	ASSERT_TRUE(holds_alternative<int>(v));
	EXPECT_EQ(get<int>(v), 7);
}

TEST(Variant, AlternativesAreNotListInitialized)
{
	// A polymorphic alternative selects the storage with a separate index.
	expect_direct_initialization_at<throw_on_construction, 2, 0, 1>();
	expect_direct_initialization_at<throw_on_construction, 3, 0, 1, 2>();
	expect_direct_initialization_at<throw_on_construction, 5, 0, 1, 2, 3, 4>();
	expect_direct_initialization_at<throw_on_construction, 50, 0, 1, 49>();
	expect_direct_initialization_at<throw_on_construction, 51, 0, 1, 50>();
	expect_direct_initialization_at<tag<-1>, 2, 0, 1>();
	expect_direct_initialization_at<tag<-1>, 50, 0, 1, 49>();
	expect_direct_initialization_at<tag<-1>, 51, 0, 1, 50>();
}

TEST(Variant, CopyAndMovePreserveValue)
{
	variant<int, std::string> original{ std::in_place_type<std::string>, "payload" };

	variant<int, std::string> copy = original;
	EXPECT_EQ(get<std::string>(copy), "payload");
	EXPECT_EQ(get<std::string>(original), "payload");

	variant<int, std::string> moved = std::move(original);
	EXPECT_EQ(get<std::string>(moved), "payload");
}

TEST(Variant, SingleVisit)
{
	variant<int, double, std::string> v{ std::in_place_type<double>, 3.0 };
	EXPECT_EQ(visit(overloaded{}, v), 1003);

	v.emplace<std::string>("four");
	EXPECT_EQ(visit(overloaded{}, v), 2004);
}

TEST(Variant, MultiVisit)
{
	variant<int, double> a{ std::in_place_index<0>, 2 };
	variant<int, double> b{ std::in_place_index<1>, 4.0 };
	auto sum = visit(
		[](auto x, auto y)
		{
			return static_cast<double>(x) + static_cast<double>(y);
		},
		a,
		b);
	EXPECT_DOUBLE_EQ(sum, 6.0);
}

TEST(Variant, MemberVisit)
{
	variant<int, double, std::string> v{ std::in_place_index<0>, 5 };
	EXPECT_EQ(v.visit(overloaded{}), 5);
}

TEST(Variant, Comparisons)
{
	variant<int, std::string> a{ std::in_place_index<0>, 1 };
	variant<int, std::string> b{ std::in_place_index<0>, 2 };
	variant<int, std::string> c{ std::in_place_index<1>, std::string("x") };

	EXPECT_TRUE(a == a);
	EXPECT_TRUE(a != b);
	EXPECT_TRUE(a < b);
	EXPECT_TRUE(b < c); // lower index compares less
	EXPECT_TRUE((a <=> b) < 0);
	EXPECT_TRUE((a <=> a) == 0);
}

TEST(Variant, ValuelessComparisonsMatchStandard)
{
	auto compare = []<template <typename...> class VariantType>
	{
		VariantType<int, throw_on_copy> source{ std::in_place_index<1>, 7 };
		VariantType<int, throw_on_copy> empty{ std::in_place_index<0>, 0 };
		VariantType<int, throw_on_copy> occupied{ std::in_place_index<0>, 3 };
		EXPECT_THROW(empty = source, std::runtime_error);
		EXPECT_TRUE(empty.valueless_by_exception());
		return azo::array{ empty <= empty, empty <= occupied, occupied <= empty, empty >= empty, empty >= occupied, occupied >= empty };
	};
	EXPECT_EQ(compare.template operator()<azo::variant>(), compare.template operator()<std::variant>());
}

TEST(Variant, VisitPreservesLvalueReference)
{
	variant<int> value{ 7 };
	int & reference = azo::visit(
		[](int & number) -> int &
		{
			return number;
		},
		value);
	reference = 13;
	EXPECT_EQ(get<0>(value), 13);
}

TEST(Variant, VisitResultUsesArgumentQualifiers)
{
	struct reference_visitor
	{
		int & operator()(int & number) const
		{
			return number;
		}

		int const & operator()(int const & number) const
		{
			return number;
		}

		int && operator()(int && number) const
		{
			return std::move(number);
		}

		int const && operator()(int const && number) const
		{
			return std::move(number);
		}
	};

	using value = variant<int>;
	static_assert(std::same_as<decltype(azo::visit(reference_visitor{}, std::declval<value &>())), int &>);
	static_assert(std::same_as<decltype(azo::visit(reference_visitor{}, std::declval<value const &>())), int const &>);
	static_assert(std::same_as<decltype(azo::visit(reference_visitor{}, std::declval<value &&>())), int &&>);
	static_assert(std::same_as<decltype(azo::visit(reference_visitor{}, std::declval<value const &&>())), int const &&>);
}

TEST(Variant, ExplicitVisitConvertsEmptyPackResult)
{
	auto visitor = []
	{
		return 7;
	};
	static_assert(std::same_as<decltype(azo::visit<long>(visitor)), long>);
	static_assert(std::same_as<decltype(azo::visit<void>(visitor)), void>);
	EXPECT_EQ(azo::visit<long>(visitor), 7L);
}

TEST(Variant, CopyAssignmentKeepsMatchingAlternativeAlive)
{
	variant<int, throw_on_copy> source{ std::in_place_index<1>, 7 };
	variant<int, throw_on_copy> destination{ std::in_place_index<1>, 3 };
	EXPECT_NO_THROW(destination = source);
	ASSERT_EQ(destination.index(), 1U);
	EXPECT_EQ(get<1>(destination).value, 7);
}

TEST(Variant, CopiesAlternativeWithTrivialDestructor)
{
	struct copyable
	{
		int value;
		int * copies;

		explicit copyable(int value, int & copies) : value(value), copies(std::addressof(copies)) {}

		copyable(copyable const & other) AZO_NOEXCEPT : value(other.value), copies(other.copies)
		{
			++*copies;
		}

		copyable(copyable &&)				   = default;
		copyable & operator=(copyable const &) = default;
		copyable & operator=(copyable &&)	   = default;
		~copyable()							   = default;
	};

	static_assert(std::is_trivially_destructible_v<copyable>);
	static_assert(std::is_copy_constructible_v<variant<int, copyable>>);
	int copies = 0;
	variant<int, copyable> original{ std::in_place_index<1>, 17, copies };
	variant<int, copyable> copy = original;
	EXPECT_EQ(get<1>(copy).value, 17);
	EXPECT_EQ(copies, 1);
}

TEST(Variant, FailedCopyPreservesDestinationWhenMoveCannotThrow)
{
	struct copy_failure
	{
		int value;

		explicit copy_failure(int value) : value(value) {}

		copy_failure(copy_failure const & other) : value(other.value)
		{
			throw std::runtime_error("copy failed before replacement");
		}

		copy_failure(copy_failure &&) AZO_NOEXCEPT			   = default;
		copy_failure & operator=(copy_failure const &)	   = default;
		copy_failure & operator=(copy_failure &&) AZO_NOEXCEPT = default;
		~copy_failure()									   = default;
	};

	variant<int, copy_failure> source{ std::in_place_index<1>, 7 };
	variant<int, copy_failure> destination{ std::in_place_index<0>, 91 };
	EXPECT_THROW(destination = source, std::runtime_error);
	ASSERT_EQ(destination.index(), 0U);
	EXPECT_EQ(get<0>(destination), 91);
}

TEST(Variant, MixedRadixKeysRoundTrip)
{
	for (std::size_t first = 0; first < 2; ++first)
	{
		for (std::size_t second = 0; second < 3; ++second)
		{
			for (std::size_t third = 0; third < 5; ++third)
			{
				detail_variant::key<2, 3, 5> key(first, second, third);
				EXPECT_EQ(static_cast<std::size_t>(key), first + (2 * second) + (6 * third));
				detail_variant::key<2, 3, 5> decoded(static_cast<std::size_t>(key));
				EXPECT_EQ(decoded.at(0), first);
				EXPECT_EQ(decoded.at(1), second);
				EXPECT_EQ(decoded.at(2), third);
			}
		}
	}

	constexpr detail_variant::key<2, 3, 5> key(1U, 2U, 4U);
	static_assert(static_cast<std::size_t>(key) == 29U);
	static_assert(detail_variant::key<2, 3, 5>(29U).at(2) == 4U);
}

TEST(Variant, WideTagRetainsIndexThroughReconstruction)
{
	using wide = decltype(make_big(std::make_index_sequence<260>{}));
	static_assert(sizeof(wide::alternatives::index_type) > 1);
	wide value{ std::in_place_index<259> };
	EXPECT_EQ(value.index(), 259U);
	EXPECT_EQ(get<259>(value).value, 259);

	value.emplace<0>();
	EXPECT_EQ(value.index(), 0U);

	value.emplace<258>();
	EXPECT_EQ(value.index(), 258U);
}

TEST(Variant, SwitchAndTableVisitAllIndexPairs)
{
	auto makeAlternatives = []<typename V, std::size_t... Idx>(std::index_sequence<Idx...>)
	{
		return azo::array{ V{ std::in_place_index<Idx> }... };
	};
	auto medium = makeAlternatives.template operator()<med>(std::make_index_sequence<17>{});
	for (auto const & first : medium)
	{
		for (auto const & second : medium)
		{
			auto const & reference = azo::visit(
				[](auto const & lhs, auto const &) -> int const &
				{
					return lhs.value;
				},
				first,
				second);
			EXPECT_EQ(std::addressof(reference),
				std::addressof(azo::visit(
					[](auto const & alternative) -> int const &
					{
						return alternative.value;
					},
					first)));
			EXPECT_EQ(azo::visit(
						  [](auto lhs, auto rhs)
						  {
							  return (lhs.value * 17) + rhs.value;
						  },
						  first,
						  second),
				(first.index() * 17) + second.index());
		}
	}

	auto big   = makeAlternatives.template operator()<::big>(std::make_index_sequence<50>{});
	auto small = makeAlternatives.template operator()<variant<tag<0>, tag<1>>>(std::make_index_sequence<2>{});
	for (auto const & first : big)
	{
		for (auto const & second : small)
		{
			EXPECT_EQ(azo::visit(
						  [](auto lhs, auto rhs)
						  {
							  return (lhs.value * 2) + rhs.value;
						  },
						  first,
						  second),
				(first.index() * 2) + second.index());
		}
	}
	static_assert(
		[]<std::size_t... Idx>(std::index_sequence<Idx...>)
		{
			return ((::big{ std::in_place_index<Idx> }.index() == Idx) && ...);
		}(std::make_index_sequence<50>{}));
}

TEST(Variant, DestroysEachConstructedAlternativeAndVisitResult)
{
	struct lifetime_counter
	{
		int * live;

		explicit lifetime_counter(int & live) : live(std::addressof(live))
		{
			++*this->live;
		}

		lifetime_counter(lifetime_counter const & other) : live(other.live)
		{
			++*live;
		}

		lifetime_counter(lifetime_counter && other) AZO_NOEXCEPT : live(other.live)
		{
			++*live;
		}

		lifetime_counter & operator=(lifetime_counter const &) = default;
		lifetime_counter & operator=(lifetime_counter &&)	   = default;

		~lifetime_counter()
		{
			--*live;
		}
	};

	int live	= 0;
	auto verify = [&live]<typename Tracked>
	{
		{
			Tracked original{ std::in_place_index<1>, live };
			Tracked copy = original;
			EXPECT_EQ(live, 2);

			copy.template emplace<0>(17);
			EXPECT_EQ(live, 1);

			original.template emplace<1>(live);
			EXPECT_EQ(live, 1);

			copy = std::move(original);
			EXPECT_EQ(live, 2);
			{
				variant<int> number{ 5 };
				auto returned = azo::visit(
					[&live]([[maybe_unused]] int value)
					{
						return lifetime_counter{ live };
					},
					number);
				EXPECT_EQ(live, 3);
			}

			EXPECT_EQ(live, 2);
		}

		EXPECT_EQ(live, 0);
	};
	verify.template operator()<variant<int, lifetime_counter>>();
	using separate = detail_variant::
		variant<detail_variant::storage_wrapper<detail_variant::union_generator, detail_variant::storage>::template type, int, lifetime_counter>;
	verify.template operator()<separate>();
	using owned = variant<int, std::string>;
	static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || noexcept(std::declval<owned &>() = std::declval<owned &&>()));
	using throwing = variant<int, throw_on_copy>;
	static_assert(!noexcept(std::declval<throwing &>() = std::declval<throwing &&>()));
}

TEST(Variant, TransfersDuplicateAlternativesByIndex)
{
	variant<std::string, std::string> source{ std::in_place_index<1>, "second" };
	variant<std::string, std::string> copy = source;
	EXPECT_EQ(copy.index(), 1U);
	EXPECT_EQ(get<1>(copy), "second");
	variant<std::string, std::string> destination{ std::in_place_index<0>, "first" };
	destination = std::move(copy);
	EXPECT_EQ(destination.index(), 1U);
	EXPECT_EQ(get<1>(destination), "second");
}

TEST(Variant, VisitsOwnedAndImmovableResults)
{
	variant<int, double> number{ std::in_place_index<1>, 23.0 };
	auto owner = azo::visit(
		[](auto value)
		{
			return std::make_unique<int>(static_cast<int>(value));
		},
		number);
	EXPECT_EQ(*owner, 23);

	struct immovable
	{
		int value;

		explicit immovable(int value) : value(value) {}

		immovable(immovable const &)			 = delete;
		immovable(immovable &&)					 = delete;
		immovable & operator=(immovable const &) = delete;
		immovable & operator=(immovable &&)		 = delete;
		~immovable()							 = default;
	};

	auto object = azo::visit(
		[](auto value)
		{
			return immovable{ static_cast<int>(value) };
		},
		number);
	EXPECT_EQ(object.value, 23);
}

TEST(Variant, ExplicitVisitConvertsSmallAndTableResults)
{
	variant<int, double> number{ std::in_place_index<1>, 11.0 };
	auto value = [](auto const & alternative)
	{
		return static_cast<int>(alternative);
	};
	static_assert(std::same_as<decltype(azo::visit<long>(value, number)), long>);
	EXPECT_EQ(azo::visit<long>(value, number), 11L);
	int calls	 = 0;
	auto counted = [&calls](auto const &...)
	{
		return ++calls;
	};
	azo::visit<void>(counted, number);
	EXPECT_EQ(calls, 1);
	med first{ std::in_place_index<3> };
	med second{ std::in_place_index<9> };
	auto multiply = [](auto const & lhs, auto const & rhs)
	{
		return lhs.value * rhs.value;
	};
	static_assert(std::same_as<decltype(azo::visit<long>(multiply, first, second)), long>);
	EXPECT_EQ(azo::visit<long>(multiply, first, second), 27L);
	azo::visit<void>(counted, first, second);
	EXPECT_EQ(calls, 2);
}

TEST(Variant, VisitInvokesMemberPointer)
{
	variant<tag<7>> tagged;
	int & member = azo::visit(&tag<7>::value, tagged);
	member		 = 19;
	EXPECT_EQ(get<0>(tagged).value, 19);
}

TEST(Variant, Hashing)
{
	using v = variant<int, std::string>;
	v a{ std::in_place_index<0>, 5 };
	v b{ std::in_place_index<0>, 5 };
	v c{ std::in_place_index<0>, 6 };

	std::hash<v> hasher;
	EXPECT_EQ(hasher(a), hasher(b));
	EXPECT_NE(hasher(a), hasher(c));

	std::hash<monostate> mono;
	EXPECT_EQ(mono(monostate{}), mono(monostate{}));
}

TEST(Variant, SwapSameAlternative)
{
	variant<int, std::string> a{ std::in_place_index<0>, 1 };
	variant<int, std::string> b{ std::in_place_index<0>, 2 };
	a.swap(b);
	EXPECT_EQ(get<int>(a), 2);
	EXPECT_EQ(get<int>(b), 1);
}

TEST(Variant, SwapDifferentAlternative)
{
	variant<int, std::string> a{ std::in_place_index<0>, 7 };
	variant<int, std::string> b{ std::in_place_type<std::string>, "seven" };

	swap(a, b);
	EXPECT_EQ(a.index(), 1u);
	EXPECT_EQ(get<std::string>(a), "seven");
	EXPECT_EQ(b.index(), 0u);
	EXPECT_EQ(get<int>(b), 7);
}

TEST(Variant, TreeUnionManyAlternatives)
{
	big v;
	EXPECT_EQ(v.index(), 0u);
	EXPECT_EQ(get<0>(v).value, 0);

	v.emplace<49>();
	EXPECT_EQ(v.index(), 49u);
	EXPECT_EQ(get<49>(v).value, 49);

	auto value = visit(
		[](auto tag)
		{
			return tag.value;
		},
		v);
	EXPECT_EQ(value, 49);
}

TEST(Variant, FunctionPointerVisitationStrategy)
{
	med a{ std::in_place_index<3> };
	med b{ std::in_place_index<9> };
	// 17 * 17 = 289 states exceed the 256 switch cap and select the function-pointer table.
	auto product = visit(
		[](auto lhs, auto rhs)
		{
			return lhs.value * rhs.value;
		},
		a,
		b);
	EXPECT_EQ(product, 27);
}

TEST(Variant, RecursiveStorageRecoversAfterThrowingEmplace)
{
	throwing_recursive invalid{ std::in_place_index<0> };
	EXPECT_THROW(invalid.emplace<16>(0), std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());
	EXPECT_EQ(invalid.index(), variant_npos);

	invalid.emplace<0>();
	EXPECT_EQ(invalid.index(), 0u);
	EXPECT_EQ(get<0>(invalid).value, 0);
}

TEST(Variant, TreeStorageRecoversAfterThrowingEmplace)
{
	throwing_tree invalid{ std::in_place_index<0> };
	EXPECT_THROW(invalid.emplace<49>(0), std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());
	EXPECT_EQ(invalid.index(), variant_npos);

	invalid.emplace<0>();
	EXPECT_EQ(invalid.index(), 0u);
	EXPECT_EQ(get<0>(invalid).value, 0);
}

TEST(Variant, StorageRecoversAfterThrowingCopyAssignment)
{
	variant<tag<0>, throw_on_copy> original{ std::in_place_index<1>, 7 };
	variant<tag<0>, throw_on_copy> invalid{ std::in_place_index<0> };
	EXPECT_THROW(invalid = original, std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());
	EXPECT_EQ(invalid.index(), variant_npos);
	EXPECT_EQ(original.index(), 1u);
	EXPECT_EQ(get<1>(original).value, 7);

	invalid.emplace<0>();
	EXPECT_EQ(invalid.index(), 0u);
}

TEST(Variant, StorageRecoversAfterThrowingMoveAssignment)
{
	variant<tag<0>, throw_on_copy> original{ std::in_place_index<1>, 7 };
	variant<tag<0>, throw_on_copy> invalid{ std::in_place_index<0> };
	EXPECT_THROW(invalid = std::move(original), std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());
	EXPECT_EQ(invalid.index(), variant_npos);
	// NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move): A failed move preserves the source's active index.
	EXPECT_EQ(original.index(), 1u);
	EXPECT_EQ(get<1>(original).value, 7);

	invalid.emplace<0>();
	EXPECT_EQ(invalid.index(), 0u);
}

TEST(Variant, FunctionPointerVisitRejectsValuelessFirstArgument)
{
	throwing_med invalid{ std::in_place_index<0> };
	med valid{ std::in_place_index<1> };
	EXPECT_THROW(invalid.emplace<16>(0), std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());
	ASSERT_EQ(invalid.index(), variant_npos);

	EXPECT_DEATH(azo::visit(ExitIfVisited, invalid, valid), "variant is valueless");
}

TEST(Variant, FunctionPointerVisitRejectsValuelessSecondArgument)
{
	med valid{ std::in_place_index<16> };
	throwing_med invalid{ std::in_place_index<0> };
	EXPECT_THROW(invalid.emplace<16>(0), std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());
	ASSERT_EQ(invalid.index(), variant_npos);

	EXPECT_DEATH(azo::visit<int>(ExitIfVisited, valid, invalid), "variant is valueless");
}

TEST(Variant, SmallVisitRejectsValuelessFirstArgument)
{
	throwing_small invalid{ std::in_place_index<0> };
	variant<tag<0>, tag<1>> valid{ std::in_place_index<1> };
	EXPECT_THROW(invalid.emplace<1>(0), std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());

	EXPECT_DEATH(azo::visit(ExitIfVisited, invalid, valid), "variant is valueless");
}

TEST(Variant, SmallVisitRejectsValuelessSecondArgument)
{
	variant<tag<0>, tag<1>> valid{ std::in_place_index<1> };
	throwing_small invalid{ std::in_place_index<0> };
	EXPECT_THROW(invalid.emplace<1>(0), std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());

	EXPECT_DEATH(azo::visit<int>(ExitIfVisited, valid, invalid), "variant is valueless");
}

TEST(Variant, MemberVisitRejectsValuelessArgument)
{
	throwing_small invalid{ std::in_place_index<0> };
	EXPECT_THROW(invalid.emplace<1>(0), std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());

	EXPECT_DEATH(invalid.visit(ExitIfVisited), "variant is valueless");
}

TEST(Variant, TableStrategyRejectsInvalidIndex)
{
	throwing_med invalid{ std::in_place_index<0> };
	EXPECT_THROW(invalid.emplace<16>(0), std::runtime_error);
	ASSERT_TRUE(invalid.valueless_by_exception());

	EXPECT_DEATH(detail_variant::visit_strategy<-1>::visit<int>(ExitIfVisited, invalid), "wrong index for variant");
}

// Tests tag recovery in constant evaluation (inverted storage when supported).
constexpr variant<int, double, char> Const{ std::in_place_index<1>, 4.5 };
static_assert(Const.index() == 1);
static_assert(get<1>(Const) == 4.5);
static_assert(holds_alternative<double>(Const));

TEST(Variant, ConstexprAccess)
{
	static_assert(Const.index() == 1);
	EXPECT_DOUBLE_EQ(get<double>(Const), 4.5);
}
