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
#include "azoth/core/stl/array.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <span>
#include <type_traits>
#include <utility>
#include <version>

namespace azo
{
	namespace detail_inplace_vector
	{
		template <class T, std::size_t Capacity, bool = (Capacity != 0 && std::is_trivially_default_constructible_v<T> && std::is_trivially_destructible_v<T>)>
		struct storage
		{
			aligned_storage<sizeof(T) * (Capacity == 0 ? 1 : Capacity), alignof(T)> bytes{};

			constexpr storage() AZO_NOEXCEPT = default;

			[[nodiscard]] constexpr T * data() AZO_NOEXCEPT
			{
				return reinterpret_cast<T *>(bytes.data); // NOLINT(*-pro-type-reinterpret-cast): Aligned bytes hold the constructed elements.
			}

			[[nodiscard]] constexpr const T * data() const AZO_NOEXCEPT
			{
				// NOLINTNEXTLINE(*-pro-type-reinterpret-cast): Aligned bytes hold the constructed elements.
				return reinterpret_cast<const T *>(bytes.data);
			}
		};

		template <class T, std::size_t Capacity>
		struct storage<T, Capacity, true>
		{
			azo::array<T, Capacity> values;

			// NOLINTNEXTLINE(modernize-use-equals-default): User-provided construction leaves unused typed slots uninitialized.
			constexpr storage() AZO_NOEXCEPT {}

			[[nodiscard]] constexpr T * data() AZO_NOEXCEPT
			{
				return values.data();
			}

			[[nodiscard]] constexpr const T * data() const AZO_NOEXCEPT
			{
				return values.data();
			}
		};

		template <class T>
		struct storage<T, 0, false>
		{
			[[nodiscard]] constexpr T * data() AZO_NOEXCEPT
			{
				return nullptr;
			}

			[[nodiscard]] constexpr const T * data() const AZO_NOEXCEPT
			{
				return nullptr;
			}
		};
	} // namespace detail_inplace_vector

	template <class T, std::size_t Capacity>
	class inplace_vector
	{
		static_assert(std::is_object_v<T> && !std::is_const_v<T> && !std::is_volatile_v<T>);
		static_assert(std::is_destructible_v<T>);

	public:
		using value_type			 = T;
		using size_type				 = std::size_t;
		using difference_type		 = std::ptrdiff_t;
		using reference				 = T &;
		using const_reference		 = const T &;
		using pointer				 = T *;
		using const_pointer			 = const T *;
		using iterator				 = pointer;
		using const_iterator		 = const_pointer;
		using reverse_iterator		 = std::reverse_iterator<iterator>;
		using const_reverse_iterator = std::reverse_iterator<const_iterator>;

		constexpr inplace_vector() AZO_NOEXCEPT = default;

		explicit constexpr inplace_vector(const size_type count)
		{
#if AZOTH_COMPILER_EXCEPTIONS
			try
			{
				resize(count);
			}
			catch (...)
			{
				clear();
				throw;
			}

#else
			resize(count);
#endif
		}

		constexpr inplace_vector(const size_type count, const T & value)
		{
#if AZOTH_COMPILER_EXCEPTIONS
			try
			{
				checkGrowth(count, 0);
				while (m_size < count)
				{
					emplace_back(value);
				}
			}
			catch (...)
			{
				clear();
				throw;
			}

#else

			checkGrowth(count, 0);
			while (m_size < count)
			{
				emplace_back(value);
			}

#endif

		}

		template <std::input_iterator InputIt>
		requires(!std::integral<InputIt>)
		constexpr inplace_vector(InputIt first, InputIt last)
		{
#if AZOTH_COMPILER_EXCEPTIONS
			try
			{
				append(first, last);
			}
			catch (...)
			{
				clear();
				throw;
			}

#else
			append(first, last);
#endif

		}

		constexpr inplace_vector(std::initializer_list<T> values) : inplace_vector(values.begin(), values.end()) {}

#if defined(__cpp_lib_containers_ranges) && __cpp_lib_containers_ranges >= 202202L
		template <std::ranges::input_range Range>
		constexpr inplace_vector([[maybe_unused]] std::from_range_t tag, Range && values)
		{
	#if AZOTH_COMPILER_EXCEPTIONS
			try
			{
				append_range(AZO_FWD(values));
			}
			catch (...)
			{
				clear();
				throw;
			}
	#else
			append_range(AZO_FWD(values));
	#endif
		}
#endif

		constexpr inplace_vector(const inplace_vector & other)
		requires std::is_copy_constructible_v<T>
			: inplace_vector(other.begin(), other.end())
		{
		}

