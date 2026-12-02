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

// Built with AZOTH_SIMD_VECTOR_EXTENSIONS=0 so shuffle takes the arm_neon.h intrinsic branch.

#include "azoth/core/math/simd/vec4f_simd.hpp"
#include "azoth/core/stl/array.hpp"

#include <gtest/gtest.h>


using namespace azo::math;

namespace
{
	alignas(16) constexpr azo::array<float, 4> A{ 0.0f, 1.0f, 2.0f, 3.0f };
	alignas(16) constexpr azo::array<float, 4> B{ 10.0f, 11.0f, 12.0f, 13.0f };

	template <int X, int Y, int Z, int W>
	void expect_shuffle_contract()
	{
		alignas(16) azo::array<float, 4> out{};
		store(out.data(), shuffle<X, Y, Z, W>(load(A.data()), load(B.data())));
		EXPECT_EQ(out[0], A[X]) << "shuffle<" << X << "," << Y << "," << Z << "," << W << "> lane 0";
		EXPECT_EQ(out[1], A[Y]) << "shuffle<" << X << "," << Y << "," << Z << "," << W << "> lane 1";
		EXPECT_EQ(out[2], B[Z]) << "shuffle<" << X << "," << Y << "," << Z << "," << W << "> lane 2";
		EXPECT_EQ(out[3], B[W]) << "shuffle<" << X << "," << Y << "," << Z << "," << W << "> lane 3";
	}
} // namespace

static_assert(!AZOTH_SIMD_VECTOR_EXTENSIONS);

TEST(MathNeonShuffleProbe, EveryMaskReturnsALanesThenBLanes)
{
	expect_shuffle_contract<0, 1, 0, 1>();
	expect_shuffle_contract<2, 3, 2, 3>();
	expect_shuffle_contract<0, 2, 0, 2>();
	expect_shuffle_contract<1, 3, 1, 3>();
	expect_shuffle_contract<0, 0, 2, 2>();
	expect_shuffle_contract<1, 1, 3, 3>();
	expect_shuffle_contract<0, 0, 1, 1>();
	expect_shuffle_contract<2, 2, 3, 3>();
	expect_shuffle_contract<3, 1, 3, 1>();
	expect_shuffle_contract<2, 0, 2, 0>();
	expect_shuffle_contract<3, 2, 3, 2>();
	expect_shuffle_contract<1, 0, 1, 0>();
	expect_shuffle_contract<3, 0, 1, 2>();
}
