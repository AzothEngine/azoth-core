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

#include "azoth/base/attr/no_inline.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/base/pp/unlikely.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/stl/__detail/string_find.hpp"
#include "azoth/core/stl/allocator.hpp"
#include "azoth/core/stl/bits.hpp"
#include "azoth/core/stl/compressed_pair.hpp"
#include "azoth/core/stl/unchecked_access.hpp"

#include <algorithm>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

// NOLINTBEGIN(*-pro-bounds-pointer-arithmetic,*-pro-type-union-access)
namespace azo
{
	namespace detail_stl
	{
		struct string_literal
		{
			explicit string_literal() = default;
		};

		inline constexpr string_literal StringLiteral{};
	} // namespace detail_stl

	template <class Allocator = heap_allocator>
	class basic_string
	{
	public:
		using value_type			 = char;
		using traits_type			 = std::char_traits<char>;
		using allocator_type		 = Allocator;
		using size_type				 = std::size_t;
		using difference_type		 = std::ptrdiff_t;
		using reference				 = char &;
		using const_reference		 = const char &;
		using pointer				 = char *;
		using const_pointer			 = const char *;
		using iterator				 = char *;
		using const_iterator		 = const char *;
		using reverse_iterator		 = std::reverse_iterator<iterator>;
		using const_reverse_iterator = std::reverse_iterator<const_iterator>;
		using length_type			 = std::uint32_t;

		static constexpr size_type npos				= static_cast<size_type>(-1); // NOLINT(readability-identifier-naming): mirrors std::string::npos
		static constexpr length_type InlineCapacity = 23;
		static constexpr std::size_t MaxLength		= (std::numeric_limits<length_type>::max)() - 1;

		constexpr basic_string() AZO_NOEXCEPT
		requires std::is_default_constructible_v<Allocator>
			: m_capacityAllocator(InlineCapacity, Allocator())
		{
		}

		constexpr explicit basic_string(const Allocator & allocator) AZO_NOEXCEPT : m_capacityAllocator(InlineCapacity, allocator) {}

		constexpr basic_string(const char * text, const Allocator & allocator = Allocator()) // NOLINT(*-explicit-*)
			: basic_string(text, traits_type::length(text), allocator)
		{
		}

		constexpr basic_string(const char * text, size_type count, const Allocator & allocator = Allocator()) : basic_string(allocator)
		{
			assign(text, count);
		}

		constexpr explicit basic_string(std::string_view text, const Allocator & allocator = Allocator()) : basic_string(text.data(), text.size(), allocator) {}

		constexpr basic_string(size_type count, char value, const Allocator & allocator = Allocator()) : basic_string(allocator)
		{
			assign(count, value);
		}

		constexpr basic_string(std::initializer_list<char> values, const Allocator & allocator = Allocator())
			: basic_string(values.begin(), values.size(), allocator)
		{
		}

		basic_string(std::nullptr_t) = delete;

		/**
		 * \brief Borrows a null-terminated literal that must outlive every copy. Prefer the _str literal operator.
		 */
		constexpr basic_string(detail_stl::string_literal /*tag*/, const char * literal, size_type count) AZO_NOEXCEPT
		requires std::is_default_constructible_v<Allocator>
			: m_length(checkedLength(count)),
			  m_capacityAllocator(length_type{ 0 }, Allocator())
		{
			m_storage.pointer = const_cast<char *>(literal); // NOLINT(*-const-cast)
		}

		constexpr basic_string(const basic_string & other) : basic_string(other, copyAllocator(other)) {}

		constexpr basic_string(const basic_string & other, const Allocator & allocator) : basic_string(allocator)
		{
			if (!other.isHeap())
			{
				copyRepresentation(other);
			}
			else
			{
				assign(other.data(), other.size());
			}
		}

		constexpr basic_string(basic_string && other) AZO_NOEXCEPT : m_capacityAllocator(InlineCapacity, std::move(other.m_capacityAllocator.second()))
		{
			steal(other);
		}

