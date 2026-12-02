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

#include "azoth/base/attr/force_inline.hpp"
#include "azoth/base/attr/no_inline.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/has_builtin.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/base/pp/unlikely.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/stl/__detail/vector_base.hpp"
#include "azoth/core/stl/allocator.hpp"
#include "azoth/core/stl/compressed_pair.hpp"
#include "azoth/core/stl/scope_exit.hpp"
#include "azoth/core/stl/unchecked_access.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

// NOLINTBEGIN(*-pro-bounds-pointer-arithmetic)
namespace azo
{
	struct ctor_no_initialize
	{
		explicit ctor_no_initialize() = default;
	};

	inline constexpr ctor_no_initialize CtorNoInitialize{};

	namespace detail_stl
	{
		template <class T, class Allocator>
		class vector_storage
		{
		public:
			vector_storage(const vector_storage &)			   = delete;
			vector_storage & operator=(const vector_storage &) = delete;
			vector_storage(vector_storage &&)				   = delete;
			vector_storage & operator=(vector_storage &&)	   = delete;

		protected:
			constexpr ~vector_storage() = default;

			using length_type = std::uint32_t;

			static constexpr std::size_t max_length =
				std::min<std::size_t>((std::numeric_limits<length_type>::max)(), (std::numeric_limits<std::ptrdiff_t>::max)() / sizeof(T));

			constexpr vector_storage() AZO_NOEXCEPT
			requires std::is_default_constructible_v<Allocator>
				: m_capacityAllocator(length_type{ 0 }, Allocator())
			{
			}

			constexpr explicit vector_storage(Allocator allocator) AZO_NOEXCEPT : m_capacityAllocator(length_type{ 0 }, std::move(allocator)) {}

			[[nodiscard]] constexpr length_type get_capacity() const AZO_NOEXCEPT
			{
				return m_capacityAllocator.first();
			}

			[[nodiscard]] static constexpr length_type checked_length(std::size_t length)
			{
				AZO_ENFORCE(length <= max_length, "vector length overflow", length);

				return static_cast<length_type>(length);
			}

			struct grown_buffer
			{
				T * data;
				length_type capacity;
			};

			[[nodiscard]] static constexpr length_type grow_capacity(const Allocator & allocator, length_type capacity, std::size_t required)
			{
				const length_type minimum = checked_length(required);
				const std::size_t grown	  = std::size_t{ capacity } * 2;
				std::size_t target		  = grown > minimum ? grown : minimum;
				if !consteval
				{
					const std::size_t preferred = allocator.preferred_size(target * sizeof(T), alignof(T)) / sizeof(T);
					target						= preferred > target ? preferred : target;
				}

				return target < max_length ? static_cast<length_type>(target) : static_cast<length_type>(max_length);
			}

			[[nodiscard]] static constexpr T * allocate(const Allocator & allocator, length_type capacity)
			{
				if consteval
				{
					return std::allocator<T>{}.allocate(capacity);
				}

				return static_cast<T *>(allocator.allocate(std::size_t{ capacity } * sizeof(T), alignof(T)));
			}

			static constexpr void deallocate(const Allocator & allocator, T * data, length_type capacity) AZO_NOEXCEPT
			{
				if consteval
				{
					std::allocator<T>{}.deallocate(data, capacity);
				}
				else
				{
					allocator.deallocate(data, std::size_t{ capacity } * sizeof(T), alignof(T));
				}
			}

			constexpr void deallocate(T * data, length_type capacity) AZO_NOEXCEPT
			{
				deallocate(m_capacityAllocator.second(), data, capacity);
			}

			static constexpr void release_buffer(Allocator allocator, T * data, length_type length, length_type capacity) AZO_NOEXCEPT
			{
				if constexpr (std::is_trivially_destructible_v<T>)
				{
					if (data != nullptr)
					{
						deallocate(allocator, data, capacity);
					}
				}
				else
				{
					destroy_buffer(allocator, data, length, capacity);
				}
			}

			// Out of line so the destructor stays small enough to inline.
			AZO_ATTR_NOINLINE static constexpr void destroy_buffer(Allocator allocator, T * data, length_type length, length_type capacity) AZO_NOEXCEPT
			{
				destruct_or_ignore(data, length);
				if (data != nullptr)
				{
					deallocate(allocator, data, capacity);
				}
			}

