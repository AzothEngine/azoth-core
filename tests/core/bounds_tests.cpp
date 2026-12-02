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
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/inplace_vector.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <span>
#include <utility>

using namespace azo;

namespace
{
	struct bounds_size
	{
		constexpr explicit bounds_size(std::size_t initial) : value(initial) {}

		bounds_size(const bounds_size &) = delete;

		friend constexpr bool operator>=(std::size_t index, const bounds_size & bound)
		{
			return index >= bound.value;
		}

		friend constexpr bool operator<(std::size_t index, const bounds_size & bound)
		{
			return index < bound.value;
		}

		std::size_t value;
	};

	struct reference_sized_values
	{
		constexpr const bounds_size & size() const AZO_NOEXCEPT
		{
			return bound;
		}

		constexpr int & operator[](std::size_t index) AZO_NOEXCEPT
		{
			return elements[index];
		}

		constexpr const int & operator[](std::size_t index) const AZO_NOEXCEPT
		{
			return elements[index];
		}

		bounds_size bound{ 2 };
		azo::array<int, 2> elements{ 4, 7 };
	};

	static_assert(
		[]
		{
			reference_sized_values values{};
			azo::at(values, 1) = 9;
			return azo::at(std::as_const(values), 0) == 4 && azo::at(std::as_const(values), 1) == 9;
		}());
} // namespace

TEST(Bounds, PreservesReferenceReturningSizeTypes)
{
	reference_sized_values values{};
	azo::at(values, 1) = 9;
	EXPECT_EQ(azo::at(std::as_const(values), 0), 4);
	EXPECT_EQ(azo::at(std::as_const(values), 1), 9);
}

TEST(BoundsDeath, CheckedAccessAbortsIfFailureHandlerReturns)
{
	azo::array values{ 4, 7 };
	EXPECT_DEATH(
		{
			azo::debug::set_failure_handler([](const azo::debug::assertion_info &) {});
			AZO_DISCARD(azo::at(values, values.size()));
		},
		"");
	EXPECT_DEATH(
		{
			azo::debug::set_failure_handler([](const azo::debug::assertion_info &) {});
			AZO_DISCARD(azo::span_at(std::span<int>{ values }, values.size()));
		},
		"");
}

// span_at must trap out-of-range indices in every build.
TEST(BoundsDeath, SpanAtTrapsOutOfRange)
{
	azo::array storage{ 1, 2, 3 };
	const std::span<int> values(storage);
	EXPECT_EQ(span_at(values, 2), 3);
	EXPECT_DEATH(AZO_DISCARD(span_at(values, 3)), "");
}

TEST(BoundsDeath, AtTrapsOutOfRange)
{
	azo::inplace_vector<int, 4> values{ 1, 2, 3 };
	at(values, 1) = 5;
	EXPECT_EQ(at(std::as_const(values), 1), 5);
	EXPECT_DEATH(AZO_DISCARD(at(values, 3)), "");

	int raw[2] = { 7, 8 }; // NOLINT(*-avoid-c-arrays): At must also cover built-in arrays.
	EXPECT_EQ(at(raw, 1), 8);
	EXPECT_DEATH(AZO_DISCARD(at(raw, 2)), "");
}
