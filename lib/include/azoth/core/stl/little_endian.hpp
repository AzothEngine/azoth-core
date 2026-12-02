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

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/vector.hpp"

#include <concepts>
#include <cstddef>
#include <span>
#include <type_traits>

namespace azo
{
	namespace detail_stl
	{
		template <typename T>
		concept little_endian_integer = std::unsigned_integral<T> && !std::same_as<std::remove_cv_t<T>, bool>;

		template <little_endian_integer T>
		[[nodiscard]] constexpr std::byte little_endian_byte(T value, std::size_t index) AZO_NOEXCEPT
		{
			return static_cast<std::byte>((value >> (8 * index)) & 0xFFu);
		}
	} // namespace detail_stl

	template <detail_stl::little_endian_integer T>
	[[nodiscard]] constexpr T read_le(std::span<const std::byte> bytes, std::size_t offset) AZO_NOEXCEPT
	{
		std::remove_cv_t<T> value{};
		for (std::size_t i = 0; i < sizeof(T); ++i)
		{
			const auto byte = std::to_integer<std::remove_cv_t<T>>(azo::at(bytes, offset + i));
			value |= static_cast<T>(byte << (8 * i));
		}

		return value;
	}

	template <detail_stl::little_endian_integer T>
	constexpr void write_le(std::span<std::byte> bytes, std::size_t offset, T value) AZO_NOEXCEPT
	{
		for (std::size_t i = 0; i < sizeof(T); ++i)
		{
			azo::at(bytes, offset + i) = detail_stl::little_endian_byte(value, i);
		}
	}

	template <detail_stl::little_endian_integer T>
	void write_le(azo::vector<std::byte> & out, T value)
	{
		for (std::size_t i = 0; i < sizeof(T); ++i)
		{
			out.push_back(detail_stl::little_endian_byte(value, i));
		}
	}
} // namespace azo