		constexpr ~basic_string()
		{
			releaseHeap();
		}

		constexpr basic_string & operator=(const basic_string & other)
		{
			if (this != &other)
			{
				if (other.isHeap())
				{
					assign(other.data(), other.size());
				}
				else
				{
					releaseHeap();
					copyRepresentation(other);
				}
			}

			return *this;
		}

		constexpr basic_string & operator=(basic_string && other) AZO_NOEXCEPT
		{
			if (this == &other)
			{
				return *this;
			}

			if (AllocatorAlwaysEqual || get_allocator() == other.get_allocator())
			{
				releaseHeap();
				steal(other);
			}
			else if constexpr (!AllocatorAlwaysEqual)
			{
				*this = static_cast<const basic_string &>(other);
				other.clear();
			}

			return *this;
		}

		constexpr basic_string & operator=(std::string_view text)
		{
			assign(text.data(), text.size());

			return *this;
		}

		constexpr basic_string & operator=(const char * text)
		{
			assign(text, traits_type::length(text));

			return *this;
		}

		constexpr basic_string & operator=(char value)
		{
			assign(1, value);

			return *this;
		}

		basic_string & operator=(std::nullptr_t) = delete;

		constexpr basic_string & assign(const char * text, size_type count)
		{
			const length_type length = checkedLength(count);
			char * destination		 = nullptr;
			if (getCapacity() != 0 && length <= getCapacity())
			{
				destination = writableData();
				traits_type::move(destination, text, length);
			}
			else if (length <= InlineCapacity)
			{
				// Only a borrowed string gets here so there is no heap buffer to free.
				destination = becomeInline();
				traits_type::copy(destination, text, length);
			}
			else
			{
				const length_type capacity = roundCapacity(length);
				destination				   = allocate(capacity);
				traits_type::copy(destination, text, length);
				releaseHeap();
				becomeHeap(destination, capacity);
			}

			azo::unchecked_access(destination, length) = '\0';
			m_length			= length;

			return *this;
		}

		constexpr basic_string & assign(std::string_view text)
		{
			return assign(text.data(), text.size());
		}

		constexpr basic_string & assign(size_type count, char value)
		{
			const length_type length = checkedLength(count);
			clear();
			reserve(length);
			char * destination = writableData();
			traits_type::assign(destination, length, value);
			azo::unchecked_access(destination, length) = '\0';
			m_length			= length;

			return *this;
		}

		[[nodiscard]] constexpr const Allocator & get_allocator() const AZO_NOEXCEPT
		{
			return m_capacityAllocator.second();
		}

		[[nodiscard]] constexpr const char * data() const AZO_NOEXCEPT
		{
			return isInline() ? std::data(m_storage.chars) : m_storage.pointer;
		}

		[[nodiscard]] constexpr char * data()
		{
			makeWritable();

			return writableData();
		}

		[[nodiscard]] constexpr const char * c_str() const AZO_NOEXCEPT
		{
			return data();
		}

		[[nodiscard]] constexpr std::string_view view() const AZO_NOEXCEPT
		{
			return { data(), m_length };
		}

		constexpr operator std::string_view() const AZO_NOEXCEPT // NOLINT(*-explicit-*)
		{
			return view();
		}

		[[nodiscard]] constexpr size_type size() const AZO_NOEXCEPT
		{
			return m_length;
		}

		[[nodiscard]] constexpr size_type length() const AZO_NOEXCEPT
		{
			return m_length;
		}

		[[nodiscard]] constexpr bool empty() const AZO_NOEXCEPT
		{
			return m_length == 0;
		}

		[[nodiscard]] constexpr size_type capacity() const AZO_NOEXCEPT
		{
			return isBorrowed() ? m_length : getCapacity();
		}

		[[nodiscard]] static constexpr size_type max_size() AZO_NOEXCEPT
		{
			return MaxLength;
		}

