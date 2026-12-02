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

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

#include "azoth/base/pp/noexcept.hpp"

namespace azo::hash
{
	inline constexpr std::uint64_t Fnv1a64OffsetBasis = 14695981039346656037ULL;
	inline constexpr std::uint64_t Fnv1a64Prime		  = 1099511628211ULL;
	inline constexpr std::uint32_t Fnv1a32OffsetBasis = 2166136261u;
	inline constexpr std::uint32_t Fnv1a32Prime		  = 16777619u;

	struct fnv1a64 final
	{
		std::uint64_t state = Fnv1a64OffsetBasis;

		constexpr fnv1a64 & mix(std::uint64_t value) AZO_NOEXCEPT
		{
			state ^= value;
			state *= Fnv1a64Prime;

			return *this;
		}

		constexpr fnv1a64 & mix_bytes(std::span<const std::byte> bytes) AZO_NOEXCEPT
		{
			for (const std::byte b : bytes)
			{
				state ^= static_cast<std::uint64_t>(std::to_underlying(b));
				state *= Fnv1a64Prime;
			}

			return *this;
		}

		[[nodiscard]] constexpr std::uint64_t value() const AZO_NOEXCEPT
		{
			return state;
		}
	};

	[[nodiscard]] constexpr std::uint64_t fnv1a64_hash(std::string_view text) AZO_NOEXCEPT
	{
		fnv1a64 h;
		for (const char c : text)
		{
			h.mix(static_cast<std::uint64_t>(static_cast<unsigned char>(c)));
		}

		return h.value();
	}

	[[nodiscard]] constexpr std::uint64_t fnv1a64_hash(std::span<const std::byte> bytes) AZO_NOEXCEPT
	{
		return fnv1a64{}.mix_bytes(bytes).value();
	}

	[[nodiscard]] constexpr std::uint32_t fnv1a32_hash(std::string_view text) AZO_NOEXCEPT
	{
		std::uint32_t hash = Fnv1a32OffsetBasis;
		for (const char c : text)
		{
			hash ^= static_cast<std::uint32_t>(static_cast<unsigned char>(c));
			hash *= Fnv1a32Prime;
		}

		return hash;
	}
} // namespace azo::hash
