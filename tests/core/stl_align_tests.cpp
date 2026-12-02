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

#include "azoth/core/stl/bits.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>

namespace
{
	constexpr std::size_t Max = std::numeric_limits<std::size_t>::max();

	static_assert(azo::align_up(std::size_t{ 0 }, 16) == 0);
	static_assert(azo::align_up(std::size_t{ 1 }, 16) == 16);
	static_assert(azo::align_up(std::size_t{ 16 }, 16) == 16);
	static_assert(azo::align_up(std::size_t{ 17 }, 16) == 32);
	static_assert(azo::align_up(std::size_t{ 5 }, 1) == 5);
	static_assert(azo::align_up(std::uint64_t{ 300 }, 256) == 512);
	static_assert(azo::align_up(Max, 16) == 0, "wraps on overflow");

	static_assert(azo::align_down(std::uintptr_t{ 0x1fff }, 0x1000) == 0x1000);
	static_assert(azo::align_down(std::uintptr_t{ 0x1000 }, 0x1000) == 0x1000);
	static_assert(azo::align_down(std::size_t{ 7 }, 1) == 7);

	static_assert(azo::round_up_to_multiple(std::size_t{ 10 }, 0) == 10, "zero multiple returns the value");
	static_assert(azo::round_up_to_multiple(std::size_t{ 10 }, 3) == 12);
	static_assert(azo::round_up_to_multiple(std::size_t{ 12 }, 3) == 12);
	static_assert(azo::round_up_to_multiple(std::size_t{ 0 }, 3) == 0);
	static_assert(azo::round_up_to_multiple(std::size_t{ 16385 }, 16384) == 32768);
	static_assert(azo::round_up_to_multiple(Max, 3) == Max, "Max is a multiple of 3");
	static_assert(azo::round_up_to_multiple(Max - 1, 4096) < Max - 1, "wraps on overflow");

	TEST(Align, PowerOfTwoMatchesMaskArithmeticAcrossAlignments)
	{
		for (unsigned shift = 0; shift < 64; ++shift)
		{
			const std::size_t alignment = std::size_t{ 1 } << shift;
			for (const std::size_t value : { std::size_t{ 0 }, std::size_t{ 1 }, alignment - 1, alignment, alignment + 1, Max - alignment, Max })
			{
				EXPECT_EQ(azo::align_up(value, alignment), (value + alignment - 1) & ~(alignment - 1)) << value << " " << alignment;
				EXPECT_EQ(azo::align_down(value, alignment), value & ~(alignment - 1)) << value << " " << alignment;
			}
		}
	}
} // namespace
