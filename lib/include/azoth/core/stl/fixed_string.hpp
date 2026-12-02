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
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/stl/unchecked_access.hpp"

#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <cstddef>
#include <format>
#include <functional>
#include <iterator>
#include <memory>
#include <ranges>
#include <span>
#include <string_view>

namespace azo
{
	namespace detail_fixed_string
	{
		struct joined
		{
			explicit constexpr joined() AZO_NOEXCEPT = default;
		};
	} // namespace detail_fixed_string

	template <typename CharT, std::size_t N>
	class basic_fixed_string
	{
	public:
		// NOLINTNEXTLINE(*-avoid-c-arrays): A structural type needs a public member that every compiler accepts as a template argument.
		CharT storage[N + 1] = {};

		using value_type			 = CharT;
		using pointer				 = value_type *;
		using const_pointer			 = const value_type *;
		using reference				 = value_type &;
		using const_reference		 = const value_type &;
		using const_iterator		 = const value_type *;
		using iterator				 = const_iterator;
		using const_reverse_iterator = std::reverse_iterator<const_iterator>;
		using reverse_iterator		 = const_reverse_iterator;
		using size_type				 = std::size_t;
		using difference_type		 = std::ptrdiff_t;

		template <std::same_as<CharT>... Chars>
		requires(sizeof...(Chars) == N)
		constexpr explicit basic_fixed_string(Chars... chars) AZO_NOEXCEPT : storage{ chars..., CharT{} }
		{
		}

		// NOLINTNEXTLINE(*-avoid-c-arrays): The parameter binds a string literal.
		consteval explicit(false) basic_fixed_string(const CharT (&text)[N + 1]) AZO_NOEXCEPT
		{
			AZO_ENFORCE(text[N] == CharT{}, "basic_fixed_string needs a null terminated literal");
			std::copy_n(std::begin(text), N, std::begin(storage));
		}

		template <std::input_iterator It, std::sentinel_for<It> Sentinel>
		requires std::same_as<std::iter_value_t<It>, CharT>
		constexpr explicit basic_fixed_string(It first, Sentinel last)
		{
			for (CharT & slot : std::span<CharT, N>(std::data(storage), N))
			{
				AZO_ENFORCE(first != last, "basic_fixed_string range is shorter than the string");
				slot = *first;
				++first;
			}

			AZO_ENFORCE(first == last, "basic_fixed_string range is longer than the string");
		}

#if defined(__cpp_lib_containers_ranges) && __cpp_lib_containers_ranges >= 202202L
		template <std::ranges::input_range Range>
		requires std::same_as<std::ranges::range_value_t<Range>, CharT>
		constexpr basic_fixed_string([[maybe_unused]] std::from_range_t tag, Range && values)
			: basic_fixed_string(std::ranges::begin(values), std::ranges::end(values))
		{
		}
#endif

		constexpr basic_fixed_string(detail_fixed_string::joined, std::basic_string_view<CharT> left, std::basic_string_view<CharT> right) AZO_NOEXCEPT
		{
			AZO_ENFORCE(left.size() + right.size() == N, "basic_fixed_string join size mismatch", left.size(), right.size());
			const auto tail = std::ranges::copy(left, std::begin(storage)).out;
			std::ranges::copy(right, tail);
		}

		constexpr basic_fixed_string(const basic_fixed_string &) AZO_NOEXCEPT			  = default;
		constexpr basic_fixed_string & operator=(const basic_fixed_string &) AZO_NOEXCEPT = default;

		[[nodiscard]] constexpr const_iterator begin() const AZO_NOEXCEPT
		{
			return data();
		}

		[[nodiscard]] constexpr const_iterator end() const AZO_NOEXCEPT
		{
			return std::next(data(), static_cast<difference_type>(N));
		}

		[[nodiscard]] constexpr const_iterator cbegin() const AZO_NOEXCEPT
		{
			return begin();
		}

		[[nodiscard]] constexpr const_iterator cend() const AZO_NOEXCEPT
		{
			return end();
		}