		inplace_vector(const inplace_vector &)
		requires(!std::is_copy_constructible_v<T>)
		= delete;

		constexpr inplace_vector(inplace_vector && other) AZO_NOEXCEPT_COND(std::is_nothrow_move_constructible_v<T>)
		{
#if AZOTH_COMPILER_EXCEPTIONS
			if constexpr (std::is_nothrow_move_constructible_v<T>)
			{
				append(std::make_move_iterator(other.begin()), std::make_move_iterator(other.end()));
			}
			else
			{
				try
				{
					append(std::make_move_iterator(other.begin()), std::make_move_iterator(other.end()));
				}
				catch (...)
				{
					clear();
					throw;
				}
			}
#else
			append(std::make_move_iterator(other.begin()), std::make_move_iterator(other.end()));
#endif

			other.clear();
		}

		constexpr ~inplace_vector()
		{
			clear();
		}

		constexpr inplace_vector & operator=(const inplace_vector & other)
		requires std::is_copy_constructible_v<T>
		{
			if (this != &other)
			{
				assign(other.begin(), other.end());
			}

			return *this;
		}

		constexpr inplace_vector & operator=(inplace_vector && other) AZO_NOEXCEPT_COND(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T>)
		{
			if (this != &other)
			{
				clear();
				append(std::make_move_iterator(other.begin()), std::make_move_iterator(other.end()));
				other.clear();
			}

			return *this;
		}

		constexpr inplace_vector & operator=(std::initializer_list<T> values)
		{
			assign(values.begin(), values.end());

			return *this;
		}

		constexpr void assign(const size_type count, const T & value)
		{
			checkGrowth(count, 0);
			inplace_vector replacement;
			for (size_type index = 0; index < count; ++index)
			{
				replacement.emplace_back(value);
			}

			assignStaged(replacement);
		}

		template <std::input_iterator InputIt>
		requires(!std::integral<InputIt>)
		constexpr void assign(InputIt first, InputIt last)
		{
			inplace_vector replacement(first, last);
			assignStaged(replacement);
		}

		constexpr void assign(std::initializer_list<T> values)
		{
			assign(values.begin(), values.end());
		}

		template <std::ranges::input_range Range>
		constexpr void assign_range(Range && values)
		{
			inplace_vector replacement;
			replacement.append_range(AZO_FWD(values));
			assignStaged(replacement);
		}

		[[nodiscard]] constexpr iterator begin() AZO_NOEXCEPT
		{
			return data();
		}

		[[nodiscard]] constexpr const_iterator begin() const AZO_NOEXCEPT
		{
			return data();
		}

		[[nodiscard]] constexpr const_iterator cbegin() const AZO_NOEXCEPT
		{
			return begin();
		}

		[[nodiscard]] constexpr iterator end() AZO_NOEXCEPT
		{
			return storageAt(m_size);
		}

		[[nodiscard]] constexpr const_iterator end() const AZO_NOEXCEPT
		{
			return storageAt(m_size);
		}

		[[nodiscard]] constexpr const_iterator cend() const AZO_NOEXCEPT
		{
			return end();
		}

		[[nodiscard]] constexpr reverse_iterator rbegin() AZO_NOEXCEPT
		{
			return reverse_iterator(end());
		}

		[[nodiscard]] constexpr const_reverse_iterator rbegin() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(end());
		}

		[[nodiscard]] constexpr const_reverse_iterator crbegin() const AZO_NOEXCEPT
		{
			return rbegin();
		}

		[[nodiscard]] constexpr reverse_iterator rend() AZO_NOEXCEPT
		{
			return reverse_iterator(begin());
		}

