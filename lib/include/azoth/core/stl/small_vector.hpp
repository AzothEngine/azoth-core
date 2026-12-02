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
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/stl/aligned_storage.hpp"
#include "azoth/core/stl/allocator.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <ranges>
#include <span>
#include <type_traits>
#include <utility>
#include <version>

namespace azo
{
	template <class T, std::size_t InlineCapacity = 4>
	class small_vector
	{
		static_assert(std::is_object_v<T> && !std::is_const_v<T> && !std::is_volatile_v<T>);
		static_assert(InlineCapacity <= static_cast<std::size_t>((std::numeric_limits<std::ptrdiff_t>::max)()) / sizeof(T));
		static constexpr bool NothrowRelocation = std::is_nothrow_constructible_v<T, decltype(std::move_if_noexcept(std::declval<T &>()))>;

	public:
		using value_type			 = T;
		using size_type				 = std::size_t;
		using difference_type		 = std::ptrdiff_t;
		using reference				 = T &;
		using const_reference		 = const T &;
		using pointer				 = T *;
		using const_pointer			 = const T *;
		using iterator				 = T *;
		using const_iterator		 = const T *;
		using reverse_iterator		 = std::reverse_iterator<iterator>;
		using const_reverse_iterator = std::reverse_iterator<const_iterator>;

		small_vector() AZO_NOEXCEPT : m_elements(inlineData()) {}

		explicit small_vector(const size_type count) : small_vector()
		{
			resize(count);
		}

		small_vector(const size_type count, const T & value) : small_vector()
		{
			resize(count, value);
		}

		template <std::input_iterator InputIt, std::sentinel_for<InputIt> Sentinel>
		small_vector(InputIt first, Sentinel last) : small_vector()
		{
			for (auto && element : std::ranges::subrange(first, last))
			{
				emplace_back(AZO_FWD(element));
			}
		}

		small_vector(std::initializer_list<T> values) : small_vector(values.begin(), values.end()) {}

		small_vector(const small_vector & other)
		requires std::is_copy_constructible_v<T>
			: small_vector()
		{
			reserve(other.size());
			for (const T & element : other)
			{
				emplace_back(element);
			}
		}

		small_vector(const small_vector &)
		requires(!std::is_copy_constructible_v<T>)
		= delete;

		small_vector(small_vector && other) AZO_NOEXCEPT_COND(InlineCapacity == 0 || NothrowRelocation) : small_vector()
		{
			moveFrom(other);
		}

#if defined(__cpp_lib_containers_ranges) && __cpp_lib_containers_ranges >= 202202L
		template <std::ranges::input_range Range>
		small_vector([[maybe_unused]] std::from_range_t tag, Range && values) : small_vector()
		{
			append_range(AZO_FWD(values));
		}
#endif

		~small_vector()
		{
			clear();
			releaseHeap();
		}

		small_vector & operator=(const small_vector & other)
		requires std::is_copy_constructible_v<T>
		{
			if (this != &other)
			{
				small_vector replacement(other);
				*this = std::move(replacement);
			}

			return *this;
		}

		small_vector & operator=(const small_vector &)
		requires(!std::is_copy_constructible_v<T>)
		= delete;

		small_vector & operator=(small_vector && other) AZO_NOEXCEPT_COND(InlineCapacity == 0 || NothrowRelocation)
		{
			if (this != &other)
			{
				clear();
				releaseHeap();
				moveFrom(other);
			}

			return *this;
		}

		small_vector & operator=(std::initializer_list<T> values)
		{
			assign(values.begin(), values.end());

			return *this;
		}

		[[nodiscard]] iterator begin() AZO_NOEXCEPT
		{
			return m_elements;
		}

		[[nodiscard]] const_iterator begin() const AZO_NOEXCEPT
		{
			return m_elements;
		}

		[[nodiscard]] const_iterator cbegin() const AZO_NOEXCEPT
		{
			return begin();
		}

		[[nodiscard]] iterator end() AZO_NOEXCEPT
		{
			return storageAt(m_size);
		}

		[[nodiscard]] const_iterator end() const AZO_NOEXCEPT
		{
			return storageAt(m_size);
		}