		[[nodiscard]] constexpr const_reverse_iterator rbegin() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(end());
		}

		[[nodiscard]] constexpr const_reverse_iterator rend() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(begin());
		}

		[[nodiscard]] constexpr const_reverse_iterator crbegin() const AZO_NOEXCEPT
		{
			return rbegin();
		}

		[[nodiscard]] constexpr const_reverse_iterator crend() const AZO_NOEXCEPT
		{
			return rend();
		}

		[[nodiscard]] static constexpr size_type size() AZO_NOEXCEPT
		{
			return N;
		}

		[[nodiscard]] static constexpr size_type length() AZO_NOEXCEPT
		{
			return N;
		}

		[[nodiscard]] static constexpr size_type max_size() AZO_NOEXCEPT
		{
			return N;
		}

		[[nodiscard]] static constexpr bool empty() AZO_NOEXCEPT
		{
			return N == 0;
		}

		[[nodiscard]] constexpr const_reference operator[](size_type position) const
		{
			AZO_ENFORCE(position < N, "basic_fixed_string index out of range", position, N);

			return azo::unchecked_access(storage, position);
		}

		[[nodiscard]] constexpr const_reference front() const AZO_NOEXCEPT
		requires(N > 0)
		{
			return azo::unchecked_access<0>(storage);
		}

		[[nodiscard]] constexpr const_reference back() const AZO_NOEXCEPT
		requires(N > 0)
		{
			return azo::unchecked_access<N - 1>(storage);
		}

		constexpr void swap(basic_fixed_string & other) AZO_NOEXCEPT
		{
			std::ranges::swap(storage, other.storage);
		}

		friend constexpr void swap(basic_fixed_string & left, basic_fixed_string & right) AZO_NOEXCEPT
		{
			left.swap(right);
		}

		[[nodiscard]] constexpr const_pointer c_str() const AZO_NOEXCEPT
		{
			return data();
		}

		[[nodiscard]] constexpr const_pointer data() const AZO_NOEXCEPT
		{
			return std::data(storage);
		}

		[[nodiscard]] constexpr std::basic_string_view<CharT> view() const AZO_NOEXCEPT
		{
			return std::basic_string_view<CharT>(data(), N);
		}

		[[nodiscard]] constexpr explicit(false) operator std::basic_string_view<CharT>() const AZO_NOEXCEPT
		{
			return view();
		}

		template <std::size_t N2>
		[[nodiscard]] friend constexpr basic_fixed_string<CharT, N + N2> operator+(
			const basic_fixed_string & left, const basic_fixed_string<CharT, N2> & right) AZO_NOEXCEPT
		{
			return basic_fixed_string<CharT, N + N2>(detail_fixed_string::joined{}, left.view(), right.view());
		}

		[[nodiscard]] friend constexpr basic_fixed_string<CharT, N + 1> operator+(const basic_fixed_string & left, CharT right) AZO_NOEXCEPT
		{
			return basic_fixed_string<CharT, N + 1>(detail_fixed_string::joined{}, left.view(), std::basic_string_view<CharT>(std::addressof(right), 1));
		}

		[[nodiscard]] friend constexpr basic_fixed_string<CharT, 1 + N> operator+(CharT left, const basic_fixed_string & right) AZO_NOEXCEPT
		{
			return basic_fixed_string<CharT, 1 + N>(detail_fixed_string::joined{}, std::basic_string_view<CharT>(std::addressof(left), 1), right.view());
		}

		template <std::size_t N2>
		// NOLINTNEXTLINE(*-avoid-c-arrays): The parameter binds a string literal.
		[[nodiscard]] friend consteval basic_fixed_string<CharT, N + N2 - 1> operator+(const basic_fixed_string & left, const CharT (&right)[N2]) AZO_NOEXCEPT
		{
			AZO_ENFORCE(right[N2 - 1] == CharT{}, "basic_fixed_string needs a null terminated literal");

			return basic_fixed_string<CharT, N + N2 - 1>(detail_fixed_string::joined{}, left.view(), std::basic_string_view<CharT>(std::data(right), N2 - 1));
		}

		template <std::size_t N1>
		// NOLINTNEXTLINE(*-avoid-c-arrays): The parameter binds a string literal.
		[[nodiscard]] friend consteval basic_fixed_string<CharT, N1 + N - 1> operator+(const CharT (&left)[N1], const basic_fixed_string & right) AZO_NOEXCEPT
		{
			AZO_ENFORCE(left[N1 - 1] == CharT{}, "basic_fixed_string needs a null terminated literal");

			return basic_fixed_string<CharT, N1 + N - 1>(detail_fixed_string::joined{}, std::basic_string_view<CharT>(std::data(left), N1 - 1), right.view());
		}

		template <std::size_t N2>
		[[nodiscard]] friend constexpr bool operator==(const basic_fixed_string & left, const basic_fixed_string<CharT, N2> & right) AZO_NOEXCEPT
		{
			return left.view() == right.view();
		}

		template <std::size_t N2>
		[[nodiscard]] friend constexpr auto operator<=>(const basic_fixed_string & left, const basic_fixed_string<CharT, N2> & right) AZO_NOEXCEPT
		{
			return left.view() <=> right.view();
		}

		template <std::size_t N2>
		// NOLINTNEXTLINE(*-avoid-c-arrays): The parameter binds a string literal.
		[[nodiscard]] friend consteval bool operator==(const basic_fixed_string & left, const CharT (&right)[N2]) AZO_NOEXCEPT
		{
			AZO_ENFORCE(right[N2 - 1] == CharT{}, "basic_fixed_string needs a null terminated literal");

			return left.view() == std::basic_string_view<CharT>(std::data(right), N2 - 1);
		}

		template <std::size_t N2>
		// NOLINTNEXTLINE(*-avoid-c-arrays): The parameter binds a string literal.
		[[nodiscard]] friend consteval auto operator<=>(const basic_fixed_string & left, const CharT (&right)[N2]) AZO_NOEXCEPT
		{
			AZO_ENFORCE(right[N2 - 1] == CharT{}, "basic_fixed_string needs a null terminated literal");

			return left.view() <=> std::basic_string_view<CharT>(std::data(right), N2 - 1);
		}
	};

	template <typename CharT, std::same_as<CharT>... Rest>
	basic_fixed_string(CharT, Rest...) -> basic_fixed_string<CharT, 1 + sizeof...(Rest)>;

	template <typename CharT, std::size_t N>
	basic_fixed_string(const CharT (&)[N]) -> basic_fixed_string<CharT, N - 1>; // NOLINT(*-avoid-c-arrays): The guide reads a string literal.

