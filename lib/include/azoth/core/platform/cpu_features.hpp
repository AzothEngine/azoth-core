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

#include "azoth/base/attr/flag_enum.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"

#include <cstdint>
#include <utility>

namespace azo
{
	#define CPU_SHIFT(SHIFT) std::uint64_t{ 1 } << SHIFT

	enum class AZO_ATTR_FLAG_ENUM cpu_feature : std::uint64_t
	{
		eNone = 0, //!< Matches every CPU in supports() and none in supports_any().

		eAES		  = CPU_SHIFT(0),
		ePCLMULQDQ	  = CPU_SHIFT(1),  ///< Carry-less 64-bit multiplication.
		eLZCNT		  = CPU_SHIFT(2),  ///< Leading-zero bit counting.
		eSHA		  = CPU_SHIFT(3),  ///< SHA-1 and SHA-256 instructions.
		eGFNI		  = CPU_SHIFT(4),  ///< Galois field arithmetic instructions.
		eVAES		  = CPU_SHIFT(5),  ///< Vector AES encryption instructions.
		eVPCLMULQDQ	  = CPU_SHIFT(6),  ///< Vector carry-less 64-bit multiplication.
		eAVXVNNI	  = CPU_SHIFT(7),  ///< AVX integer dot-product instructions.
		eAVX512F	  = CPU_SHIFT(8),  ///< AVX-512 foundation instructions.
		eAVX512DQ	  = CPU_SHIFT(9),  ///< AVX-512 doubleword and quadword instructions.
		eAVX512BW	  = CPU_SHIFT(10), ///< AVX-512 byte and word instructions.
		eAVX512VL	  = CPU_SHIFT(11), ///< AVX-512 operations on 128-bit and 256-bit vectors.
		eAVX10V1	  = CPU_SHIFT(12), ///< Advanced Vector Extensions 10.1.
		eAVX10V2	  = CPU_SHIFT(13), ///< Advanced Vector Extensions 10.2.
		eInvariantTSC = CPU_SHIFT(14), ///< Timestamp counter with a constant tick rate.

		eNeonFP16Scalar = CPU_SHIFT(15), ///< Scalar half-precision floating-point arithmetic.
		eNeonFP16Vector = CPU_SHIFT(16), ///< Neon half-precision floating-point arithmetic.
		eNeonFHM		= CPU_SHIFT(17), ///< Neon FP16 multiply-accumulate into FP32.
		eNeonDotProd	= CPU_SHIFT(18), ///< Neon 8-bit integer dot products.
		eNeonBF16		= CPU_SHIFT(19), ///< Neon BFloat16 arithmetic.
		eNeonI8MM		= CPU_SHIFT(20), ///< Neon 8-bit integer matrix multiplication.
		eNeonAES		= CPU_SHIFT(21),
		eNeonPMULL		= CPU_SHIFT(22), ///< Neon polynomial multiply long.
		eNeonSHA256		= CPU_SHIFT(23),
		eNeonSHA512		= CPU_SHIFT(24),
		eNeonSHA3		= CPU_SHIFT(25),
		eCRC32			= CPU_SHIFT(26),
		eLSE			= CPU_SHIFT(27), ///< Large System Extensions for atomic operations.
		eSVE			= CPU_SHIFT(28), ///< Scalable Vector Extension.
		eSVE2			= CPU_SHIFT(29), ///< Scalable Vector Extension 2.
		eSME			= CPU_SHIFT(30), ///< Scalable Matrix Extension.
		eSME2			= CPU_SHIFT(31), ///< Scalable Matrix Extension 2.
		eSMEF64F64		= CPU_SHIFT(32), ///< SME double-precision floating-point outer products.
		eSMEI16I64		= CPU_SHIFT(33), ///< SME 16-bit integer outer products with 64-bit accumulation.
		eAppleAMX		= CPU_SHIFT(34), ///< Apple matrix coprocessor instructions, separate from Intel AMX.
	};

	#undef CPU_SHIFT

	[[nodiscard]] constexpr cpu_feature operator|(cpu_feature const lhs, cpu_feature const rhs) AZO_NOEXCEPT
	{
		return static_cast<cpu_feature>(std::to_underlying(lhs) | std::to_underlying(rhs));
	}

	[[nodiscard]] constexpr cpu_feature operator&(cpu_feature const lhs, cpu_feature const rhs) AZO_NOEXCEPT
	{
		return static_cast<cpu_feature>(std::to_underlying(lhs) & std::to_underlying(rhs));
	}

	constexpr cpu_feature & operator|=(cpu_feature & lhs, cpu_feature const rhs) AZO_NOEXCEPT
	{
		lhs = lhs | rhs;

		return lhs;
	}

	class cpu_features final
	{
	public:
		/**
		 * \brief Fills the shared feature cache now.
		 */
		AZO_CORE_API static void init() AZO_NOEXCEPT;

		/**
		 * \brief Returns the cached features. Detects them on first use.
		 */
		[[nodiscard]] AZO_CORE_API static cpu_features const & get() AZO_NOEXCEPT;

		[[nodiscard]] constexpr cpu_feature flags() const AZO_NOEXCEPT
		{
			return m_flags;
		}

		[[nodiscard]] constexpr bool supports(cpu_feature const required) const AZO_NOEXCEPT
		{
			return (m_flags & required) == required;
		}

		[[nodiscard]] constexpr bool supports_any(cpu_feature const candidates) const AZO_NOEXCEPT
		{
			return (m_flags & candidates) != cpu_feature::eNone;
		}

		cpu_features(cpu_features const &)			   = delete;
		cpu_features & operator=(cpu_features const &) = delete;
		cpu_features(cpu_features &&)				   = delete;
		cpu_features & operator=(cpu_features &&)	   = delete;

	private:
		cpu_features() AZO_NOEXCEPT;
		~cpu_features() = default;

		cpu_feature const m_flags;
	};
} // namespace azo
