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

#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/base/pp/restrict.hpp"
#include "azoth/base/pp/unlikely.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/stl/scope_exit.hpp"
#include "azoth/core/stl/unchecked_access.hpp"

#include <cstddef>
#include <cstring>
#include <memory>
#include <type_traits>
#include <utility>

// NOLINTBEGIN(*-pro-bounds-pointer-arithmetic)
namespace azo::detail_stl
{
	template <class T>
	inline constexpr bool is_trivially_relocatable_v = std::is_trivially_copyable_v<T>;

	// libc++ marks types it memcpy-relocates (such as std::string) but not under ASan.
	template <class T>
	requires std::is_same_v<typename T::__trivially_relocatable, T>
	inline constexpr bool is_trivially_relocatable_v<T> = true;

	template <class T>
	constexpr void destruct_or_ignore(T * first, std::size_t count) AZO_NOEXCEPT
	{
		if constexpr (!std::is_trivially_destructible_v<T>)
		{
			std::destroy_n(first, count);
		}
	}

	template <class T, class Construct>
	constexpr void construct_elements_n(T * first, std::size_t count, Construct construct)
	{
		std::size_t constructed = 0;
		auto unwind				= make_scope_exit(
			[&] AZO_NOEXCEPT
			{
				destruct_or_ignore(first, constructed);
			});

		for (; constructed < count; ++constructed)
		{
			construct(first + constructed, constructed);
		}

		unwind.release();
	}

	template <class T>
	constexpr void value_construct_n(T * first, std::size_t count)
	{
		if !consteval
		{
			if constexpr (std::is_scalar_v<T> && !std::is_member_pointer_v<T>)
			{
				if (count != 0)
				{
					std::memset(first, 0, count * sizeof(T));
				}

				return;
			}
		}

		construct_elements_n(first, count,
			[](T * element, std::size_t)
			{
				std::construct_at(element);
			});
	}

	template <class T>
	constexpr void fill_construct_n(T * first, std::size_t count, const T & value)
	{
		construct_elements_n(first, count,
			[&value](T * element, std::size_t)
			{
				std::construct_at(element, value);
			});
	}

	template <class T>
	constexpr void copy_construct_n(T * AZO_RESTRICT destination, const T * AZO_RESTRICT source, std::size_t count)
	{
		if !consteval
		{
			if constexpr (std::is_trivially_copyable_v<T>)
			{
				if (count != 0)
				{
					std::memcpy(destination, source, count * sizeof(T));
				}

				return;
			}
		}

		construct_elements_n(destination,
			count,
			[source](T * element, std::size_t index)
			{
				std::construct_at(element, azo::unchecked_access(source, index));
			});
	}

	template <class T>
	constexpr void move_construct_n(T * AZO_RESTRICT destination, T * AZO_RESTRICT source, std::size_t count)
	{
		if !consteval
		{
			if constexpr (std::is_trivially_copyable_v<T>)
			{
				if (count != 0)
				{
					std::memcpy(destination, source, count * sizeof(T));
				}

				return;
			}
		}

		construct_elements_n(destination,
			count,
			[source](T * element, std::size_t index)
			{
				std::construct_at(element, std::move(azo::unchecked_access(source, index)));
			});
	}

	template <class T>
	constexpr void copy_assign_n(T * AZO_RESTRICT destination, const T * AZO_RESTRICT source, std::size_t count)
	{
		if !consteval
		{
			if constexpr (std::is_trivially_copyable_v<T>)
			{
				if (count != 0)
				{
					std::memcpy(destination, source, count * sizeof(T));
				}

				return;
			}
		}

		for (std::size_t i = 0; i < count; ++i)
		{
			azo::unchecked_access(destination, i) = azo::unchecked_access(source, i);
		}
	}

	template <class T>
	constexpr void move_assign_n(T * AZO_RESTRICT destination, T * AZO_RESTRICT source, std::size_t count)
	{
		if !consteval
		{
			if constexpr (std::is_trivially_copyable_v<T>)
			{
				if (count != 0)
				{
					std::memcpy(destination, source, count * sizeof(T));
				}

				return;
			}
		}

		for (std::size_t i = 0; i < count; ++i)
		{
			azo::unchecked_access(destination, i) = std::move(azo::unchecked_access(source, i));
		}
	}

	template <class T>
	constexpr void relocate_n(T * AZO_RESTRICT destination, T * AZO_RESTRICT source, std::size_t count)
	{
		if !consteval
		{
			if constexpr (is_trivially_relocatable_v<T>)
			{
				if (count != 0)
				{
					std::memcpy(static_cast<void *>(destination), static_cast<const void *>(source), count * sizeof(T));
				}

				return;
			}
		}

		construct_elements_n(destination,
			count,
			[source](T * element, std::size_t index)
			{
				std::construct_at(element, std::move_if_noexcept(azo::unchecked_access(source, index)));
			});

		destruct_or_ignore(source, count);
	}