		[[nodiscard]] constexpr const char & operator[](size_type index) const AZO_NOEXCEPT
		{
			AZO_ASSERT(index <= m_length, "string index out of range", index, m_length);

			return azo::unchecked_access(data(), index);
		}

		[[nodiscard]] constexpr char & operator[](size_type index)
		{
			AZO_ASSERT(index < m_length, "string index out of range", index, m_length);

			return azo::unchecked_access(data(), index);
		}

		[[nodiscard]] constexpr const char & front() const AZO_NOEXCEPT
		{
			AZO_ASSERT(m_length != 0, "front on an empty string");

			return azo::unchecked_access(data(), 0);
		}

		[[nodiscard]] constexpr char & front()
		{
			AZO_ASSERT(m_length != 0, "front on an empty string");

			return azo::unchecked_access(data(), 0);
		}

		[[nodiscard]] constexpr const char & back() const AZO_NOEXCEPT
		{
			AZO_ASSERT(m_length != 0, "back on an empty string");

			return azo::unchecked_access(data(), m_length - 1);
		}

		[[nodiscard]] constexpr char & back()
		{
			AZO_ASSERT(m_length != 0, "back on an empty string");

			return azo::unchecked_access(data(), m_length - 1);
		}

		[[nodiscard]] constexpr const_iterator begin() const AZO_NOEXCEPT
		{
			return data();
		}

		[[nodiscard]] constexpr iterator begin()
		{
			return data();
		}

		[[nodiscard]] constexpr const_iterator cbegin() const AZO_NOEXCEPT
		{
			return data();
		}

		[[nodiscard]] constexpr const_iterator end() const AZO_NOEXCEPT
		{
			return data() + m_length;
		}

		[[nodiscard]] constexpr iterator end()
		{
			return data() + m_length;
		}

		[[nodiscard]] constexpr const_iterator cend() const AZO_NOEXCEPT
		{
			return data() + m_length;
		}

		[[nodiscard]] constexpr const_reverse_iterator rbegin() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(end());
		}

		[[nodiscard]] constexpr reverse_iterator rbegin()
		{
			return reverse_iterator(end());
		}