			// Build the tail before relocation so arguments may alias the old buffer.
			template <class ConstructTail>
			static constexpr T * move_to_buffer(const Allocator & allocator, T * oldData, length_type length, length_type oldCapacity, length_type capacity,
				length_type tailLength, ConstructTail && constructTail)
			{
				T * data	= allocate(allocator, capacity);
				auto unwind = make_scope_exit(
					[&] AZO_NOEXCEPT
					{
						deallocate(allocator, data, capacity);
					});

				AZO_FWD(constructTail)(data + length);
				auto unwindTail = make_scope_exit(
					[&] AZO_NOEXCEPT
					{
						destruct_or_ignore(data + length, tailLength);
					});

				relocate_n(data, oldData, length);
				unwindTail.release();
				unwind.release();

				if (oldData != nullptr)
				{
					deallocate(allocator, oldData, oldCapacity);
				}

				return data;
			}

			// Out-of-line work is static and takes fields by value so the vector's address never escapes.
			template <class ConstructTail>
			AZO_ATTR_NOINLINE static constexpr T * reallocate_buffer(Allocator allocator, T * oldData, length_type length, length_type oldCapacity,
				length_type capacity, length_type tailLength, ConstructTail && constructTail)
			{
				return move_to_buffer(allocator, oldData, length, oldCapacity, capacity, tailLength, AZO_FWD(constructTail));
			}

			template <class ConstructTail>
			AZO_ATTR_NOINLINE static constexpr grown_buffer grow_buffer(Allocator allocator, T * oldData, length_type length, length_type oldCapacity,
				std::size_t required, length_type tailLength, ConstructTail && constructTail)
			{
				const length_type capacity = grow_capacity(allocator, oldCapacity, required);

				return {
					.data	  = move_to_buffer(allocator, oldData, length, oldCapacity, capacity, tailLength, AZO_FWD(constructTail)),
					.capacity = capacity,
				};
			}

			template <class ConstructTail>
			AZO_FORCE_INLINE constexpr void reallocate(length_type capacity, length_type tailLength, ConstructTail && constructTail)
			{
				m_data = reallocate_buffer(
					m_capacityAllocator.second(), m_data, m_length, get_capacity(), capacity, tailLength, AZO_FWD(constructTail));

				m_capacityAllocator.first() = capacity;
			}

			AZO_FORCE_INLINE constexpr void reallocate(length_type capacity)
			{
				reallocate(capacity, 0, [](T *) AZO_NOEXCEPT {});
			}

			template <class ConstructTail>
			AZO_FORCE_INLINE constexpr void grow(std::size_t required, length_type tailLength, ConstructTail && constructTail)
			{
				const grown_buffer grown = grow_buffer(
					m_capacityAllocator.second(), m_data, m_length, get_capacity(), required, tailLength, AZO_FWD(constructTail));

				m_data						= grown.data;
				m_capacityAllocator.first() = grown.capacity;
			}

			AZO_FORCE_INLINE constexpr void grow(std::size_t required)
			{
				grow(required, 0, [](T *) AZO_NOEXCEPT {});
			}

			constexpr void reallocate_if_length_equals_capacity()
			{
				if (AZO_UNLIKELY(m_length == get_capacity()))
				{
					grow(std::size_t{ m_length } + 1);
				}
			}

			constexpr void reallocate_if_length_greater_than_capacity(std::size_t length)
			{
				if (length > get_capacity())
				{
					grow(length);
				}
			}

			// Lets the optimizer keep fields in registers because element writes cannot clobber them.
			AZO_FORCE_INLINE constexpr void assume_separate_buffer() const AZO_NOEXCEPT
			{
#if AZOTH_HAS_BUILTIN(__builtin_assume_separate_storage)
				if constexpr (requires { requires Allocator::SeparateStorage; })
				{
					if !consteval
					{
						__builtin_assume_separate_storage(m_data, this);
					}
				}
#endif
			}

			T * m_data			 = nullptr;								 // NOLINT(*-non-private-member-variables-in-classes)
			length_type m_length = 0;									 // NOLINT(*-non-private-member-variables-in-classes)
			compressed_pair<length_type, Allocator> m_capacityAllocator; // NOLINT(*-non-private-member-variables-in-classes)
		};
	} // namespace detail_stl

	template <class T, class Allocator = heap_allocator>
	class vector : public detail_stl::vector_base<T, detail_stl::vector_storage<T, Allocator>>
	{
	public:
		using base_type		 = detail_stl::vector_base<T, detail_stl::vector_storage<T, Allocator>>;
		using this_type		 = vector;
		using allocator_type = Allocator;
		using length_type	 = base_type::length_type;

