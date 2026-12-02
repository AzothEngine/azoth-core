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

#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/bit_vector.hpp"
#include "azoth/core/stl/cstring_view.hpp"
#include "azoth/core/stl/fixed_string.hpp"
#include "azoth/core/stl/inplace_vector.hpp"
#include "azoth/core/stl/small_vector.hpp"
#include "azoth/core/stl/string.hpp"
#include "azoth/core/stl/unchecked_access.hpp"
#include "azoth/core/stl/vector.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <deque>
#include <iterator>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
	template <typename C>
	concept runtime_access = requires(C && container) { azo::unchecked_access(static_cast<C &&>(container), std::size_t{ 0 }); };

	template <std::size_t Index, typename C>
	concept fixed_access = requires(C && container) { azo::unchecked_access<Index>(static_cast<C &&>(container)); };

	template <typename C>
	void expect_read_write(C & container)
	{
		using value							= std::remove_cvref_t<decltype(azo::unchecked_access(container, 0))>;
		azo::unchecked_access(container, 1) = value{ 7 };
		EXPECT_EQ(azo::unchecked_access(container, 1), value{ 7 });
		const C & view = container;
		static_assert(std::is_const_v<std::remove_reference_t<decltype(azo::unchecked_access(view, 1))>>);
		EXPECT_EQ(azo::unchecked_access(view, 1), value{ 7 });
	}
} // namespace

TEST(UncheckedAccess, StandardSequences)
{
	std::vector<int> vector{ 1, 2, 3 };
	expect_read_write(vector);

	std::array<int, 3> array{ 1, 2, 3 };
	expect_read_write(array);
	EXPECT_EQ(azo::unchecked_access<2>(array), 3);

	std::deque<int> deque{ 1, 2, 3 };
	expect_read_write(deque);

	std::string string				 = "abc";
	azo::unchecked_access(string, 1) = 'x';
	EXPECT_EQ(string, "axc");

	constexpr std::string_view view = "abc";
	static_assert(azo::unchecked_access(view, 2) == 'c');
}

TEST(UncheckedAccess, SpanUsesItsExtent)
{
	std::array<int, 3> storage{ 1, 2, 3 };
	std::span<int> dynamic(storage);
	azo::unchecked_access(dynamic, 0) = 9;
	EXPECT_EQ(storage[0], 9);

	std::span<int, 3> fixed(storage);
	azo::unchecked_access<1>(fixed) = 8;
	EXPECT_EQ(storage[1], 8);
	static_assert(fixed_access<2, std::span<int, 3> &>);
	static_assert(!fixed_access<3, std::span<int, 3> &>);
	static_assert(!fixed_access<0, std::span<int> &>);
}

TEST(UncheckedAccess, PointerAndCArray)
{
	int values[3]					 = { 1, 2, 3 };
	azo::unchecked_access(values, 2) = 6;
	EXPECT_EQ(values[2], 6);
	EXPECT_EQ(azo::unchecked_access<0>(values), 1);
	const int (&constValues)[3] = values;
	static_assert(std::is_same_v<decltype(azo::unchecked_access(constValues, 0)), const int &>);
	static_assert(std::is_same_v<decltype(azo::unchecked_access<1>(constValues)), const int &>);

	int * pointer					  = std::data(values);
	azo::unchecked_access(pointer, 1) = 5;
	EXPECT_EQ(values[1], 5);

	const int * constPointer = std::data(values);
	static_assert(std::is_same_v<decltype(azo::unchecked_access(constPointer, 0)), const int &>);
	static_assert(fixed_access<2, int (&)[3]>);
	static_assert(!fixed_access<3, int (&)[3]>);
}

TEST(UncheckedAccess, CoreContainers)
{
	azo::vector<int> vector{ 1, 2, 3 };
	expect_read_write(vector);

	azo::array<int, 3> array{ 1, 2, 3 };
	expect_read_write(array);
	EXPECT_EQ(azo::unchecked_access<0>(array), 1);
	static_assert(!fixed_access<3, azo::array<int, 3> &>);

	azo::small_vector<int, 4> small{ 1, 2, 3 };
	expect_read_write(small);

	azo::inplace_vector<int, 4> inplace{ 1, 2, 3 };
	expect_read_write(inplace);

	azo::string string("abc");
	azo::unchecked_access(string, 0) = 'z';
	EXPECT_EQ(azo::unchecked_access(string, 0), 'z');

	constexpr azo::basic_fixed_string<char, 3> fixed("abc");
	static_assert(azo::unchecked_access(fixed, 1) == 'b');

	const azo::c_string_view view("abc");
	EXPECT_EQ(azo::unchecked_access(view, 2), 'c');
}

TEST(UncheckedAccess, ProxyReferences)
{
	std::vector<bool> bits{ false, false, true };
	azo::unchecked_access(bits, 0) = true;
	EXPECT_TRUE(bits.at(0));
	EXPECT_TRUE(azo::unchecked_access(std::as_const(bits), 2));
}

TEST(UncheckedAccess, UncheckedAtHook)
{
	azo::bit_vector bits(70, false);
	bits.set(3).set(69);
	static_assert(std::is_same_v<decltype(azo::unchecked_access(bits, 0)), bool>);
	EXPECT_TRUE(azo::unchecked_access(bits, 3));
	EXPECT_TRUE(azo::unchecked_access(bits, 69));
	EXPECT_FALSE(azo::unchecked_access(bits, 4));
	EXPECT_FALSE(azo::unchecked_access(std::as_const(bits), 68));
}

TEST(UncheckedAccess, Constexpr)
{
	constexpr std::array<int, 3> array{ 4, 5, 6 };
	static_assert(azo::unchecked_access(array, 1) == 5);
	static_assert(azo::unchecked_access<2>(array) == 6);

	static_assert(
		[]
		{
			std::array<int, 2> values{};
			azo::unchecked_access(values, 1) = 3;
			return azo::unchecked_access<1>(values);
		}() == 3);
}

TEST(UncheckedAccess, Constraints)
{
	static_assert(runtime_access<std::vector<int> &>);
	static_assert(runtime_access<const std::vector<int> &>);
	static_assert(!runtime_access<std::map<std::size_t, int> &>);
	static_assert(runtime_access<azo::bit_vector &>);
	static_assert(runtime_access<const azo::bit_vector &>);
	static_assert(!fixed_access<0, std::vector<int> &>);
	static_assert(!fixed_access<4, std::array<int, 4> &>);
	static_assert(fixed_access<3, std::array<int, 4> &>);
}