		[[nodiscard]] constexpr const_reverse_iterator rend() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(begin());
		}

		[[nodiscard]] constexpr reverse_iterator rend()
		{
			return reverse_iterator(begin());
		}

		constexpr void reserve(size_type count)
		{
			const length_type requested = checkedLength(count);
			if (getCapacity() == 0 || requested > getCapacity())
			{
				reallocate((std::max)(requested, m_length));
			}
		}

		constexpr void shrink_to_fit()
		{
			if (isHeap() && roundCapacity(m_length) < getCapacity())
			{
				reallocate(m_length);
			}
		}

		constexpr void clear() AZO_NOEXCEPT
		{
			if (isBorrowed())
			{
				becomeInline();
			}

			azo::unchecked_access(writableData(), 0) = '\0';
			m_length		  = 0;
		}

		constexpr void push_back(char value)
		{
			if (AZO_UNLIKELY(m_length >= getCapacity()))
			{
				grow(std::size_t{ m_length } + 1);
			}

			char * destination		  = writableData();
			azo::unchecked_access(destination, m_length)	 = value;
			azo::unchecked_access(destination, m_length + 1) = '\0';
			++m_length;
		}

		constexpr void pop_back()
		{
			AZO_ASSERT(m_length != 0, "pop_back on an empty string");
			makeWritable();
			azo::unchecked_access(writableData(), --m_length) = '\0';
		}

		constexpr basic_string & append(const char * text, size_type count)
		{
			const length_type length = checkedLength(std::size_t{ m_length } + count);
			if (getCapacity() != 0 && length <= getCapacity())
			{
				char * destination = writableData();
				traits_type::copy(destination + m_length, text, count);
				azo::unchecked_access(destination, length) = '\0';
				m_length			= length;
				return *this;
			}

			return appendReallocating(text, count, length);
		}

		constexpr basic_string & append(std::string_view text)
		{
			return append(text.data(), text.size());
		}

		constexpr basic_string & append(size_type count, char value)
		{
			const length_type length = checkedLength(std::size_t{ m_length } + count);
			if (getCapacity() == 0 || length > getCapacity())
			{
				grow(length);
			}

			char * destination = writableData();
			traits_type::assign(destination + m_length, count, value);
			azo::unchecked_access(destination, length) = '\0';
			m_length			= length;

			return *this;
		}

		constexpr basic_string & operator+=(std::string_view text)
		{
			return append(text.data(), text.size());
		}

		constexpr basic_string & operator+=(const char * text)
		{
			return append(text, traits_type::length(text));
		}

		constexpr basic_string & operator+=(char value)
		{
			push_back(value);

			return *this;
		}

		constexpr void resize(size_type count, char value = '\0')
		{
			if (count > m_length)
			{
				append(count - m_length, value);
			}
			else if (count < m_length)
			{
				makeWritable();
				m_length				 = static_cast<length_type>(count);
				azo::unchecked_access(writableData(), m_length) = '\0';
			}
		}

		/**
		 * \brief The operation writes up to count bytes and returns the new length.
		 */
		template <class Operation>
		constexpr void resize_and_overwrite(size_type count, Operation operation)
		{
			reserve(count);
			char * destination = writableData();
			const auto written = static_cast<size_type>(std::move(operation)(destination, count));
			AZO_ASSERT(written <= count, "resize_and_overwrite wrote past its count", written, count);

			m_length			  = static_cast<length_type>(written);
			azo::unchecked_access(destination, m_length) = '\0';
		}

		constexpr basic_string & replace(size_type position, size_type count, std::string_view text)
		{
			AZO_ASSERT(position <= m_length, "string replace position out of range", position, m_length);
			count						= std::min<size_type>(count, m_length - position);
			const length_type length	= checkedLength(std::size_t{ m_length } - count + text.size());
			const char * const existing = std::as_const(*this).data();
			bool aliases				= true;

			if !consteval
			{
				aliases = std::less_equal<>{}(existing, text.data()) && std::less<>{}(text.data(), existing + m_length + 1);
			}

			if (getCapacity() != 0 && length <= getCapacity() && !aliases)
			{
				char * destination = writableData();
				traits_type::move(destination + position + text.size(), destination + position + count, m_length - position - count + 1);
				traits_type::copy(destination + position, text.data(), text.size());
				m_length = length;
				return *this;
			}

			basic_string rebuilt(get_allocator());
			rebuilt.reserve(length > getCapacity() ? grownCapacity(length) : length);
			rebuilt.append(existing, position);
			rebuilt.append(text);
			rebuilt.append(existing + position + count, m_length - position - count);
			swap(rebuilt);

			return *this;
		}

		constexpr basic_string & insert(size_type position, std::string_view text)
		{
			return replace(position, 0, text);
		}

		constexpr basic_string & erase(size_type position = 0, size_type count = npos)
		{
			AZO_ASSERT(position <= m_length, "string erase position out of range", position, m_length);

			count = std::min<size_type>(count, m_length - position);
			if (count == 0)
			{
				return *this;
			}

			makeWritable();
			char * destination = writableData();
			traits_type::move(destination + position, destination + position + count, m_length - position - count + 1);
			m_length -= static_cast<length_type>(count);

			return *this;
		}

		/**
		 * \brief Borrows suffixes of borrowed literals because they share the terminator.
		 */
		[[nodiscard]] constexpr basic_string substr(size_type position = 0, size_type count = npos) const
		{
			AZO_ASSERT(position <= m_length, "substr position out of range", position, m_length);

			count = std::min<size_type>(count, m_length - position);
			if (isBorrowed() && position + count == m_length)
			{
				basic_string suffix(*this);
				suffix.m_storage.pointer += position;
				suffix.m_length = static_cast<length_type>(count);
				return suffix;
			}

			return basic_string(data() + position, count, copyAllocator(*this));
		}

		[[nodiscard]] constexpr size_type find(std::string_view needle, size_type position = 0) const AZO_NOEXCEPT
		{
			if (position > m_length)
			{
				return npos;
			}

			return offset(position, detail_stl::string_find::find(data() + position, m_length - position, needle.data(), needle.size()));
		}

		[[nodiscard]] constexpr size_type find(char needle, size_type position = 0) const AZO_NOEXCEPT
		{
			if (position >= m_length)
			{
				return npos;
			}

			return offset(position, detail_stl::string_find::find_byte(data() + position, m_length - position, needle));
		}

		[[nodiscard]] constexpr size_type rfind(std::string_view needle, size_type position = npos) const AZO_NOEXCEPT
		{
			if (needle.size() > m_length)
			{
				return npos;
			}

			const size_type lastStart = std::min<size_type>(position, m_length - needle.size());

			return detail_stl::string_find::rfind(data(), lastStart + needle.size(), needle.data(), needle.size());
		}

		[[nodiscard]] constexpr size_type rfind(char needle, size_type position = npos) const AZO_NOEXCEPT
		{
			if (m_length == 0)
			{
				return npos;
			}

			return detail_stl::string_find::rfind_byte(data(), std::min<size_type>(position, m_length - 1) + 1, needle);
		}

		[[nodiscard]] constexpr size_type find_first_of(std::string_view members, size_type position = 0) const AZO_NOEXCEPT
		{
			if (members.size() == 1)
			{
				return find(members.front(), position);
			}

			return findSet(members, position, true);
		}

		[[nodiscard]] constexpr size_type find_first_of(char member, size_type position = 0) const AZO_NOEXCEPT
		{
			return find(member, position);
		}

		[[nodiscard]] constexpr size_type find_first_not_of(std::string_view members, size_type position = 0) const AZO_NOEXCEPT
		{
			return findSet(members, position, false);
		}

		[[nodiscard]] constexpr size_type find_first_not_of(char member, size_type position = 0) const AZO_NOEXCEPT
		{
			return findSet(std::string_view(&member, 1), position, false);
		}

		[[nodiscard]] constexpr size_type find_last_of(std::string_view members, size_type position = npos) const AZO_NOEXCEPT
		{
			if (members.size() == 1)
			{
				return rfind(members.front(), position);
			}

			return rfindSet(members, position, true);
		}

		[[nodiscard]] constexpr size_type find_last_of(char member, size_type position = npos) const AZO_NOEXCEPT
		{
			return rfind(member, position);
		}

		[[nodiscard]] constexpr size_type find_last_not_of(std::string_view members, size_type position = npos) const AZO_NOEXCEPT
		{
			return rfindSet(members, position, false);
		}

		[[nodiscard]] constexpr size_type find_last_not_of(char member, size_type position = npos) const AZO_NOEXCEPT
		{
			return rfindSet(std::string_view(&member, 1), position, false);
		}

		[[nodiscard]] constexpr bool contains(std::string_view needle) const AZO_NOEXCEPT
		{
			return find(needle) != npos;
		}

		[[nodiscard]] constexpr bool contains(char needle) const AZO_NOEXCEPT
		{
			return find(needle) != npos;
		}

		[[nodiscard]] constexpr bool starts_with(std::string_view prefix) const AZO_NOEXCEPT
		{
			return view().starts_with(prefix);
		}

		[[nodiscard]] constexpr bool starts_with(char prefix) const AZO_NOEXCEPT
		{
			return m_length != 0 && azo::unchecked_access(data(), 0) == prefix;
		}

		[[nodiscard]] constexpr bool ends_with(std::string_view suffix) const AZO_NOEXCEPT
		{
			return view().ends_with(suffix);
		}

		[[nodiscard]] constexpr bool ends_with(char suffix) const AZO_NOEXCEPT
		{
			return m_length != 0 && azo::unchecked_access(data(), m_length - 1) == suffix;
		}

		[[nodiscard]] constexpr int compare(std::string_view other) const AZO_NOEXCEPT
		{
			return view().compare(other);
		}

		constexpr void swap(basic_string & other) AZO_NOEXCEPT
		{
			if (this == &other)
			{
				return;
			}

			if (AllocatorAlwaysEqual || get_allocator() == other.get_allocator())
			{
				std::swap(m_storage, other.m_storage);
				std::swap(m_length, other.m_length);
				std::swap(m_capacityAllocator.first(), other.m_capacityAllocator.first());
			}
			else if constexpr (!AllocatorAlwaysEqual)
			{
				basic_string held(*this, get_allocator());
				*this = other;
				other = held;
			}
		}

		friend constexpr void swap(basic_string & left, basic_string & right) AZO_NOEXCEPT
		{
			left.swap(right);
		}

		[[nodiscard]] friend constexpr bool operator==(const basic_string & left, const basic_string & right) AZO_NOEXCEPT
		{
			return left.view() == right.view();
		}

		[[nodiscard]] friend constexpr bool operator==(const basic_string & left, std::string_view right) AZO_NOEXCEPT
		{
			return left.view() == right;
		}

		[[nodiscard]] friend constexpr std::strong_ordering operator<=>(const basic_string & left, const basic_string & right) AZO_NOEXCEPT
		{
			return left.view() <=> right.view();
		}

		[[nodiscard]] friend constexpr std::strong_ordering operator<=>(const basic_string & left, std::string_view right) AZO_NOEXCEPT
		{
			return left.view() <=> right;
		}

		[[nodiscard]] friend constexpr bool operator==(const basic_string & left, const char * right) AZO_NOEXCEPT
		{
			return left.view() == std::string_view(right);
		}

		[[nodiscard]] friend constexpr std::strong_ordering operator<=>(const basic_string & left, const char * right) AZO_NOEXCEPT
		{
			return left.view() <=> std::string_view(right);
		}

		[[nodiscard]] friend constexpr basic_string operator+(const basic_string & left, std::string_view right)
		{
			basic_string joined(copyAllocator(left));
			joined.reserve(left.size() + right.size());
			joined.append(left.view());
			joined.append(right);

			return joined;
		}

		[[nodiscard]] friend constexpr basic_string operator+(basic_string && left, std::string_view right)
		{
			left.append(right);

			return std::move(left);
		}

		[[nodiscard]] friend constexpr basic_string operator+(const basic_string & left, const basic_string & right)
		{
			return left + right.view();
		}

		[[nodiscard]] friend constexpr basic_string operator+(basic_string && left, const basic_string & right)
		{
			return std::move(left) + right.view();
		}

		[[nodiscard]] friend constexpr basic_string operator+(const basic_string & left, const char * right)
		{
			return left + std::string_view(right);
		}

		[[nodiscard]] friend constexpr basic_string operator+(basic_string && left, const char * right)
		{
			return std::move(left) + std::string_view(right);
		}

		[[nodiscard]] friend constexpr basic_string operator+(const char * left, const basic_string & right)
		{
			return std::string_view(left) + right;
		}

		[[nodiscard]] friend constexpr basic_string operator+(std::string_view left, const basic_string & right)
		{
			basic_string joined(copyAllocator(right));
			joined.reserve(left.size() + right.size());
			joined.append(left);
			joined.append(right.view());

			return joined;
		}

		[[nodiscard]] friend constexpr basic_string operator+(const basic_string & left, char right)
		{
			basic_string joined(copyAllocator(left));
			joined.reserve(left.size() + 1);
			joined.append(left.view());
			joined.push_back(right);

			return joined;
		}

	private:
		union storage
		{
			char * pointer;
			char chars[InlineCapacity + 1]{}; // NOLINT(*-avoid-c-arrays)
		};

		static constexpr bool AllocatorAlwaysEqual = std::is_empty_v<Allocator>;

		[[nodiscard]] static constexpr length_type checkedLength(std::size_t length)
		{
			AZO_ENFORCE(length <= MaxLength, "string length overflow", length);

			return static_cast<length_type>(length);
		}

		// Include the terminator when rounding the allocation size.
		[[nodiscard]] static constexpr length_type roundCapacity(length_type length) AZO_NOEXCEPT
		{
			const std::size_t rounded = align_up(std::size_t{ length } + 1, 16) - 1;

			return static_cast<length_type>(std::min<std::size_t>(rounded, MaxLength));
		}

		[[nodiscard]] constexpr length_type grownCapacity(std::size_t required) const
		{
			const length_type minimum = checkedLength(required);
			const std::size_t doubled = (std::size_t{ getCapacity() } * 2) + 1;

			return roundCapacity(static_cast<length_type>(std::clamp<std::size_t>(doubled, minimum, MaxLength)));
		}

		[[nodiscard]] static constexpr Allocator copyAllocator(const basic_string & other)
		{
			if constexpr (std::is_default_constructible_v<Allocator>)
			{
				return Allocator();
			}
			else
			{
				return other.get_allocator();
			}
		}

		[[nodiscard]] constexpr length_type getCapacity() const AZO_NOEXCEPT
		{
			return m_capacityAllocator.first();
		}

		[[nodiscard]] constexpr bool isBorrowed() const AZO_NOEXCEPT
		{
			return getCapacity() == 0;
		}

		[[nodiscard]] constexpr bool isInline() const AZO_NOEXCEPT
		{
			return getCapacity() == InlineCapacity;
		}

		[[nodiscard]] constexpr bool isHeap() const AZO_NOEXCEPT
		{
			return getCapacity() > InlineCapacity;
		}

		[[nodiscard]] constexpr char * writableData() AZO_NOEXCEPT
		{
			return isInline() ? std::data(m_storage.chars) : m_storage.pointer;
		}

		[[nodiscard]] constexpr size_type offset(size_type position, size_type found) const AZO_NOEXCEPT
		{
			return found == npos ? npos : position + found;
		}

		[[nodiscard]] constexpr size_type findSet(std::string_view members, size_type position, bool wanted) const AZO_NOEXCEPT
		{
			if (position >= m_length)
			{
				return npos;
			}

			const detail_stl::string_find::byte_set set(members);

			return offset(position, detail_stl::string_find::find_in_set(data() + position, m_length - position, set, wanted));
		}

		[[nodiscard]] constexpr size_type rfindSet(std::string_view members, size_type position, bool wanted) const AZO_NOEXCEPT
		{
			if (m_length == 0)
			{
				return npos;
			}

			const detail_stl::string_find::byte_set set(members);

			return detail_stl::string_find::rfind_in_set(data(), std::min<size_type>(position, m_length - 1) + 1, set, wanted);
		}

		[[nodiscard]] constexpr char * allocate(length_type capacity)
		{
			if consteval
			{
				char * buffer = std::allocator<char>{}.allocate(std::size_t{ capacity } + 1);
				for (std::size_t index = 0; index <= capacity; ++index)
				{
					std::construct_at(buffer + index);
				}

				return buffer;
			}

			return static_cast<char *>(m_capacityAllocator.second().allocate(std::size_t{ capacity } + 1, 1));
		}

		constexpr void deallocate(char * buffer, length_type capacity) AZO_NOEXCEPT
		{
			if consteval
			{
				std::allocator<char>{}.deallocate(buffer, std::size_t{ capacity } + 1);
			}
			else
			{
				m_capacityAllocator.second().deallocate(buffer, std::size_t{ capacity } + 1, 1);
			}
		}

		constexpr char * becomeInline() AZO_NOEXCEPT
		{
			m_storage.chars[0]			= '\0';
			m_capacityAllocator.first() = InlineCapacity;

			return std::data(m_storage.chars);
		}

		constexpr void becomeHeap(char * buffer, length_type capacity) AZO_NOEXCEPT
		{
			m_storage.pointer			= buffer;
			m_capacityAllocator.first() = capacity;
		}

		constexpr void releaseHeap() AZO_NOEXCEPT
		{
			if (isHeap())
			{
				deallocate(m_storage.pointer, getCapacity());
				becomeInline();
				m_length = 0;
			}
		}

		constexpr void copyRepresentation(const basic_string & other) AZO_NOEXCEPT
		{
			m_storage					= other.m_storage;
			m_length					= other.m_length;
			m_capacityAllocator.first() = other.getCapacity();
		}

		constexpr void steal(basic_string & other) AZO_NOEXCEPT
		{
			copyRepresentation(other);
			other.becomeInline();
			other.m_length = 0;
		}

		constexpr void makeWritable()
		{
			if (AZO_UNLIKELY(isBorrowed()))
			{
				reallocate(m_length);
			}
		}

		constexpr void grow(std::size_t required)
		{
			reallocate(grownCapacity(required));
		}

		AZO_ATTR_NOINLINE constexpr void reallocate(length_type capacity)
		{
			const char * const existing = std::as_const(*this).data();

			if (capacity <= InlineCapacity)
			{
				if (isInline())
				{
					return;
				}

				char * const heapBuffer		   = isHeap() ? m_storage.pointer : nullptr;
				const length_type heapCapacity = getCapacity();
				const storage held			   = m_storage;
				char * destination			   = becomeInline();
				traits_type::copy(destination, held.pointer, m_length + std::size_t{ 1 });

				if (heapBuffer != nullptr)
				{
					deallocate(heapBuffer, heapCapacity);
				}

				return;
			}

			capacity		   = roundCapacity(capacity);
			char * destination = allocate(capacity);
			traits_type::copy(destination, existing, m_length);
			azo::unchecked_access(destination, m_length) = '\0';

			if (isHeap())
			{
				deallocate(m_storage.pointer, getCapacity());
			}

			becomeHeap(destination, capacity);
		}

		AZO_ATTR_NOINLINE constexpr basic_string & appendReallocating(const char * text, size_type count, length_type length)
		{
			const length_type capacity = length <= InlineCapacity ? InlineCapacity : grownCapacity(length);
			if (capacity == InlineCapacity)
			{
				// Only a borrowed string is below inline capacity. Its literal outlives the copy.
				const char * const literal = m_storage.pointer;
				char * destination		   = becomeInline();
				traits_type::copy(destination, literal, m_length);
				traits_type::copy(destination + m_length, text, count);
				azo::unchecked_access(destination, length) = '\0';
				m_length			= length;
				return *this;
			}

			char * destination = allocate(capacity);
			traits_type::copy(destination, std::as_const(*this).data(), m_length);
			traits_type::copy(destination + m_length, text, count);
			azo::unchecked_access(destination, length) = '\0';

			if (isHeap())
			{
				deallocate(m_storage.pointer, getCapacity());
			}

			becomeHeap(destination, capacity);
			m_length = length;

			return *this;
		}

		storage m_storage;
		length_type m_length = 0;
		compressed_pair<length_type, Allocator> m_capacityAllocator;
	};

	using string = basic_string<>;

	static_assert(sizeof(string) == 32);

	inline namespace literals
	{
		inline namespace string_literals
		{
			// Borrows the literal instead of copying it. Mutating the result copies it first.
			[[nodiscard]] constexpr string operator""_str(const char * text, std::size_t length) AZO_NOEXCEPT
			{
				return string(detail_stl::StringLiteral, text, length);
			}
		} // namespace string_literals
	} // namespace literals
} // namespace azo

template <class Allocator>
struct std::hash<azo::basic_string<Allocator>>
{
	[[nodiscard]] std::size_t operator()(const azo::basic_string<Allocator> & text) const AZO_NOEXCEPT
	{
		return std::hash<std::string_view>{}(text.view());
	}
};

// NOLINTEND(*-pro-bounds-pointer-arithmetic,*-pro-type-union-access)