		constexpr vector() AZO_NOEXCEPT
		requires std::is_default_constructible_v<Allocator>
		= default;

		constexpr explicit vector(const Allocator & allocator) AZO_NOEXCEPT : base_type(allocator) {}

		constexpr vector(ctor_no_initialize /*unused*/, std::size_t length, const Allocator & allocator = Allocator()) : base_type(allocator)
		{
			initialize(length, [](T *) AZO_NOEXCEPT {});
		}

		constexpr explicit vector(std::size_t length, const Allocator & allocator = Allocator()) : base_type(allocator)
		{
			initialize(length,
				[&](T * first)
				{
					detail_stl::value_construct_n(first, length);
				});
		}

		constexpr vector(std::size_t length, const T & value, const Allocator & allocator = Allocator()) : base_type(allocator)
		{
			initialize(length,
				[&](T * first)
				{
					detail_stl::fill_construct_n(first, length, value);
				});
		}

		constexpr vector(const T * first, const T * last, const Allocator & allocator = Allocator()) : base_type(allocator)
		{
			if (first == last)
			{
				return;
			}

			AZO_ASSERT(first <= last, "vector range is reversed");
			const auto length = static_cast<std::size_t>(last - first);
			initialize(length,
				[&](T * destination)
				{
					detail_stl::copy_construct_n(destination, first, length);
				});
		}

		template <std::contiguous_iterator Iterator>
		requires std::same_as<std::iter_value_t<Iterator>, T>
		constexpr vector(Iterator first, Iterator last, const Allocator & allocator = Allocator())
			: vector(static_cast<const T *>(std::to_address(first)), static_cast<const T *>(std::to_address(last)), allocator)
		{
		}

		constexpr vector(std::initializer_list<T> values, const Allocator & allocator = Allocator()) : base_type(allocator)
		{
			initialize(values.size(),
				[&](T * destination)
				{
					detail_stl::copy_construct_n(destination, values.begin(), values.size());
				});
		}

		constexpr vector(const vector & other) : vector(other, copyAllocator(other)) {}

		constexpr vector(const vector & other, const Allocator & allocator) : base_type(allocator)
		{
			initialize(other.m_length,
				[&](T * destination)
				{
					detail_stl::copy_construct_n(destination, other.m_data, other.m_length);
				});
		}

		// NOLINTNEXTLINE(azoth-prefer-noexcept-macros): Stealing the buffer cannot throw and relocation must keep moving vectors.
		constexpr vector(vector && other) noexcept : base_type(std::move(other.m_capacityAllocator.second()))
		{
			steal(other);
		}

		constexpr ~vector()
		{
			release();
		}

		constexpr vector & operator=(const vector & other)
		{
			if (this != &other)
			{
				assignCopy(other.m_data, other.m_length);
			}

			return *this;
		}

		constexpr vector & operator=(vector && other)
			AZO_NOEXCEPT_COND(AllocatorAlwaysEqual || (std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T>))
		{
			if (this == &other)
			{
				return *this;
			}

			if (AllocatorAlwaysEqual || get_allocator() == other.get_allocator())
			{
				release();
				steal(other);
			}
			else if constexpr (!AllocatorAlwaysEqual)
			{
				assignMove(other.m_data, other.m_length);
				other.release();
			}

			return *this;
		}

		[[nodiscard]] explicit operator std::string() const
		requires std::same_as<T, std::byte>
		{
			if (m_length == 0)
			{
				return {};
			}

			return std::string(reinterpret_cast<const char *>(m_data), m_length); // NOLINT(*-pro-type-reinterpret-cast)
		}

		[[nodiscard]] static constexpr std::size_t max_size() AZO_NOEXCEPT
		{
			return base_type::max_length;
		}

		constexpr void assign(const T * first, const T * last)
		{
			if (first == last)
			{
				this->clear();
				return;
			}

			AZO_ASSERT(first < last, "vector range is reversed");
			if (m_length != 0 && !std::less<const T *>{}(first, m_data) && std::less<const T *>{}(first, m_data + m_length))
			{
				vector replacement(first, last, get_allocator());
				swap(replacement);
				return;
			}

			assignCopy(first, checked_length(static_cast<std::size_t>(last - first)));
		}

		template <std::contiguous_iterator Iterator>
		requires std::same_as<std::iter_value_t<Iterator>, T>
		constexpr void assign(Iterator first, Iterator last)
		{
			assign(static_cast<const T *>(std::to_address(first)), static_cast<const T *>(std::to_address(last)));
		}