#if defined(__cpp_lib_containers_ranges) && __cpp_lib_containers_ranges >= 202202L
	template <typename CharT, std::size_t N>
	basic_fixed_string(std::from_range_t, std::array<CharT, N>) -> basic_fixed_string<CharT, N>;
#endif

	template <std::size_t N>
	using fixed_string = basic_fixed_string<char, N>;

	template <std::size_t N>
	using fixed_u8string = basic_fixed_string<char8_t, N>;

	template <std::size_t N>
	using fixed_u16string = basic_fixed_string<char16_t, N>;

	template <std::size_t N>
	using fixed_u32string = basic_fixed_string<char32_t, N>;

	template <std::size_t N>
	using fixed_wstring = basic_fixed_string<wchar_t, N>;
} // namespace azo

template <typename CharT, std::size_t N>
struct std::hash<azo::basic_fixed_string<CharT, N>> : std::hash<std::basic_string_view<CharT>>
{
};

template <typename CharT, std::size_t N>
struct std::formatter<azo::basic_fixed_string<CharT, N>, CharT> : std::formatter<std::basic_string_view<CharT>, CharT>
{
	template <typename FormatContext>
	auto format(const azo::basic_fixed_string<CharT, N> & text, FormatContext & context) const
	{
		return std::formatter<std::basic_string_view<CharT>, CharT>::format(text.view(), context);
	}
};
