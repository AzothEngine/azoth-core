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

#if AZOTH_OS_APPLE && AZOTH_CPU_ARM && (defined(__clang__) || defined(__GNUC__))
	#define AZOTH_MATH_HAS_APPLE_AMX 1
#else
	#define AZOTH_MATH_HAS_APPLE_AMX 0
#endif

#if AZOTH_MATH_HAS_APPLE_AMX

	#include "azoth/base/pp/noexcept.hpp"
	#include "azoth/core/math/batch/soa.hpp"
	#include "azoth/core/math/__internal/types/mat4.hpp"
	#include "azoth/core/platform/darwin/amx.hpp"

	#include <cstddef>
	#include <cstdint>
	#include <span>

namespace azo::math::detail_math
{
	inline constexpr std::size_t AmxPointsPerPass = 64;

	// Amortize AMX setup across larger batches.
	inline constexpr std::size_t AmxMinPoints = 512;

	// Requires Apple AMX and returns the number of points written in complete passes.
	[[nodiscard]] inline std::size_t transform_points_amx(
		soa_vec3_t const out, soa_vec3_const_t const in, mat4f_t const & m, std::size_t const count) AZO_NOEXCEPT
	{
		std::size_t const whole = count - (count % AmxPointsPerPass);
		if (whole == 0)
		{
			return 0;
		}

		std::span const inX{ in.x, whole };
		std::span const inY{ in.y, whole };
		std::span const inZ{ in.z, whole };
		std::span const outX{ out.x, whole };
		std::span const outY{ out.y, whole };
		std::span const outZ{ out.z, whole };

		// Y holds the matrix. Each outer product adds one input component times one matrix column to three Z rows.
		amx::scoped_state const amxState{};
		amx::ldy(&m, 0);

		for (std::size_t i = 0; i < whole; i += AmxPointsPerPass)
		{
			for (std::uint64_t block = 0; block < 4; ++block)
			{
				std::size_t const at   = i + (16 * block);
				std::uint64_t const rx = (3 * block) % 8;
				std::uint64_t const ry = ((3 * block) + 1) % 8;
				std::uint64_t const rz = ((3 * block) + 2) % 8;

				// Start from the translation column to match the NEON FMA order.
				amx::fma32({
					.y_offset	   = 48,
					.z_row		   = block,
					.first_y_lanes = 3,
					.skip_x		   = true,
					.skip_z		   = true,
				});

				amx::ldx(inX.subspan(at, 16).data(), rx);

				amx::fma32({
					.x_offset	   = 64 * rx,
					.y_offset	   = 0,
					.z_row		   = block,
					.first_y_lanes = 3,
				});

				amx::ldx(inY.subspan(at, 16).data(), ry);

				amx::fma32({
					.x_offset	   = 64 * ry,
					.y_offset	   = 16,
					.z_row		   = block,
					.first_y_lanes = 3,
				});

				amx::ldx(inZ.subspan(at, 16).data(), rz);

				amx::fma32({
					.x_offset	   = 64 * rz,
					.y_offset	   = 32,
					.z_row		   = block,
					.first_y_lanes = 3,
				});
			}

			for (std::uint64_t block = 0; block < 4; ++block)
			{
				std::size_t const at = i + (16 * block);
				amx::stz(outX.subspan(at, 16).data(), block);
				amx::stz(outY.subspan(at, 16).data(), 4 + block);
				amx::stz(outZ.subspan(at, 16).data(), 8 + block);
			}
		}

		return whole;
	}
} // namespace azo::math::detail_math

#endif