		constexpr void assign(std::size_t count, const T & value)
		{
			const length_type length = checked_length(count);
			if (length == 0)
			{
				this->clear();
				return;
			}

			if (length > get_capacity())
			{
				vector replacement(count, value, get_allocator());
				swap(replacement);
				return;
			}

			for (std::size_t i = 0; i < (std::min)(count, std::size_t{ m_length }); ++i)
			{
				azo::unchecked_access(m_data, i) = value;
			}

			if (length > m_length)
			{
				detail_stl::fill_construct_n(m_data + m_length, count - m_length, value);
			}
			else
			{
				detail_stl::destruct_or_ignore(m_data + count, m_length - count);
			}

			m_length = length;
		}

		constexpr T * insert(const T * position, const T & value)
		{
			return insert(position, 1, value);
		}

		constexpr T * insert(const T * position, T && value)
		{
			return insertAt(position,
				1,
				[&](T * destination)
				{
					std::construct_at(destination, std::move(value));
				});
		}

		constexpr T * insert(const T * position, std::size_t count, const T & value)
		{
			return insertAt(position,
				count,
				[&](T * destination)
				{
					detail_stl::fill_construct_n(destination, count, value);
				});
		}

		constexpr T * insert(const T * position, const T * first, const T * last)
		{
			std::size_t count = 0;
			if (first != last)
			{
				AZO_ASSERT(first < last, "vector range is reversed");
				count = static_cast<std::size_t>(last - first);
			}

			return insertAt(position,
				count,
				[&](T * destination)
				{
					detail_stl::copy_construct_n(destination, first, count);
				});
		}

		template <std::contiguous_iterator Iterator>
		requires std::same_as<std::iter_value_t<Iterator>, T>
		constexpr T * insert(const T * position, Iterator first, Iterator last)
		{
			return insert(position, static_cast<const T *>(std::to_address(first)), static_cast<const T *>(std::to_address(last)));
		}

		constexpr T * insert(const T * position, std::initializer_list<T> values)
		{
			return insert(position, values.begin(), values.end());
		}

		constexpr T * erase(const T * position)
		{
			AZO_ASSERT(position >= m_data && position < m_data + m_length, "vector erase position out of range");

			return erase(position, position + 1);
		}

		constexpr T * erase(const T * first, const T * last)
		{
			if (first == last)
			{
				return const_cast<T *>(first); // NOLINT(*-pro-type-const-cast)
			}

			AZO_ASSERT(first >= m_data && first < last && last <= m_data + m_length, "vector erase range out of range");
			const auto offset  = static_cast<std::size_t>(first - m_data);
			const auto removed = static_cast<std::size_t>(last - first);
			for (std::size_t i = offset; i + removed < m_length; ++i)
			{
				azo::unchecked_access(m_data, i) = std::move(azo::unchecked_access(m_data, i + removed));
			}

			detail_stl::destruct_or_ignore(m_data + m_length - removed, removed);
			m_length -= static_cast<length_type>(removed);

			return m_data + offset;
		}

		[[nodiscard]] constexpr const Allocator & get_allocator() const AZO_NOEXCEPT
		{
			return m_capacityAllocator.second();
		}

		constexpr void set_allocator(const Allocator & allocator)
		{
			// The replacement allocator must be able to free any existing buffer.
			AZO_ENFORCE(get_capacity() == 0 || get_allocator() == allocator, "vector::set_allocator after allocating", get_capacity());
			m_capacityAllocator.second() = allocator;
		}

		constexpr void shrink_to_fit()
		{
			if (m_length == get_capacity())
			{
				return;
			}

			if (m_length == 0)
			{
				deallocate(m_data, get_capacity());
				m_data						= nullptr;
				m_capacityAllocator.first() = 0;
			}
			else
			{
				reallocate(m_length);
			}
		}

		constexpr void swap(vector & other)
			AZO_NOEXCEPT_COND(AllocatorAlwaysEqual || (std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T>))
		{
			if (this == &other)
			{
				return;
			}

			if (AllocatorAlwaysEqual || get_allocator() == other.get_allocator())
			{
				std::swap(m_data, other.m_data);
				std::swap(m_length, other.m_length);
				std::swap(m_capacityAllocator.first(), other.m_capacityAllocator.first());
			}
			else if constexpr (!AllocatorAlwaysEqual)
			{
				vector held(get_allocator());
				held  = std::move(*this);
				*this = std::move(other);
				other = std::move(held);
			}
		}

