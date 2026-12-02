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

#include <cstddef>
#include <ranges>
#include <span>
#include <tuple>
#include <type_traits>

// NOLINTBEGIN(*-pro-bounds-*,*-avoid-c-arrays): This is the unchecked accessor.
namespace azo
{
	namespace detail_unchecked_access
	{
		template <typename C>
		struct fixed_size
		{
		};

		template <typename C>
		requires requires { std::tuple_size<C>::value; }
		struct fixed_size<C> : std::integral_constant<std::size_t, std::tuple_size<C>::value>
		{
		};

		template <typename C>
		requires(
			!requires { std::tuple_size<C>::value; } && requires { C::extent; } && C::extent != std::dynamic_extent)
		struct fixed_size<C> : std::integral_constant<std::size_t, C::extent>
		{
		};

		template <typename C>
		concept fixed_size_range =
			!std::is_array_v<std::remove_cvref_t<C>> && std::ranges::random_access_range<C> && requires { fixed_size<std::remove_cvref_t<C>>::value; };

		template <typename C>
		concept has_unchecked_at = requires(C && container, std::size_t index) { static_cast<C &&>(container).unchecked_at(index); };

		template <typename R>
		[[nodiscard]] constexpr std::ranges::range_reference_t<R> element(R && range, std::size_t index) AZO_NOEXCEPT
		{
			if constexpr (std::ranges::contiguous_range<R>)
			{
				return std::ranges::data(range)[index];
			}
			else
			{
				return std::ranges::begin(range)[static_cast<std::ranges::range_difference_t<R>>(index)];
			}
		}
	} // namespace detail_unchecked_access

	template <typename P>
	requires std::is_pointer_v<std::remove_cvref_t<P>>
	[[nodiscard]] constexpr std::remove_pointer_t<std::remove_cvref_t<P>> & unchecked_access(P && data, std::size_t index) AZO_NOEXCEPT
	{
		return data[index];
	}

	template <std::size_t Index, typename T, std::size_t N>
	requires(Index < N)
	[[nodiscard]] constexpr T & unchecked_access(T (&data)[N]) AZO_NOEXCEPT
	{
		return data[Index];
	}

	template <typename C>
	requires detail_unchecked_access::has_unchecked_at<C>
	[[nodiscard]] constexpr decltype(auto) unchecked_access(C && container, std::size_t index) AZO_NOEXCEPT
	{
		return static_cast<C &&>(container).unchecked_at(index);
	}

	template <typename R>
	requires std::ranges::random_access_range<R> && (!detail_unchecked_access::has_unchecked_at<R>)
	[[nodiscard]] constexpr std::ranges::range_reference_t<R> unchecked_access(R && range, std::size_t index) AZO_NOEXCEPT
	{
		return detail_unchecked_access::element(range, index);
	}

	template <std::size_t Index, typename R>
	requires detail_unchecked_access::fixed_size_range<R> && (Index < detail_unchecked_access::fixed_size<std::remove_cvref_t<R>>::value)
	[[nodiscard]] constexpr std::ranges::range_reference_t<R> unchecked_access(R && range) AZO_NOEXCEPT
	{
		return detail_unchecked_access::element(range, Index);
	}
} // namespace azo

// NOLINTEND(*-pro-bounds-*,*-avoid-c-arrays)
