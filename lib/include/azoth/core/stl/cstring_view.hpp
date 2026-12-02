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

/*
 * Portions of this file are derived from Jeremy Rifkin's zstring_view, used under
 * the MIT License:
 *
 * The MIT License (MIT)
 *
 * Copyright (c) 2025 Jeremy Rifkin
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and
 * associated documentation files (the "Software"), to deal in the Software without restriction,
 * including without limitation the rights to use, copy, modify, merge, publish, distribute,
 * sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all copies or substantial
 * portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT
 * NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES
 * OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#pragma once

#include "azoth/base/attr/lifetime_bound.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/stl/array.hpp"

#include <cstddef>
#include <format>
#include <functional>
#include <iterator>
#include <ostream>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace azo
{
	template <class charT, class traits = std::char_traits<charT>>
	class basic_c_string_view
	{
	public:
		using traits_type			 = traits;
		using value_type			 = charT;
		using pointer				 = value_type *;
		using const_pointer			 = const value_type *;
		using reference				 = value_type &;
		using const_reference		 = const value_type &;
		using const_iterator		 = const charT *;
		using iterator				 = const_iterator;
		using const_reverse_iterator = std::reverse_iterator<const_iterator>;
		using reverse_iterator		 = const_reverse_iterator;
		using size_type				 = std::size_t;
		using difference_type		 = std::ptrdiff_t;

		using string_view_type = std::basic_string_view<charT, traits>;

		static constexpr size_type npos = string_view_type::npos; // NOLINT(readability-identifier-naming): mirrors std::string_view::npos

		constexpr basic_c_string_view() AZO_NOEXCEPT : m_data(nullptr), m_size(0)
		{
			static constexpr azo::array<charT, 1> terminator{};
			m_data = terminator.data();
		}

		constexpr explicit(false) basic_c_string_view(const charT * str AZO_ATTR_LIFETIME_BOUND) : basic_c_string_view(str, traits::length(str)) {}

		constexpr basic_c_string_view(const charT * str AZO_ATTR_LIFETIME_BOUND, size_type len) : m_data(str), m_size(len)
		{
			AZO_ENFORCE(str != nullptr && *std::next(str, static_cast<difference_type>(len)) == charT());
		}

		basic_c_string_view(std::nullptr_t) = delete;

		// The string owns the terminator and must outlive the view.
		template <class StringTraits, class Allocator>
		constexpr explicit(false) basic_c_string_view(const std::basic_string<charT, StringTraits, Allocator> & str AZO_ATTR_LIFETIME_BOUND)
			: basic_c_string_view(str.c_str(), str.size())
		{
		}

		[[nodiscard]] constexpr const_iterator begin() const AZO_NOEXCEPT
		{
			return m_data;
		}

		[[nodiscard]] constexpr const_iterator end() const AZO_NOEXCEPT
		{
			return std::next(m_data, static_cast<difference_type>(m_size));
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
			return const_reverse_iterator{ end() };
		}

		[[nodiscard]] constexpr const_reverse_iterator rend() const AZO_NOEXCEPT
		{
			return const_reverse_iterator{ begin() };
		}

		[[nodiscard]] constexpr const_reverse_iterator crbegin() const AZO_NOEXCEPT
		{
			return rbegin();
		}

		[[nodiscard]] constexpr const_reverse_iterator crend() const AZO_NOEXCEPT
		{
			return rend();
		}

		[[nodiscard]] constexpr size_type size() const AZO_NOEXCEPT
		{
			return m_size;
		}

		[[nodiscard]] constexpr size_type length() const AZO_NOEXCEPT
		{
			return m_size;
		}

		[[nodiscard]] constexpr size_type max_size() const AZO_NOEXCEPT
		{
			return string_view_type{}.max_size() - 1;
		}

		[[nodiscard]] constexpr bool empty() const AZO_NOEXCEPT
		{
			return m_size == 0;
		}

		// pos == size() names the terminator and is in range.
		constexpr const_reference operator[](size_type pos) const
		{
			AZO_ENFORCE(pos <= m_size);

			return *std::next(m_data, static_cast<difference_type>(pos));
		}

		[[nodiscard]] constexpr const_reference at(size_type pos) const
		{
			AZO_ENFORCE(pos <= m_size, "basic_c_string_view::at pos past size", pos, m_size);

			return *std::next(m_data, static_cast<difference_type>(pos));
		}

		[[nodiscard]] constexpr const_reference front() const
		{
			AZO_ENFORCE(!empty());

			return *m_data;
		}

		[[nodiscard]] constexpr const_reference back() const
		{
			AZO_ENFORCE(!empty());

			return *std::next(m_data, static_cast<difference_type>(m_size - 1));
		}

		[[nodiscard]] constexpr const_pointer data() const AZO_NOEXCEPT
		{
			return m_data;
		}

		[[nodiscard]] constexpr const_pointer c_str() const AZO_NOEXCEPT
		{
			return m_data;
		}

		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): A terminated view converts to string_view as string does.
		constexpr operator string_view_type() const AZO_NOEXCEPT
		{
			return view();
		}

		// No remove_suffix: dropping the tail would break the terminator guarantee.
		constexpr void remove_prefix(size_type n)
		{
			AZO_ENFORCE(n <= size());
			m_data = std::next(m_data, static_cast<difference_type>(n));
			m_size -= n;
		}

		constexpr void swap(basic_c_string_view & s) AZO_NOEXCEPT
		{
			std::swap(m_data, s.m_data);
			std::swap(m_size, s.m_size);
		}

		constexpr size_type copy(charT * s, size_type n, size_type pos = 0) const
		{
			return view().copy(s, n, pos);
		}

		// A substring may lack a terminator so it returns a plain string_view.
		[[nodiscard]] constexpr string_view_type substr(size_type pos = 0, size_type n = npos) const
		{
			return view().substr(pos, n);
		}

		[[nodiscard]] constexpr int compare(string_view_type s) const AZO_NOEXCEPT
		{
			return view().compare(s);
		}

		[[nodiscard]] constexpr int compare(size_type pos1, size_type n1, basic_c_string_view s) const
		{
			return view().compare(pos1, n1, s);
		}

		[[nodiscard]] constexpr int compare(size_type pos1, size_type n1, basic_c_string_view s, size_type pos2, size_type n2) const
		{
			return view().compare(pos1, n1, s, pos2, n2);
		}

		constexpr int compare(const charT * s) const
		{
			return view().compare(s);
		}

		constexpr int compare(size_type pos1, size_type n1, const charT * s) const
		{
			return view().compare(pos1, n1, s);
		}

		constexpr int compare(size_type pos1, size_type n1, const charT * s, size_type n2) const
		{
			return view().compare(pos1, n1, s, n2);
		}

		[[nodiscard]] constexpr bool starts_with(string_view_type x) const AZO_NOEXCEPT
		{
			return view().starts_with(x);
		}

		[[nodiscard]] constexpr bool starts_with(charT x) const AZO_NOEXCEPT
		{
			return view().starts_with(x);
		}

		constexpr bool starts_with(const charT * x) const
		{
			return view().starts_with(x);
		}

		[[nodiscard]] constexpr bool ends_with(string_view_type x) const AZO_NOEXCEPT
		{
			return view().ends_with(x);
		}

		[[nodiscard]] constexpr bool ends_with(charT x) const AZO_NOEXCEPT
		{
			return view().ends_with(x);
		}

		constexpr bool ends_with(const charT * x) const
		{
			return view().ends_with(x);
		}

		[[nodiscard]] constexpr bool contains(string_view_type x) const AZO_NOEXCEPT
		{
			return view().contains(x);
		}

		[[nodiscard]] constexpr bool contains(charT x) const AZO_NOEXCEPT
		{
			return view().contains(x);
		}

		constexpr bool contains(const charT * x) const
		{
			return view().contains(x);
		}

		[[nodiscard]] constexpr size_type find(string_view_type s, size_type pos = 0) const AZO_NOEXCEPT
		{
			return view().find(s, pos);
		}

		[[nodiscard]] constexpr size_type find(charT c, size_type pos = 0) const AZO_NOEXCEPT
		{
			return view().find(c, pos);
		}

		constexpr size_type find(const charT * s, size_type pos, size_type n) const
		{
			return view().find(s, pos, n);
		}

		constexpr size_type find(const charT * s, size_type pos = 0) const
		{
			return view().find(s, pos);
		}

		[[nodiscard]] constexpr size_type rfind(string_view_type s, size_type pos = npos) const AZO_NOEXCEPT
		{
			return view().rfind(s, pos);
		}

		[[nodiscard]] constexpr size_type rfind(charT c, size_type pos = npos) const AZO_NOEXCEPT
		{
			return view().rfind(c, pos);
		}

		constexpr size_type rfind(const charT * s, size_type pos, size_type n) const
		{
			return view().rfind(s, pos, n);
		}

		constexpr size_type rfind(const charT * s, size_type pos = npos) const
		{
			return view().rfind(s, pos);
		}

		[[nodiscard]] constexpr size_type find_first_of(string_view_type s, size_type pos = 0) const AZO_NOEXCEPT
		{
			return view().find_first_of(s, pos);
		}

		[[nodiscard]] constexpr size_type find_first_of(charT c, size_type pos = 0) const AZO_NOEXCEPT
		{
			return view().find_first_of(c, pos);
		}

		constexpr size_type find_first_of(const charT * s, size_type pos, size_type n) const
		{
			return view().find_first_of(s, pos, n);
		}

		constexpr size_type find_first_of(const charT * s, size_type pos = 0) const
		{
			return view().find_first_of(s, pos);
		}

		[[nodiscard]] constexpr size_type find_last_of(string_view_type s, size_type pos = npos) const AZO_NOEXCEPT
		{
			return view().find_last_of(s, pos);
		}

		[[nodiscard]] constexpr size_type find_last_of(charT c, size_type pos = npos) const AZO_NOEXCEPT
		{
			return view().find_last_of(c, pos);
		}

		constexpr size_type find_last_of(const charT * s, size_type pos, size_type n) const
		{
			return view().find_last_of(s, pos, n);
		}

		constexpr size_type find_last_of(const charT * s, size_type pos = npos) const
		{
			return view().find_last_of(s, pos);
		}

		[[nodiscard]] constexpr size_type find_first_not_of(string_view_type s, size_type pos = 0) const AZO_NOEXCEPT
		{
			return view().find_first_not_of(s, pos);
		}

		[[nodiscard]] constexpr size_type find_first_not_of(charT c, size_type pos = 0) const AZO_NOEXCEPT
		{
			return view().find_first_not_of(c, pos);
		}

		constexpr size_type find_first_not_of(const charT * s, size_type pos, size_type n) const
		{
			return view().find_first_not_of(s, pos, n);
		}

		constexpr size_type find_first_not_of(const charT * s, size_type pos = 0) const
		{
			return view().find_first_not_of(s, pos);
		}

		[[nodiscard]] constexpr size_type find_last_not_of(string_view_type s, size_type pos = npos) const AZO_NOEXCEPT
		{
			return view().find_last_not_of(s, pos);
		}

		[[nodiscard]] constexpr size_type find_last_not_of(charT c, size_type pos = npos) const AZO_NOEXCEPT
		{
			return view().find_last_not_of(c, pos);
		}

		constexpr size_type find_last_not_of(const charT * s, size_type pos, size_type n) const
		{
			return view().find_last_not_of(s, pos, n);
		}

		constexpr size_type find_last_not_of(const charT * s, size_type pos = npos) const
		{
			return view().find_last_not_of(s, pos);
		}

	private:
		[[nodiscard]] constexpr string_view_type view() const AZO_NOEXCEPT
		{
			return string_view_type{ m_data, m_size };
		}

		const_pointer m_data;
		size_type m_size;
	};

	// type_identity_t on one side lets a literal or c-string convert.
	template <class charT, class traits>
	constexpr bool operator==(basic_c_string_view<charT, traits> lhs, std::type_identity_t<basic_c_string_view<charT, traits>> rhs) AZO_NOEXCEPT
	{
		return static_cast<std::basic_string_view<charT, traits>>(lhs) == static_cast<std::basic_string_view<charT, traits>>(rhs);
	}

	template <class charT, class traits>
	constexpr auto operator<=>(basic_c_string_view<charT, traits> lhs, std::type_identity_t<basic_c_string_view<charT, traits>> rhs) AZO_NOEXCEPT
	{
		return static_cast<std::basic_string_view<charT, traits>>(lhs) <=> static_cast<std::basic_string_view<charT, traits>>(rhs);
	}

	template <class charT, class traits>
	std::basic_ostream<charT, traits> & operator<<(std::basic_ostream<charT, traits> & os, basic_c_string_view<charT, traits> str)
	{
		return os << static_cast<std::basic_string_view<charT, traits>>(str);
	}

	using c_string_view		= basic_c_string_view<char>;
	using u8_c_string_view	= basic_c_string_view<char8_t>;
	using u16_c_string_view = basic_c_string_view<char16_t>;
	using u32_c_string_view = basic_c_string_view<char32_t>;
	using wc_string_view	= basic_c_string_view<wchar_t>;

	inline namespace literals
	{
		inline namespace cstring_view_literals
		{
			constexpr c_string_view operator""_csv(const char * str, std::size_t len) AZO_NOEXCEPT
			{
				return { str, len };
			}

			constexpr u8_c_string_view operator""_csv(const char8_t * str, std::size_t len) AZO_NOEXCEPT
			{
				return { str, len };
			}

			constexpr u16_c_string_view operator""_csv(const char16_t * str, std::size_t len) AZO_NOEXCEPT
			{
				return { str, len };
			}

			constexpr u32_c_string_view operator""_csv(const char32_t * str, std::size_t len) AZO_NOEXCEPT
			{
				return { str, len };
			}

			constexpr wc_string_view operator""_csv(const wchar_t * str, std::size_t len) AZO_NOEXCEPT
			{
				return { str, len };
			}
		} // namespace cstring_view_literals
	} // namespace literals
} // namespace azo

namespace std
{
	// A user type must specialize enable_view and enable_borrowed_range here.
	// NOLINTNEXTLINE(bugprone-std-namespace-modification)
	namespace ranges
	{
		template <class charT, class traits>
		constexpr bool enable_view<azo::basic_c_string_view<charT, traits>> = true;

		template <class charT, class traits>
		constexpr bool enable_borrowed_range<azo::basic_c_string_view<charT, traits>> = true;
	} // namespace ranges

	template <>
	struct hash<azo::c_string_view>
	{
		std::size_t operator()(const azo::c_string_view & sv) const AZO_NOEXCEPT
		{
			return std::hash<std::string_view>{}(sv);
		}
	};

	template <>
	struct hash<azo::u8_c_string_view>
	{
		std::size_t operator()(const azo::u8_c_string_view & sv) const AZO_NOEXCEPT
		{
			return std::hash<std::u8string_view>{}(sv);
		}
	};

	template <>
	struct hash<azo::u16_c_string_view>
	{
		std::size_t operator()(const azo::u16_c_string_view & sv) const AZO_NOEXCEPT
		{
			return std::hash<std::u16string_view>{}(sv);
		}
	};

	template <>
	struct hash<azo::u32_c_string_view>
	{
		std::size_t operator()(const azo::u32_c_string_view & sv) const AZO_NOEXCEPT
		{
			return std::hash<std::u32string_view>{}(sv);
		}
	};

	template <>
	struct hash<azo::wc_string_view>
	{
		std::size_t operator()(const azo::wc_string_view & sv) const AZO_NOEXCEPT
		{
			return std::hash<std::wstring_view>{}(sv);
		}
	};

	template <class charT, class traits>
	struct formatter<azo::basic_c_string_view<charT, traits>, charT>
	{
		constexpr auto parse(basic_format_parse_context<charT> & context)
		{
			return m_svFormatter.parse(context);
		}

		template <class Out>
		auto format(azo::basic_c_string_view<charT, traits> csv, basic_format_context<Out, charT> & context) const
		{
			return m_svFormatter.format(csv, context);
		}

	private:
		formatter<basic_string_view<charT, traits>, charT> m_svFormatter;
	};
} // namespace std
