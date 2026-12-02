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

#pragma once

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <cstdint>

#if AZOTH_CPU_X64
	#if defined(_MSC_VER) && !defined(__clang__)
		#include <intrin.h>
	#else
		#include <cpuid.h>
	#endif
#endif

namespace azo::detail_platform
{
	struct cpuid_regs
	{
		std::uint32_t eax{ 0 };
		std::uint32_t ebx{ 0 };
		std::uint32_t ecx{ 0 };
		std::uint32_t edx{ 0 };
	};

	[[nodiscard]] constexpr bool cpuid_bit(std::uint32_t const reg, unsigned const index) AZO_NOEXCEPT
	{
		return ((reg >> index) & 1U) != 0;
	}

#if AZOTH_CPU_X64
	[[nodiscard]] inline cpuid_regs read_cpuid(std::uint32_t const leaf, std::uint32_t const subleaf) AZO_NOEXCEPT
	{
		cpuid_regs regs;

	#if defined(_MSC_VER) && !defined(__clang__)
		int raw[4]{};
		__cpuidex(raw, static_cast<int>(leaf), static_cast<int>(subleaf));
		regs.eax = static_cast<std::uint32_t>(raw[0]);
		regs.ebx = static_cast<std::uint32_t>(raw[1]);
		regs.ecx = static_cast<std::uint32_t>(raw[2]);
		regs.edx = static_cast<std::uint32_t>(raw[3]);
	#else
		__cpuid_count(leaf, subleaf, regs.eax, regs.ebx, regs.ecx, regs.edx);
	#endif

		return regs;
	}
#endif
} // namespace azo::detail_platform