		[[nodiscard]] const_iterator cend() const AZO_NOEXCEPT
		{
			return end();
		}

		[[nodiscard]] reverse_iterator rbegin() AZO_NOEXCEPT
		{
			return reverse_iterator(end());
		}

		[[nodiscard]] const_reverse_iterator rbegin() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(end());
		}

		[[nodiscard]] const_reverse_iterator crbegin() const AZO_NOEXCEPT
		{
			return rbegin();
		}

		[[nodiscard]] reverse_iterator rend() AZO_NOEXCEPT
		{
			return reverse_iterator(begin());
		}

		[[nodiscard]] const_reverse_iterator rend() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(begin());
		}

		[[nodiscard]] const_reverse_iterator crend() const AZO_NOEXCEPT
		{
			return rend();
		}

		[[nodiscard]] pointer data() AZO_NOEXCEPT
		{
			return m_elements;
		}

		[[nodiscard]] const_pointer data() const AZO_NOEXCEPT
		{
			return m_elements;
		}

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_size == 0;
		}

		[[nodiscard]] size_type size() const AZO_NOEXCEPT
		{
			return m_size;
		}

		[[nodiscard]] size_type capacity() const AZO_NOEXCEPT
		{
			return m_capacity;
		}

		[[nodiscard]] static constexpr size_type max_size() AZO_NOEXCEPT
		{
			return static_cast<size_type>((std::numeric_limits<difference_type>::max)()) / sizeof(T);
		}

		[[nodiscard]] bool is_inline() const AZO_NOEXCEPT
		{
			return m_elements == inlineData();
		}

		[[nodiscard]] reference operator[](size_type index) AZO_NOEXCEPT
		{
			return elements().subspan(index).front();
		}

		[[nodiscard]] const_reference operator[](size_type index) const AZO_NOEXCEPT
		{
			return elements().subspan(index).front();
		}

		[[nodiscard]] reference at(size_type index)
		{
			AZO_ENFORCE(index < m_size, "small_vector index out of range", index, m_size);

			return elements().subspan(index).front();
		}

		[[nodiscard]] const_reference at(size_type index) const
		{
			AZO_ENFORCE(index < m_size, "small_vector index out of range", index, m_size);

			return elements().subspan(index).front();
		}

		[[nodiscard]] reference front() AZO_NOEXCEPT
		{
			return elements().front();
		}

		[[nodiscard]] const_reference front() const AZO_NOEXCEPT
		{
			return elements().front();
		}

		[[nodiscard]] reference back() AZO_NOEXCEPT
		{
			return elements().back();
		}

		[[nodiscard]] const_reference back() const AZO_NOEXCEPT
		{
			return elements().back();
		}

		void reserve(size_type count)
		{
			AZO_ENFORCE(count <= max_size(), "small_vector capacity exceeded", count, max_size());

			if (count > m_capacity)
			{
				relocate(count);
			}
		}

		void shrink_to_fit()
		{
			if (!is_inline() && m_size < m_capacity)
			{
				relocate(m_size <= InlineCapacity ? InlineCapacity : m_size);
			}
		}

		void clear() AZO_NOEXCEPT
		{
			while (m_size != 0)
			{
				std::destroy_at(storageAt(--m_size));
			}
		}

		void pop_back() AZO_NOEXCEPT
		{
			std::destroy_at(storageAt(--m_size));
		}

		template <class... Args>
		reference emplace_back(Args &&... args)
		{
			if (m_size < m_capacity)
			{
				T * inserted = std::ranges::construct_at(storageAt(m_size), AZO_FWD(args)...);
				++m_size;
				return *inserted;
			}

			const size_type grownCapacity = growth(1);
			pointer grown				  = static_cast<T *>(heap_allocator{}.allocate(grownCapacity * sizeof(T), alignof(T)));
			const std::span grownStorage{ grown, grownCapacity };
			size_type constructed = 0;
			bool appended		  = false;

#if AZOTH_COMPILER_EXCEPTIONS
			try
#endif
			{
				std::ranges::construct_at(grownStorage.subspan(m_size).data(), AZO_FWD(args)...);
				appended = true;

				for (T & element : elements())
				{
					std::ranges::construct_at(grownStorage.subspan(constructed).data(), std::move_if_noexcept(element));
					++constructed;
				}
			}
#if AZOTH_COMPILER_EXCEPTIONS
			catch (...)
			{
				if (appended)
				{
					std::destroy_at(grownStorage.subspan(m_size).data());
				}

				std::destroy_n(grown, constructed);
				heap_allocator{}.deallocate(grown, grownCapacity * sizeof(T), alignof(T));

				throw;
			}
#endif

			const size_type previousSize = m_size;
			clear();
			releaseHeap();
			m_elements = grown;
			m_capacity = grownCapacity;
			m_size	   = previousSize + 1;

			return back();
		}

		void push_back(const T & value)
		{
			emplace_back(value);
		}

		void push_back(T && value)
		{
			emplace_back(std::move(value));
		}

		template <class... Args>
		iterator emplace(const_iterator position, Args &&... args)
		{
			const size_type index = offset(position);
			if (index == m_size)
			{
				emplace_back(AZO_FWD(args)...);
				return storageAt(index);
			}

			T inserted(AZO_FWD(args)...);
			emplace_back(std::move_if_noexcept(back()));

			for (size_type shifted = m_size - 2; shifted > index; --shifted)
			{
				assignElement(elements().subspan(shifted).front(), elements().subspan(shifted - 1).front());
			}

			assignElement(elements().subspan(index).front(), inserted);

			return storageAt(index);
		}

		iterator insert(const_iterator position, const T & value)
		{
			return emplace(position, value);
		}

		iterator insert(const_iterator position, T && value)
		{
			return emplace(position, std::move(value));
		}

		iterator insert(const_iterator position, size_type count, const T & value)
		{
			const size_type index = offset(position);
			checkGrowth(count);
			small_vector<T, 0> inserted(count, value);

			return insertStaged(index, inserted);
		}

		template <std::input_iterator InputIt, std::sentinel_for<InputIt> Sentinel>
		iterator insert(const_iterator position, InputIt first, Sentinel last)
		{
			const size_type index = offset(position);
			small_vector<T, 0> inserted(first, last);

			return insertStaged(index, inserted);
		}

		iterator insert(const_iterator position, std::initializer_list<T> values)
		{
			return insert(position, values.begin(), values.end());
		}

		template <std::ranges::input_range Range>
		iterator insert_range(const_iterator position, Range && values)
		{
			const size_type index = offset(position);
			small_vector<T, 0> inserted;
			for (auto && element : AZO_FWD(values))
			{
				inserted.emplace_back(AZO_FWD(element));
			}

			return insertStaged(index, inserted);
		}

		template <std::ranges::input_range Range>
		void append_range(Range && values)
		{
			insert_range(cend(), AZO_FWD(values));
		}

		iterator erase(const_iterator position)
		{
			return erase(position, std::ranges::next(position));
		}

		iterator erase(const const_iterator first, const const_iterator last)
		{
			const size_type index	= offset(first);
			const size_type removed = offset(last) - index;
			if (removed != 0)
			{
				for (size_type shifted = index; shifted + removed < m_size; ++shifted)
				{
					assignElement(elements().subspan(shifted).front(), elements().subspan(shifted + removed).front());
				}

				for (size_type count = 0; count < removed; ++count)
				{
					pop_back();
				}
			}

			return storageAt(index);
		}

		void resize(const size_type count)
		{
			if (count <= m_size)
			{
				while (m_size > count)
				{
					pop_back();
				}

				return;
			}

			reserve(count);
			const size_type previousSize = m_size;

#if AZOTH_COMPILER_EXCEPTIONS
			try
#endif
			{
				while (m_size < count)
				{
					emplace_back();
				}
			}
#if AZOTH_COMPILER_EXCEPTIONS
			catch (...)
			{
				while (m_size > previousSize)
				{
					pop_back();
				}

				throw;
			}
#endif
		}

		void resize(const size_type count, const T & value)
		{
			if (count <= m_size)
			{
				while (m_size > count)
				{
					pop_back();
				}

				return;
			}

			checkGrowth(count - m_size);
			T copied(value);
			reserve(count);
			const size_type previousSize = m_size;
#if AZOTH_COMPILER_EXCEPTIONS
			try
#endif
			{
				while (m_size < count)
				{
					emplace_back(copied);
				}
			}
#if AZOTH_COMPILER_EXCEPTIONS
			catch (...)
			{
				while (m_size > previousSize)
				{
					pop_back();
				}

				throw;
			}
#endif
		}

		void assign(size_type count, const T & value)
		{
			small_vector replacement(count, value);
			*this = std::move(replacement);
		}

		template <std::input_iterator InputIt, std::sentinel_for<InputIt> Sentinel>
		void assign(InputIt first, Sentinel last)
		{
			small_vector replacement(first, last);
			*this = std::move(replacement);
		}

		void assign(std::initializer_list<T> values)
		{
			assign(values.begin(), values.end());
		}

		template <std::ranges::input_range Range>
		void assign_range(Range && values)
		{
			small_vector replacement;
			for (auto && element : AZO_FWD(values))
			{
				replacement.emplace_back(AZO_FWD(element));
			}

			*this = std::move(replacement);
		}

		void swap(small_vector & other) AZO_NOEXCEPT_COND(InlineCapacity == 0 || NothrowRelocation)
		{
			if (this == &other)
			{
				return;
			}

			if (!is_inline() && !other.is_inline())
			{
				std::ranges::swap(m_elements, other.m_elements);
				std::ranges::swap(m_size, other.m_size);
				std::ranges::swap(m_capacity, other.m_capacity);

				return;
			}

			small_vector moved(std::move(*this));
			*this = std::move(other);
			other = std::move(moved);
		}

		friend void swap(small_vector & left, small_vector & right) AZO_NOEXCEPT_EXPR(left.swap(right))
		{
			left.swap(right);
		}

		friend bool operator==(const small_vector & left, const small_vector & right)
		{
			return std::ranges::equal(left, right);
		}

		friend auto operator<=>(const small_vector & left, const small_vector & right)
		{
			return std::lexicographical_compare_three_way(left.begin(), left.end(), right.begin(), right.end());
		}

	private:
		[[nodiscard]] std::span<T> elements() AZO_NOEXCEPT
		{
			return { m_elements, m_size };
		}

		[[nodiscard]] std::span<const T> elements() const AZO_NOEXCEPT
		{
			return { m_elements, m_size };
		}

		[[nodiscard]] pointer storageAt(size_type index) AZO_NOEXCEPT
		{
			return std::span{ m_elements, m_capacity }.subspan(index).data();
		}

		[[nodiscard]] const_pointer storageAt(size_type index) const AZO_NOEXCEPT
		{
			return std::span{ m_elements, m_capacity }.subspan(index).data();
		}

		using inline_storage = aligned_storage<InlineCapacity == 0 ? 1 : sizeof(T) * InlineCapacity, alignof(T)>;

		struct empty_storage
		{
		};

		[[nodiscard]] pointer inlineData() AZO_NOEXCEPT
		{
			if constexpr (InlineCapacity == 0)
			{
				return nullptr;
			}
			else
			{
				// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Aligned bytes hold the constructed inline elements.
				return reinterpret_cast<pointer>(m_inline.data);
			}
		}

		[[nodiscard]] const_pointer inlineData() const AZO_NOEXCEPT
		{
			if constexpr (InlineCapacity == 0)
			{
				return nullptr;
			}
			else
			{
				// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Aligned bytes hold the constructed inline elements.
				return reinterpret_cast<const_pointer>(m_inline.data);
			}
		}

		[[nodiscard]] size_type offset(const_iterator position) const AZO_NOEXCEPT
		{
			return position == cbegin() ? 0 : static_cast<size_type>(position - cbegin());
		}

		void checkGrowth(const size_type count) const
		{
			AZO_ENFORCE(count <= max_size() - m_size, "small_vector capacity exceeded", count, max_size() - m_size);
		}

		[[nodiscard]] size_type growth(const size_type count) const
		{
			checkGrowth(count);
			const size_type doubled = m_capacity > max_size() / 2 ? max_size() : m_capacity * 2;

			return (std::ranges::max)(m_size + count, doubled);
		}

		void releaseHeap() AZO_NOEXCEPT
		{
			if (!is_inline())
			{
				heap_allocator{}.deallocate(m_elements, m_capacity * sizeof(T), alignof(T));
			}

			m_elements = inlineData();
			m_capacity = InlineCapacity;
		}

		void relocate(size_type count)
		{
			const bool toInline = count == InlineCapacity;
			pointer replacement = toInline ? inlineData() : static_cast<T *>(heap_allocator{}.allocate(count * sizeof(T), alignof(T)));
			const std::span replacementStorage{ replacement, count };
			size_type constructed = 0;

#if AZOTH_COMPILER_EXCEPTIONS
			try
#endif
			{
				for (T & element : elements())
				{
					std::ranges::construct_at(replacementStorage.subspan(constructed).data(), std::move_if_noexcept(element));
					++constructed;
				}
			}
#if AZOTH_COMPILER_EXCEPTIONS
			catch (...)
			{
				std::destroy_n(replacement, constructed);
				if (!toInline)
				{
					heap_allocator{}.deallocate(replacement, count * sizeof(T), alignof(T));
				}

				throw;
			}
#endif

			const size_type previousSize = m_size;
			clear();
			releaseHeap();
			m_elements = replacement;
			m_capacity = count;
			m_size	   = previousSize;
		}

		void moveFrom(small_vector & other)
		{
			if (!other.is_inline())
			{
				m_elements = std::exchange(other.m_elements, other.inlineData());
				m_size	   = std::exchange(other.m_size, 0);
				m_capacity = std::exchange(other.m_capacity, InlineCapacity);
			}
			else
			{
				for (T & element : other)
				{
					emplace_back(std::move_if_noexcept(element));
				}

				other.clear();
			}
		}

		static void assignElement(T & target, T & source)
		{
			if constexpr (std::is_nothrow_move_assignable_v<T> || !std::is_copy_assignable_v<T>)
			{
				target = std::move(source);
			}
			else
			{
				target = source;
			}
		}

		iterator insertStaged(size_type index, small_vector<T, 0> & inserted)
		{
			const size_type count = inserted.size();
			if (count == 0)
			{
				return storageAt(index);
			}

			const size_type previousSize = m_size;
			const size_type tail		 = previousSize - index;

			if (count > m_capacity - m_size)
			{
				reserve(growth(count));
			}

#if AZOTH_COMPILER_EXCEPTIONS
			try
#endif
			{
				if (count <= tail)
				{
					for (T & element : elements().subspan(previousSize - count, count))
					{
						emplace_back(std::move_if_noexcept(element));
					}
				}
				else
				{
					for (T & element : std::span{ inserted.data(), count }.subspan(tail))
					{
						emplace_back(std::move_if_noexcept(element));
					}

					for (T & element : elements().subspan(index, tail))
					{
						emplace_back(std::move_if_noexcept(element));
					}
				}
			}
#if AZOTH_COMPILER_EXCEPTIONS
			catch (...)
			{
				while (m_size > previousSize)
				{
					pop_back();
				}

				throw;
			}
#endif

			if (count <= tail)
			{
				for (size_type moved = previousSize - count; moved > index; --moved)
				{
					assignElement(elements().subspan(moved + count - 1).front(), elements().subspan(moved - 1).front());
				}
			}

			for (size_type moved = 0; moved < (std::ranges::min)(count, tail); ++moved)
			{
				assignElement(elements().subspan(index + moved).front(), std::span{ inserted.data(), count }.subspan(moved).front());
			}

			return storageAt(index);
		}

		[[no_unique_address]] std::conditional_t<InlineCapacity == 0, empty_storage, inline_storage> m_inline;
		pointer m_elements;
		size_type m_size	 = 0;
		size_type m_capacity = InlineCapacity;
	};
} // namespace azo