	template <class T, class Storage>
	class vector_base : public Storage
	{
	public:
		using base_type		  = Storage;
		using this_type		  = vector_base;
		using value_type	  = T;
		using size_type		  = std::size_t;
		using iterator		  = T *;
		using const_iterator  = const T *;
		using pointer		  = T *;
		using const_pointer	  = const T *;
		using reference		  = T &;
		using const_reference = const T &;
		using length_type	  = base_type::length_type;

		using base_type::base_type;

		[[nodiscard]] constexpr T & at(std::size_t i)
		{
			AZO_ENFORCE(i < m_length, "vector::at index out of range", i, m_length);
			this->assume_separate_buffer();

			return m_data[i];
		}

		[[nodiscard]] constexpr const T & at(std::size_t i) const
		{
			AZO_ENFORCE(i < m_length, "vector::at index out of range", i, m_length);

			return m_data[i];
		}

		[[nodiscard]] constexpr T & back() AZO_NOEXCEPT
		{
			AZO_ASSERT(m_length > 0, "vector::back on empty vector");
			this->assume_separate_buffer();

			return azo::unchecked_access(m_data, m_length - 1);
		}

		[[nodiscard]] constexpr const T & back() const AZO_NOEXCEPT
		{
			AZO_ASSERT(m_length > 0, "vector::back on empty vector");

			return azo::unchecked_access(m_data, m_length - 1);
		}

		[[nodiscard]] constexpr iterator begin() AZO_NOEXCEPT
		{
			return m_data;
		}

		[[nodiscard]] constexpr const_iterator begin() const AZO_NOEXCEPT
		{
			return m_data;
		}

		[[nodiscard]] constexpr const_iterator cbegin() const AZO_NOEXCEPT
		{
			return m_data;
		}

		[[nodiscard]] constexpr std::size_t capacity() const AZO_NOEXCEPT
		{
			return get_capacity();
		}

		constexpr void clear() AZO_NOEXCEPT
		{
			destruct_or_ignore(m_data, m_length);
			m_length = 0;
		}

		[[nodiscard]] constexpr pointer data() AZO_NOEXCEPT
		{
			return m_data;
		}

		[[nodiscard]] constexpr const_pointer data() const AZO_NOEXCEPT
		{
			return m_data;
		}

		template <class... Args>
		constexpr T & emplace_back(Args &&... args)
		{
			if (AZO_UNLIKELY(m_length == get_capacity()))
			{
				if constexpr (std::is_trivially_copyable_v<T>)
				{
					// Copy first so the argument's address stays out of grow and the hot path uses registers.
					const T value(AZO_FWD(args)...);
					this->grow(std::size_t{ m_length } + 1);

					return *std::construct_at(m_data + m_length++, value);
				}
				else
				{
					this->grow(std::size_t{ m_length } + 1,
						1,
						[&](T * slot)
						{
							std::construct_at(slot, AZO_FWD(args)...);
						});

					return azo::unchecked_access(m_data, m_length++);
				}
			}

			T * element = std::construct_at(m_data + m_length, AZO_FWD(args)...);
			++m_length;

			return *element;
		}

		[[nodiscard]] constexpr bool empty() const AZO_NOEXCEPT
		{
			return m_length == 0;
		}

		[[nodiscard]] constexpr iterator end() AZO_NOEXCEPT
		{
			return m_data + m_length;
		}

		[[nodiscard]] constexpr const_iterator end() const AZO_NOEXCEPT
		{
			return m_data + m_length;
		}

		[[nodiscard]] constexpr const_iterator cend() const AZO_NOEXCEPT
		{
			return m_data + m_length;
		}

		constexpr void erase_fast(std::size_t first, std::size_t last)
		{
			AZO_ASSERT(first <= last && last <= m_length, "vector::erase_fast range out of range", first, last, m_length);
			const std::size_t eraseCount	= last - first;
			const std::size_t tailCount		= m_length - last;
			const std::size_t restoreCount	= eraseCount < tailCount ? eraseCount : tailCount;
			const std::size_t restoreOffset = m_length - restoreCount;
			for (std::size_t i = 0; i < restoreCount; ++i)
			{
				azo::unchecked_access(m_data, first + i) = std::move(azo::unchecked_access(m_data, restoreOffset + i));
			}

			destruct_or_ignore(m_data + (m_length - eraseCount), eraseCount);
			m_length -= static_cast<length_type>(eraseCount);
		}