		friend constexpr void swap(vector & left, vector & right) AZO_NOEXCEPT_EXPR(left.swap(right))
		{
			left.swap(right);
		}

	private:
		using base_type::checked_length;
		using base_type::deallocate;
		using base_type::get_capacity;
		using base_type::reallocate;

		using base_type::m_capacityAllocator;
		using base_type::m_data;
		using base_type::m_length;

		// Empty allocators are interchangeable so transfers steal and never move elements.
		static constexpr bool AllocatorAlwaysEqual = std::is_empty_v<Allocator>;

		[[nodiscard]] static constexpr Allocator copyAllocator(const vector & other)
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

		template <class Construct>
		constexpr T * insertAt(const T * position, std::size_t count, Construct && construct)
		{
			AZO_ASSERT(position >= m_data && position <= this->cend(), "vector insert position out of range");
			if (count == 0)
			{
				return const_cast<T *>(position); // NOLINT(*-pro-type-const-cast)
			}

			const auto offset		   = position == m_data ? std::size_t{ 0 } : static_cast<std::size_t>(position - m_data);
			const length_type added	   = checked_length(count);
			const length_type length   = checked_length(std::size_t{ m_length } + added);
			const length_type previous = m_length;

			if (length > get_capacity())
			{
				this->grow(length, added, AZO_FWD(construct));
			}
			else
			{
				AZO_FWD(construct)(m_data + m_length);
			}

			m_length = length;
			std::rotate(m_data + offset, m_data + previous, m_data + m_length);

			return m_data + offset;
		}

		template <class Construct>
		constexpr void initialize(std::size_t length, Construct && construct)
		{
			if (length != 0)
			{
				const length_type checked = checked_length(length);
				T * first				  = base_type::allocate(m_capacityAllocator.second(), checked);
				auto unwind				  = make_scope_exit(
					[&] AZO_NOEXCEPT
					{
						deallocate(first, checked);
					});

				AZO_FWD(construct)(first);
				m_data						= first;
				m_length = checked;
				m_capacityAllocator.first() = checked;
				unwind.release();
			}
		}

		AZO_FORCE_INLINE constexpr void release() AZO_NOEXCEPT
		{
			base_type::release_buffer(m_capacityAllocator.second(), m_data, m_length, get_capacity());
			m_data						= nullptr;
			m_length					= 0;
			m_capacityAllocator.first() = 0;
		}

		constexpr void steal(vector & other) AZO_NOEXCEPT
		{
			m_data						= std::exchange(other.m_data, nullptr);
			m_length					= std::exchange(other.m_length, 0);
			m_capacityAllocator.first() = std::exchange(other.m_capacityAllocator.first(), 0);
		}

		constexpr void assignCopy(const T * source, length_type count)
		{
			if (count > get_capacity())
			{
				release();
				initialize(count,
					[&](T * destination)
					{
						detail_stl::copy_construct_n(destination, source, count);
					});

				return;
			}

			if (count > m_length)
			{
				detail_stl::copy_assign_n(m_data, source, m_length);
				detail_stl::copy_construct_n(m_data + m_length, source + m_length, count - m_length);
			}
			else
			{
				detail_stl::copy_assign_n(m_data, source, count);
				detail_stl::destruct_or_ignore(m_data + count, m_length - count);
			}

			m_length = count;
		}

		constexpr void assignMove(T * source, length_type count)
		{
			if (count > get_capacity())
			{
				release();
				initialize(count,
					[&](T * destination)
					{
						detail_stl::move_construct_n(destination, source, count);
					});

				return;
			}

			if (count > m_length)
			{
				detail_stl::move_assign_n(m_data, source, m_length);
				detail_stl::move_construct_n(m_data + m_length, source + m_length, count - m_length);
			}
			else
			{
				detail_stl::move_assign_n(m_data, source, count);
				detail_stl::destruct_or_ignore(m_data + count, m_length - count);
			}

			m_length = count;
		}
	};

	template <class T, class Allocator, class Predicate>
	constexpr std::size_t erase_if(vector<T, Allocator> & values, Predicate predicate)
	{
		const std::size_t previous = values.size();
		values.erase(std::remove_if(values.begin(), values.end(), std::move(predicate)), values.end());

		return previous - values.size();
	}
} // namespace azo

// NOLINTEND(*-pro-bounds-pointer-arithmetic)
