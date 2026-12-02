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

#include <azoth/export/module_abi.h>
#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>

extern "C"
{
	std::uint32_t az_abi_c_host_api_size(void);
	std::uint32_t az_abi_c_module_api_size(void);
	std::uint32_t az_abi_c_component_desc_size(void);
	std::uint32_t az_abi_c_system_desc_size(void);
	std::uint32_t az_abi_c_cvar_desc_size(void);
	std::uint32_t az_abi_c_system_side_offset(void);
	std::uint32_t az_abi_c_host_build_id_offset(void);
}

namespace
{
	TEST(ModuleAbi, VersionIsOne)
	{
		EXPECT_EQ(AZOTH_MODULE_ABI_VERSION, 1);
	}

	TEST(ModuleAbi, CAndCxxAgreeOnLayout)
	{
		EXPECT_EQ(az_abi_c_host_api_size(), sizeof(az_host_api));
		EXPECT_EQ(az_abi_c_module_api_size(), sizeof(az_module_api));
		EXPECT_EQ(az_abi_c_component_desc_size(), sizeof(az_component_desc));
		EXPECT_EQ(az_abi_c_system_desc_size(), sizeof(az_system_desc));
		EXPECT_EQ(az_abi_c_cvar_desc_size(), sizeof(az_cvar_desc));
		EXPECT_EQ(az_abi_c_system_side_offset(), offsetof(az_system_desc, side));
		EXPECT_EQ(az_abi_c_host_build_id_offset(), offsetof(az_host_api, buildId));
	}

	TEST(ModuleAbi, DescsLeadWithStructSize)
	{
		EXPECT_EQ(offsetof(az_component_desc, structSize), 0u);
		EXPECT_EQ(offsetof(az_system_desc, structSize), 0u);
		EXPECT_EQ(offsetof(az_cvar_desc, structSize), 0u);
	}

	TEST(ModuleAbi, SideSeamCarriesThreeSides)
	{
		EXPECT_EQ(AZ_SIDE_SHARED, 0);
		EXPECT_NE(AZ_SIDE_SERVER, AZ_SIDE_CLIENT);
		EXPECT_NE(AZ_SIDE_SERVER, AZ_SIDE_SHARED);
	}

	TEST(ModuleAbi, DescsAreTriviallyCopyable)
	{
		static_assert(std::is_trivially_copyable_v<az_component_desc>);
		static_assert(std::is_trivially_copyable_v<az_system_desc>);
		static_assert(std::is_trivially_copyable_v<az_cvar_desc>);
		static_assert(std::is_trivially_copyable_v<az_host_api>);
		static_assert(std::is_trivially_copyable_v<az_module_api>);
		SUCCEED();
	}
} // namespace