		[[nodiscard]] constexpr const_reverse_iterator rend() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(begin());
		}

		[[nodiscard]] constexpr const_reverse_iterator crend() const AZO_NOEXCEPT
		{
			return rend();
		}

		[[nodiscard]] constexpr bool empty() const AZO_NOEXCEPT
		{
			return m_size == 0;
		}

		[[nodiscard]] constexpr size_type size() const AZO_NOEXCEPT
		{
			return m_size;
		}

		[[nodiscard]] static constexpr size_type max_size() AZO_NOEXCEPT
		{
			return Capacity;
		}

		[[nodiscard]] static constexpr size_type capacity() AZO_NOEXCEPT
		{
			return Capacity;
		}

		static constexpr void reserve(const size_type requested)
		{
			AZO_ENFORCE(requested <= Capacity, "inplace_vector capacity exceeded", requested, Capacity);
		}

		static constexpr void shrink_to_fit() AZO_NOEXCEPT {}

		[[nodiscard]] constexpr reference operator[](size_type index) AZO_NOEXCEPT
		{
			return elements().subspan(index).front();
		}

		[[nodiscard]] constexpr const_reference operator[](size_type index) const AZO_NOEXCEPT
		{
			return elements().subspan(index).front();
		}

		[[nodiscard]] constexpr reference at(size_type index)
		{
			AZO_ENFORCE(index < m_size, "inplace_vector index out of range", index, m_size);

			return elements().subspan(index).front();
		}

		[[nodiscard]] constexpr const_reference at(size_type index) const
		{
			AZO_ENFORCE(index < m_size, "inplace_vector index out of range", index, m_size);

			return elements().subspan(index).front();
		}

		[[nodiscard]] constexpr reference front() AZO_NOEXCEPT
		{
			return elements().front();
		}

		[[nodiscard]] constexpr const_reference front() const AZO_NOEXCEPT
		{
			return elements().front();
		}

		[[nodiscard]] constexpr reference back() AZO_NOEXCEPT
		{
			return elements().back();
		}

		[[nodiscard]] constexpr const_reference back() const AZO_NOEXCEPT
		{
			return elements().back();
		}

		[[nodiscard]] constexpr pointer data() AZO_NOEXCEPT
		{
			return m_storage.data();
		}

		[[nodiscard]] constexpr const_pointer data() const AZO_NOEXCEPT
		{
			return m_storage.data();
		}

		constexpr void clear() AZO_NOEXCEPT
		{
			while (m_size != 0)
			{
				std::destroy_at(storageAt(--m_size));
			}
		}

		template <class... Args>
		constexpr reference emplace_back(Args &&... args)
		{
			checkGrowth(1);
			pointer element = storageAt(m_size);
			std::ranges::construct_at(element, AZO_FWD(args)...);
			++m_size;

			return *element;
		}

		constexpr void push_back(const T & value)
		{
			emplace_back(value);
		}

		constexpr void push_back(T && value)
		{
			emplace_back(std::move(value));
		}

		constexpr void pop_back() AZO_NOEXCEPT
		{
			std::destroy_at(storageAt(--m_size));
		}

		template <class... Args>
		constexpr iterator emplace(const_iterator position, Args &&... args)
		{
			const auto index = static_cast<size_type>(position - cbegin());
			checkGrowth(1);

			if (index == m_size)
			{
				emplace_back(AZO_FWD(args)...);
			}
			else
			{
				T inserted(AZO_FWD(args)...);
				emplace_back(std::move(back()));
				std::ranges::move_backward(storageAt(index), storageAt(m_size - 2), storageAt(m_size - 1));
				elements().subspan(index).front() = std::move(inserted);
			}

			return storageAt(index);
		}

		constexpr iterator insert(const_iterator position, const T & value)
		{
			return emplace(position, value);
		}

		constexpr iterator insert(const_iterator position, T && value)
		{
			return emplace(position, std::move(value));
		}

		constexpr iterator insert(const_iterator position, const size_type count, const T & value)
		{
			const auto index = static_cast<size_type>(position - cbegin());
			checkGrowth(count);
			inplace_vector inserted;
			for (size_type offset = 0; offset < count; ++offset)
			{
				inserted.emplace_back(value);
			}

			return insertStaged(index, inserted);
		}

		template <std::input_iterator InputIt>
		requires(!std::integral<InputIt>)
		constexpr iterator insert(const_iterator position, InputIt first, InputIt last)
		{
			const auto index = static_cast<size_type>(position - cbegin());
			inplace_vector inserted(first, last);

			return insertStaged(index, inserted);
		}

		constexpr iterator insert(const const_iterator position, std::initializer_list<T> values)
		{
			return insert(position, values.begin(), values.end());
		}

		template <std::ranges::input_range Range>
		constexpr iterator insert_range(const_iterator position, Range && values)
		{
			const auto index = static_cast<size_type>(position - cbegin());
			inplace_vector inserted;
			inserted.append_range(AZO_FWD(values));

			return insertStaged(index, inserted);
		}

		constexpr iterator erase(const_iterator position)
		{
			return erase(position, std::ranges::next(position));
		}

		constexpr iterator erase(const_iterator first, const_iterator last)
		{
			const auto index   = static_cast<size_type>(first - cbegin());
			const auto removed = static_cast<size_type>(last - first);
			if (removed != 0)
			{
				std::ranges::move(elements().subspan(index + removed), storageAt(index));
				for (size_type count = 0; count < removed; ++count)
				{
					pop_back();
				}
			}

			return storageAt(index);
		}

		constexpr void resize(const size_type count)
		{
			if (count < m_size)
			{
				while (m_size > count)
				{
					pop_back();
				}
			}
			else
			{
				checkGrowth(count - m_size);
				while (m_size < count)
				{
					emplace_back();
				}
			}
		}

		constexpr void resize(const size_type count, const T & value)
		{
			if (count < m_size)
			{
				while (m_size > count)
				{
					pop_back();
				}
			}
			else
			{
				checkGrowth(count - m_size);
				while (m_size < count)
				{
					emplace_back(value);
				}
			}
		}

		template <std::ranges::input_range Range>
		constexpr void append_range(Range && values)
		{
			if constexpr (std::ranges::sized_range<Range>)
			{
				checkGrowth(static_cast<size_type>(std::ranges::size(values)));
			}

			for (auto && value : AZO_FWD(values))
			{
				emplace_back(AZO_FWD(value));
			}
		}

		constexpr void swap(inplace_vector & other) AZO_NOEXCEPT_COND(std::is_nothrow_swappable_v<T> && std::is_nothrow_move_constructible_v<T>)
		{
			const size_type common = (std::ranges::min)(m_size, other.m_size);
			std::ranges::swap_ranges(elements().first(common), other.elements().first(common));
			if (m_size > other.m_size)
			{
				for (T & element : elements().subspan(common))
				{
					other.emplace_back(std::move(element));
				}

				while (m_size > common)
				{
					pop_back();
				}
			}
			else
			{
				for (T & element : other.elements().subspan(common))
				{
					emplace_back(std::move(element));
				}

				while (other.m_size > common)
				{
					other.pop_back();
				}
			}
		}

		friend constexpr void swap(inplace_vector & left, inplace_vector & right) AZO_NOEXCEPT_EXPR(left.swap(right))
		{
			left.swap(right);
		}

		friend constexpr bool operator==(const inplace_vector & left, const inplace_vector & right)
		{
			return std::ranges::equal(left, right);
		}

		friend constexpr auto operator<=>(const inplace_vector & left, const inplace_vector & right)
		{
			return std::lexicographical_compare_three_way(left.begin(), left.end(), right.begin(), right.end());
		}

	private:
		[[nodiscard]] constexpr std::span<T> elements() AZO_NOEXCEPT
		{
			return { data(), m_size };
		}

		[[nodiscard]] constexpr std::span<const T> elements() const AZO_NOEXCEPT
		{
			return { data(), m_size };
		}

		[[nodiscard]] constexpr pointer storageAt(size_type index) AZO_NOEXCEPT
		{
			return std::span{ data(), Capacity }.subspan(index).data();
		}

		[[nodiscard]] constexpr const_pointer storageAt(size_type index) const AZO_NOEXCEPT
		{
			return std::span{ data(), Capacity }.subspan(index).data();
		}

		constexpr void assignStaged(inplace_vector & replacement)
		{
			const size_type common = (std::ranges::min)(m_size, replacement.m_size);
			if constexpr (std::is_move_constructible_v<T> && std::is_move_assignable_v<T>)
			{
				std::ranges::move(replacement.elements().first(common), begin());

				for (T & element : replacement.elements().subspan(common))
				{
					emplace_back(std::move(element));
				}
			}
			else
			{
				std::ranges::copy(replacement.elements().first(common), begin());

				for (const T & element : replacement.elements().subspan(common))
				{
					emplace_back(element);
				}
			}

			while (m_size > replacement.m_size)
			{
				pop_back();
			}
		}

		constexpr iterator insertStaged(size_type index, inplace_vector & inserted)
		{
			checkGrowth(inserted.size());
			const size_type oldSize = m_size;
			append(std::make_move_iterator(inserted.begin()), std::make_move_iterator(inserted.end()));
			std::ranges::rotate(storageAt(index), storageAt(oldSize), end());

			return storageAt(index);
		}

		static constexpr void checkGrowth(const size_type count, const size_type current)
		{
			AZO_ENFORCE(count <= Capacity - current, "inplace_vector capacity exceeded", count, Capacity - current);
		}

		constexpr void checkGrowth(const size_type count) const
		{
			checkGrowth(count, m_size);
		}

		template <std::input_iterator InputIt>
		constexpr void append(InputIt first, InputIt last)
		{
			for (auto && element : std::ranges::subrange(first, last))
			{
				emplace_back(AZO_FWD(element));
			}
		}

		detail_inplace_vector::storage<T, Capacity> m_storage;
		size_type m_size = 0;
	};
} // namespace azo
