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

#include "cpuid_x86.hpp"

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/platform/cpu_features.hpp"
#include "azoth/core/stl/array.hpp"

#include <cstdint>
#include <span>
#include <string>

namespace azo::detail_platform
{
	[[nodiscard]] constexpr cpu_feature feature_if(bool const present, cpu_feature const feature) AZO_NOEXCEPT
	{
		return present ? feature : cpu_feature::eNone;
	}

	// XCR0 bits 1 and 2 are XMM and YMM state. Bits 5 to 7 are opmask and ZMM state.
	inline constexpr std::uint64_t YmmState = 0x6;
	inline constexpr std::uint64_t ZmmState = 0xe0;

	struct x86_requirement
	{
		char const * name;
		bool present;
	};

	// Features the baseline build flags let the compiler emit plus baseline features with no feature bit.
	template <typename Cpuid, typename Xgetbv>
	[[nodiscard]] constexpr azo::array<x86_requirement, 12> read_x86_baseline(Cpuid const & cpuid, Xgetbv const & xgetbv) AZO_NOEXCEPT
	{
		std::uint32_t const maxLeaf = cpuid(0U, 0U).eax;
		cpuid_regs const leaf1		= maxLeaf >= 1 ? cpuid(1U, 0U) : cpuid_regs{};
		cpuid_regs const leaf7		= maxLeaf >= 7 ? cpuid(7U, 0U) : cpuid_regs{};
		std::uint64_t const xcr0	= cpuid_bit(leaf1.ecx, 27) ? xgetbv() : 0;
		bool const avx				= cpuid_bit(leaf1.ecx, 28) && (xcr0 & YmmState) == YmmState;

		return {
			x86_requirement{
				.name	 = "SSE2",
				.present = cpuid_bit(leaf1.edx, 26),
			},
			x86_requirement{
				.name	 = "SSE3",
				.present = cpuid_bit(leaf1.ecx, 0),
			},
			x86_requirement{
				.name	 = "SSSE3",
				.present = cpuid_bit(leaf1.ecx, 9),
			},
			x86_requirement{
				.name	 = "SSE4.1",
				.present = cpuid_bit(leaf1.ecx, 19),
			},
			x86_requirement{
				.name	 = "SSE4.2",
				.present = cpuid_bit(leaf1.ecx, 20),
			},
			x86_requirement{
				.name	 = "POPCNT",
				.present = cpuid_bit(leaf1.ecx, 23),
			},
			x86_requirement{
				.name	 = "AVX",
				.present = avx,
			},
			x86_requirement{
				.name	 = "AVX2",
				.present = avx && cpuid_bit(leaf7.ebx, 5),
			},
			x86_requirement{
				.name	 = "FMA",
				.present = avx && cpuid_bit(leaf1.ecx, 12),
			},
			x86_requirement{
				.name	 = "F16C",
				.present = avx && cpuid_bit(leaf1.ecx, 29),
			},
			x86_requirement{
				.name	 = "BMI1",
				.present = cpuid_bit(leaf7.ebx, 3),
			},
			x86_requirement{
				.name	 = "BMI2",
				.present = cpuid_bit(leaf7.ebx, 8),
			},
		};
	}

	[[nodiscard]] inline std::string missing_x86_baseline(std::span<x86_requirement const> const baseline)
	{
		std::string missing;
		for (x86_requirement const & requirement : baseline)
		{
			if (!requirement.present)
			{
				missing += missing.empty() ? "" : " ";
				missing += requirement.name;
			}
		}

		return missing;
	}

	template <typename Cpuid, typename Xgetbv>
	void require_x86_baseline(Cpuid const & cpuid, Xgetbv const & xgetbv)
	{
		std::string const missing = missing_x86_baseline(read_x86_baseline(cpuid, xgetbv));
		if (!missing.empty())
		{
			AZO_PANIC("This CPU or operating system is below the x86-64 floor Azoth is built for (AVX2 FMA F16C BMI1 BMI2).", missing);
		}
	}

	// Bits follow getHostCPUFeatures in LLVM Host.cpp. lazyZmmState is for Darwin (XCR0 gains ZMM state on first use).
	template <typename Cpuid, typename Xgetbv>
	[[nodiscard]] constexpr cpu_feature decode_x86_features(Cpuid const & cpuid, Xgetbv const & xgetbv, bool const lazyZmmState) AZO_NOEXCEPT
	{
		cpu_feature out = cpu_feature::eNone;
		auto const add	= [&out](bool const present, cpu_feature const feature) AZO_NOEXCEPT
		{
			out |= feature_if(present, feature);
		};

		std::uint32_t const maxLeaf = cpuid(0U, 0U).eax;
		if (maxLeaf < 1)
		{
			return out;
		}

		cpuid_regs const leaf1 = cpuid(1U, 0U);

		std::uint64_t const xcr0 = cpuid_bit(leaf1.ecx, 27) ? xgetbv() : 0;
		bool const avx			 = cpuid_bit(leaf1.ecx, 28) && (xcr0 & YmmState) == YmmState;
		bool const zmm			 = avx && (lazyZmmState || (xcr0 & ZmmState) == ZmmState);

		add(cpuid_bit(leaf1.ecx, 1), cpu_feature::ePCLMULQDQ);
		add(cpuid_bit(leaf1.ecx, 25), cpu_feature::eAES);

		constexpr std::uint32_t extBase = 0x80000000U;
		std::uint32_t const maxExtLeaf	= cpuid(extBase, 0U).eax;
		if (maxExtLeaf >= extBase + 1)
		{
			add(cpuid_bit(cpuid(extBase + 1, 0U).ecx, 5), cpu_feature::eLZCNT);
		}

		if (maxExtLeaf >= extBase + 7)
		{
			add(cpuid_bit(cpuid(extBase + 7, 0U).edx, 8), cpu_feature::eInvariantTSC);
		}

		if (maxLeaf < 7)
		{
			return out;
		}

		cpuid_regs const leaf7 = cpuid(7U, 0U);
		bool const avx512	   = zmm && cpuid_bit(leaf7.ebx, 16);

		add(cpuid_bit(leaf7.ebx, 29), cpu_feature::eSHA);
		add(cpuid_bit(leaf7.ecx, 8), cpu_feature::eGFNI);
		add(avx && cpuid_bit(leaf7.ecx, 9), cpu_feature::eVAES);
		add(avx && cpuid_bit(leaf7.ecx, 10), cpu_feature::eVPCLMULQDQ);
		add(avx512, cpu_feature::eAVX512F);
		add(avx512 && cpuid_bit(leaf7.ebx, 17), cpu_feature::eAVX512DQ);
		add(avx512 && cpuid_bit(leaf7.ebx, 30), cpu_feature::eAVX512BW);
		add(avx512 && cpuid_bit(leaf7.ebx, 31), cpu_feature::eAVX512VL);

		if (leaf7.eax < 1)
		{
			return out;
		}

		cpuid_regs const leaf7Sub1 = cpuid(7U, 1U);

		add(avx && cpuid_bit(leaf7Sub1.eax, 4), cpu_feature::eAVXVNNI);

		constexpr std::uint32_t avx10Leaf = 0x24;
		if (cpuid_bit(leaf7Sub1.edx, 19) && maxLeaf >= avx10Leaf)
		{
			std::uint32_t const version = cpuid(avx10Leaf, 0U).ebx & 0xffU;
			add(zmm && version >= 1, cpu_feature::eAVX10V1);
			add(zmm && version >= 2, cpu_feature::eAVX10V2);
		}

		return out;
	}
} // namespace azo::detail_platform
