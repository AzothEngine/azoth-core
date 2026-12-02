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

#include <concepts>
#include <limits>
#include <type_traits>
#include <utility>

namespace azo
{
	namespace detail_stl
	{
		// Exclude bool to catch flag values mistaken for bit positions.
		template <typename T>
		concept bit_index = (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>) || std::is_enum_v<T>;

		template <bit_index T, bool IsEnum = std::is_enum_v<T>>
		struct bit_mask_type;

		template <bit_index T>
		struct bit_mask_type<T, false>
		{
			using type = std::make_unsigned_t<std::remove_cv_t<T>>;
		};

		template <bit_index T>
		struct bit_mask_type<T, true>
		{
			using type = std::make_unsigned_t<std::underlying_type_t<T>>;
		};

		template <bit_index T>
		using bit_mask_type_t = bit_mask_type<T>::type;
	} // namespace detail_stl

	/**
	 * \brief Returns a single-bit mask in the input type's width. The index must fit the unsigned mask.
	 */
	template <detail_stl::bit_index T>
	[[nodiscard]] constexpr auto bits(T n) AZO_NOEXCEPT -> detail_stl::bit_mask_type_t<T>
	{
		using Mask = detail_stl::bit_mask_type_t<T>;

		Mask index{};
		if constexpr (std::is_enum_v<T>)
		{
			index = static_cast<Mask>(std::to_underlying(n));
		}
		else
		{
			index = static_cast<Mask>(n);
		}

		// The upper bound rejects oversized and negative indices so no shift is undefined.
		constexpr auto width = static_cast<Mask>(std::numeric_limits<Mask>::digits);
		if (index >= width) [[unlikely]]
		{
			detail_bounds::fail_index_check(index, width, "bit index out of range for mask width");
		}

		return Mask{ 1 } << index;
	}

	/**
	 * \brief Rounds value up to a power of two alignment and wraps on overflow.
	 */
	template <std::unsigned_integral T>
	[[nodiscard]] constexpr T align_up(T value, std::type_identity_t<T> alignment) AZO_NOEXCEPT
	{
		return static_cast<T>((value + (alignment - 1)) & ~(alignment - 1));
	}

	/**
	 * \brief Rounds value down to a power of two alignment.
	 */
	template <std::unsigned_integral T>
	[[nodiscard]] constexpr T align_down(T value, std::type_identity_t<T> alignment) AZO_NOEXCEPT
	{
		return static_cast<T>(value & ~(alignment - 1));
	}

	/**
	 * \brief Rounds value up to any multiple and wraps on overflow. A zero multiple returns value.
	 */
	template <std::unsigned_integral T>
	[[nodiscard]] constexpr T round_up_to_multiple(T value, std::type_identity_t<T> multiple) AZO_NOEXCEPT
	{
		if (multiple == 0)
		{
			return value;
		}

		const T remainder = value % multiple;
		if (remainder == 0)
		{
			return value;
		}

		return static_cast<T>(value + multiple - remainder);
	}
} // namespace azo