		constexpr void erase_fast(std::size_t i)
		{
			AZO_ASSERT(i < m_length, "vector::erase_fast index out of range", i, m_length);
			const std::size_t last = m_length - 1;
			if (i != last)
			{
				azo::unchecked_access(m_data, i) = std::move(azo::unchecked_access(m_data, last));
			}

			destruct_or_ignore(m_data + last, 1);
			--m_length;
		}

		constexpr void force_size(std::size_t length) AZO_NOEXCEPT
		{
			AZO_ASSERT(length <= get_capacity(), "vector::force_size beyond capacity", length, get_capacity());
			m_length = static_cast<length_type>(length);
		}

		[[nodiscard]] constexpr T & front() AZO_NOEXCEPT
		{
			AZO_ASSERT(m_length > 0, "vector::front on empty vector");
			this->assume_separate_buffer();

			return azo::unchecked_access(m_data, 0);
		}

		[[nodiscard]] constexpr const T & front() const AZO_NOEXCEPT
		{
			AZO_ASSERT(m_length > 0, "vector::front on empty vector");

			return azo::unchecked_access(m_data, 0);
		}

		constexpr void pop_back() AZO_NOEXCEPT
		{
			AZO_ASSERT(m_length > 0, "vector::pop_back on empty vector");
			--m_length;
			destruct_or_ignore(m_data + m_length, 1);
		}

		constexpr T & push_back()
		{
			return emplace_back();
		}

		constexpr void push_back(const T & value)
		{
			emplace_back(value);
		}

		constexpr void push_back(T && value)
		{
			emplace_back(std::move(value));
		}

		constexpr T & push_back_uninitialized()
		{
			reallocate_if_length_equals_capacity();

			return azo::unchecked_access(m_data, m_length++);
		}

		constexpr void reserve(std::size_t requested)
		{
			if (requested > get_capacity())
			{
				reallocate(base_type::checked_length(requested));
			}
		}

		constexpr void resize(std::size_t length)
		{
			if (length > m_length)
			{
				reallocate_if_length_greater_than_capacity(length);
				value_construct_n(m_data + m_length, length - m_length);
			}
			else
			{
				destruct_or_ignore(m_data + length, m_length - length);
			}

			m_length = static_cast<length_type>(length);
		}

		constexpr void resize(std::size_t length, const T & value)
		{
			if (length > m_length)
			{
				const std::size_t added = length - m_length;
				if (length > get_capacity())
				{
					// value may alias an element so build the copies before the old buffer moves.
					this->grow(length,
						static_cast<length_type>(added),
						[&](T * first)
						{
							fill_construct_n(first, added, value);
						});
				}
				else
				{
					fill_construct_n(m_data + m_length, added, value);
				}
			}
			else
			{
				destruct_or_ignore(m_data + length, m_length - length);
			}

			m_length = static_cast<length_type>(length);
		}

		constexpr void resize_uninitialized(std::size_t length)
		{
			if (length > m_length)
			{
				reallocate_if_length_greater_than_capacity(length);
			}
			else
			{
				destruct_or_ignore(m_data + length, m_length - length);
			}

			m_length = static_cast<length_type>(length);
		}

		[[nodiscard]] constexpr std::size_t size() const AZO_NOEXCEPT
		{
			return m_length;
		}

		[[nodiscard]] constexpr std::size_t size_bytes() const AZO_NOEXCEPT
		{
			return std::size_t{ m_length } * sizeof(T);
		}

		[[nodiscard]] constexpr T & operator[](std::size_t i) AZO_NOEXCEPT
		{
			AZO_ASSERT(i < m_length, "vector index out of range", i, m_length);
			this->assume_separate_buffer();

			return azo::unchecked_access(m_data, i);
		}

		[[nodiscard]] constexpr const T & operator[](std::size_t i) const AZO_NOEXCEPT
		{
			AZO_ASSERT(i < m_length, "vector index out of range", i, m_length);

			return azo::unchecked_access(m_data, i);
		}

		[[nodiscard]] constexpr bool operator==(const this_type & other) const
		{
			if (m_length != other.m_length)
			{
				return false;
			}

			for (std::size_t i = 0; i < m_length; ++i)
			{
				if (!(azo::unchecked_access(m_data, i) == azo::unchecked_access(other.m_data, i)))
				{
					return false;
				}
			}

			return true;
		}

	protected:
		using base_type::get_capacity;
		using base_type::reallocate;
		using base_type::reallocate_if_length_equals_capacity;
		using base_type::reallocate_if_length_greater_than_capacity;

		using base_type::m_data;
		using base_type::m_length;
	};
} // namespace azo::detail_stl

// NOLINTEND(*-pro-bounds-pointer-arithmetic)
