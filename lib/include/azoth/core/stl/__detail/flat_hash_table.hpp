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

#include "azoth/base/attr/no_unique_address.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/unchecked_access.hpp"
#include "azoth/core/stl/vector.hpp"

#include <algorithm>
#include <bit>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

// NOLINTBEGIN(*-pro-bounds-pointer-arithmetic)
namespace azo::detail_flat_hash
{
	// Hashing, comparison and insertion treat array arguments as pointers.
	template <class T>
	[[nodiscard]] constexpr decltype(auto) decay_arg(T && value) AZO_NOEXCEPT
	{
		if constexpr (std::is_array_v<std::remove_reference_t<T>>)
		{
			return static_cast<std::decay_t<T>>(value);
		}
		else
		{
			return AZO_FWD(value);
		}
	}

	// The MurmurHash3 finalizer spreads every hash bit into the low bits that pick a bucket.
	[[nodiscard]] constexpr std::size_t mix_hash(std::uint64_t hash) AZO_NOEXCEPT
	{
		hash ^= hash >> 33;
		hash *= 0xff51afd7ed558ccdULL;
		hash ^= hash >> 33;
		hash *= 0xc4ceb9fe1a85ec53ULL;
		hash ^= hash >> 33;

		return static_cast<std::size_t>(hash);
	}

	template <class Value, class KeyOf, class Hash, class Equal>
	class table
	{
		struct bucket
		{
			std::optional<Value> value;

			std::size_t hash = 0;
		};

		static constexpr std::size_t missing = (std::numeric_limits<std::size_t>::max)();

		static constexpr std::size_t group_width = sizeof(std::uint64_t);

		// A live bucket holds a 7-bit hash tag so the high bit marks empty and erased buckets.
		static constexpr std::uint8_t empty_control	 = 0x80;
		static constexpr std::uint8_t erased_control = 0xFE;

		static constexpr std::uint64_t low_bytes  = 0x0101'0101'0101'0101ULL;
		static constexpr std::uint64_t high_bytes = 0x8080'8080'8080'8080ULL;

		struct exact_position
		{
		};

	public:
		using value_type = Value;
		using key_type	 = std::remove_cvref_t<std::invoke_result_t<KeyOf, const Value &>>;
		using size_type	 = std::size_t;

		// Growth, rehash, moves, and swaps invalidate iterators.
		template <bool Const>
		class basic_iterator
		{
			friend class table;

			template <bool>
			friend class basic_iterator;

			using owner_type = std::conditional_t<Const, const table, table>;

			basic_iterator(owner_type * owner, size_type index) AZO_NOEXCEPT : m_owner(owner), m_index(index)
			{
				skipEmpty();
			}

			basic_iterator(owner_type * owner, size_type index, exact_position /*unused*/) AZO_NOEXCEPT : m_owner(owner), m_index(index) {}

			void skipEmpty() AZO_NOEXCEPT
			{
				const size_type count			   = m_owner->bucket_count();
				const std::uint8_t * const control = m_owner->m_control.data();
				if (m_index < count && isFull(azo::unchecked_access(control, m_index)))
				{
					return;
				}

				while (m_index < count)
				{
					const size_type group	 = m_index & ~(group_width - 1);
					const std::uint64_t live = fullBytes(loadGroup(control + group)) & laterBytes(m_index - group);
					if (live != 0)
					{
						m_index = group + byteIndex(live);

						return;
					}

					m_index = group + group_width;
				}
			}

		public:
			using iterator_category = std::forward_iterator_tag;
			using iterator_concept	= std::forward_iterator_tag;
			using value_type		= Value;
			using difference_type	= std::ptrdiff_t;
			using reference			= std::conditional_t<Const, const Value &, Value &>;
			using pointer			= std::conditional_t<Const, const Value *, Value *>;

			basic_iterator() AZO_NOEXCEPT = default;

			template <bool OtherConst>
			requires(Const && !OtherConst)
			explicit(false) basic_iterator(const basic_iterator<OtherConst> & other) AZO_NOEXCEPT : m_owner(other.m_owner),
																								m_index(other.m_index)
			{
			}

			[[nodiscard]] reference operator*() const AZO_NOEXCEPT
			{
				auto & stored = at(m_owner->m_buckets, m_index).value;
				if (!stored.has_value()) [[unlikely]]
				{
					AZO_ENFORCE(stored.has_value(), "flat_hash iterator is not on a live bucket");
					std::abort();
				}

				return *stored;
			}

			[[nodiscard]] pointer operator->() const AZO_NOEXCEPT
			{
				return std::addressof(**this);
			}

			basic_iterator & operator++() AZO_NOEXCEPT
			{
				++m_index;
				skipEmpty();

				return *this;
			}

			basic_iterator operator++(int) AZO_NOEXCEPT
			{
				basic_iterator previous = *this;
				++*this;

				return previous;
			}

			template <bool OtherConst>
			[[nodiscard]] bool operator==(const basic_iterator<OtherConst> & other) const AZO_NOEXCEPT
			{
				return m_owner == other.m_owner && m_index == other.m_index;
			}

		private:
			owner_type * m_owner = nullptr;
			size_type m_index	 = 0;
		};

		using iterator		 = basic_iterator<false>;
		using const_iterator = basic_iterator<true>;

		table() = default;

		~table() = default;

		explicit table(const size_type buckets, const Hash & hash = Hash{}, const Equal & equal = Equal{}) : m_hash(hash), m_equal(equal)
		{
			rehash(buckets);
		}

		table(const table &)
		requires std::is_copy_constructible_v<Value>
		= default;

		table(const table &)
		requires(!std::is_copy_constructible_v<Value>)
		= delete;

		table(table && other) AZO_NOEXCEPT_COND(std::is_nothrow_copy_constructible_v<Hash> && std::is_nothrow_copy_constructible_v<Equal>)
			: m_hash(other.m_hash),
			  m_equal(other.m_equal),
			  m_buckets(std::move(other.m_buckets)),
			  m_control(std::move(other.m_control)),
			  m_size(std::exchange(other.m_size, 0)),
			  m_erased(std::exchange(other.m_erased, 0))
		{
			other.m_buckets.clear();
			other.m_control.clear();
		}

		table & operator=(const table & other)
		requires std::is_copy_constructible_v<Value>
		{
			if (this != &other)
			{
				table replacement(other);
				swap(replacement);
			}

			return *this;
		}

		table & operator=(const table &)
		requires(!std::is_copy_constructible_v<Value>)
		= delete;

		table & operator=(table && other) AZO_NOEXCEPT_COND(std::is_nothrow_copy_constructible_v<Hash> && std::is_nothrow_copy_constructible_v<Equal> &&
												   std::is_nothrow_swappable_v<Hash> && std::is_nothrow_swappable_v<Equal>)
		{
			if (this != &other)
			{
				table replacement(std::move(other));
				swap(replacement);
			}

			return *this;
		}

		[[nodiscard]] iterator begin() AZO_NOEXCEPT
		{
			return { this, 0 };
		}

		[[nodiscard]] const_iterator begin() const AZO_NOEXCEPT
		{
			return { this, 0 };
		}

		[[nodiscard]] iterator end() AZO_NOEXCEPT
		{
			return { this, bucket_count(), exact_position{} };
		}

		[[nodiscard]] const_iterator end() const AZO_NOEXCEPT
		{
			return { this, bucket_count(), exact_position{} };
		}

		[[nodiscard]] size_type size() const AZO_NOEXCEPT
		{
			return m_size;
		}

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_size == 0;
		}

		[[nodiscard]] size_type bucket_count() const AZO_NOEXCEPT
		{
			return m_control.size();
		}

		[[nodiscard]] size_type max_size() const AZO_NOEXCEPT
		{
			return maximumBuckets() - (maximumBuckets() / 4);
		}

		[[nodiscard]] float load_factor() const AZO_NOEXCEPT
		{
			return empty() ? 0.0f : static_cast<float>(m_size) / static_cast<float>(bucket_count());
		}

		[[nodiscard]] static constexpr float max_load_factor() AZO_NOEXCEPT
		{
			return 0.75f;
		}

		[[nodiscard]] Hash hash_function() const
		{
			return m_hash;
		}

		[[nodiscard]] Equal key_eq() const
		{
			return m_equal;
		}

		template <class Query>
		requires std::invocable<const Hash &, const Query &> && std::predicate<const Equal &, const key_type &, const Query &>
		[[nodiscard]] iterator find(const Query & key)
		{
			const size_type index = findIndex(key, hashOf(key));

			return index == missing ? end() : iterator(this, index, exact_position{});
		}

		template <class Query>
		requires std::invocable<const Hash &, const Query &> && std::predicate<const Equal &, const key_type &, const Query &>
		[[nodiscard]] const_iterator find(const Query & key) const
		{
			const size_type index = findIndex(key, hashOf(key));

			return index == missing ? end() : const_iterator(this, index, exact_position{});
		}

		template <class Query>
		[[nodiscard]] bool contains(const Query & key) const
		{
			return findIndex(key, hashOf(key)) != missing;
		}

		template <class Query, class... Args>
		std::pair<iterator, bool> try_insert(const Query & key, Args &&... args)
		{
			const size_type hash	 = hashOf(key);
			const size_type existing = findIndex(key, hash);
			if (existing != missing)
			{
				return { iterator(this, existing, exact_position{}), false };
			}

			Value inserted(AZO_FWD(args)...);
			prepareInsert();
			const size_type index = insertionIndex(m_control.data(), bucket_count() - 1, hash);
			bucket & destination  = at(m_buckets, index);
			destination.value.emplace(std::move_if_noexcept(inserted));
			destination.hash = hash;
			std::uint8_t & control = at(m_control, index);
			if (control == erased_control)
			{
				--m_erased;
			}

			control = tagOf(hash);
			++m_size;

			return { iterator(this, index, exact_position{}), true };
		}

		std::pair<iterator, bool> insert(const Value & value)
		{
			return try_insert(KeyOf{}(value), value);
		}

		std::pair<iterator, bool> insert(Value && value)
		{
			if constexpr (std::is_move_constructible_v<Value>)
			{
				return try_insert(KeyOf{}(value), std::move(value));
			}
			else
			{
				return try_insert(KeyOf{}(value), value);
			}
		}

		iterator erase(const_iterator position) AZO_NOEXCEPT
		{
			assert(position.m_owner == this && position.m_index < bucket_count() && m_buckets[position.m_index].value);
			bucket & removed = at(m_buckets, position.m_index);
			removed.value.reset();
			const size_type group = position.m_index & ~(group_width - 1);

			// A group with an empty byte never sent a probe on to the next group.
			if (emptyBytes(loadGroup(m_control.data() + group)) != 0)
			{
				at(m_control, position.m_index) = empty_control;
			}
			else
			{
				at(m_control, position.m_index) = erased_control;
				++m_erased;
			}

			--m_size;

			return iterator(this, position.m_index + 1);
		}

		template <class Query>
		size_type erase(const Query & key)
		{
			const auto position = find(key);
			if (position == end())
			{
				return 0;
			}

			erase(const_iterator(position));

			return 1;
		}

		void clear() AZO_NOEXCEPT
		{
			for (bucket & entry : m_buckets)
			{
				entry.value.reset();
			}

			std::ranges::fill(m_control, empty_control);

			m_size	 = 0;
			m_erased = 0;
		}

		void reserve(const size_type count)
		{
			AZO_ENFORCE(count <= max_size(), "flat_hash table capacity exceeded", count, max_size());

			if (count > bucket_count() - (bucket_count() / 4))
			{
				rehash(bucketsFor(count));
			}
		}

		void rehash(const size_type count)
		{
			const size_type requested = roundBuckets(count > bucketsFor(m_size) ? count : bucketsFor(m_size));
			if (requested == bucket_count() && m_erased == 0)
			{
				return;
			}

			vector<bucket> replacement(requested);
			vector control(requested, empty_control);
			bucket * const slots	  = replacement.data();
			std::uint8_t * const tags = control.data();

			// Fill counts avoid control loads seen stalling behind byte stores on M1 Max (macOS 27.2).
			const size_type groups	  = requested / group_width;
			azo::array<std::uint8_t, 64> local{};
			azo::vector<std::uint8_t> spilled;
			std::uint8_t * filled = local.data();
			if (groups > local.size())
			{
				spilled = azo::vector(groups, std::uint8_t{ 0 });
				filled	= spilled.data();
			}

			for (bucket & entry : m_buckets)
			{
				std::optional<Value> & stored = entry.value;
				if (!stored.has_value())
				{
					continue;
				}

				Value & live	= *stored;
				const size_type hash  = entry.hash;
				size_type group		  = (hash & (requested - 1)) / group_width;
				while (azo::unchecked_access(filled, group) == group_width)
				{
					group = (group + 1) & (groups - 1);
				}

				const size_type index = (group * group_width) + azo::unchecked_access(filled, group)++;
				azo::unchecked_access(slots, index).value.emplace(std::move_if_noexcept(live));
				azo::unchecked_access(tags, index) = tagOf(hash);

				// Cached hashes avoid calling the hasher during rehash.
				azo::unchecked_access(slots, index).hash = hash;
			}

			m_buckets.swap(replacement);
			m_control.swap(control);
			m_erased = 0;
		}

		void swap(table & other) AZO_NOEXCEPT
		{
			static_assert(std::is_nothrow_swappable_v<Hash> && std::is_nothrow_swappable_v<Equal>);
			using std::swap;
			swap(m_hash, other.m_hash);
			swap(m_equal, other.m_equal);
			m_buckets.swap(other.m_buckets);
			m_control.swap(other.m_control);
			swap(m_size, other.m_size);
			swap(m_erased, other.m_erased);
		}

	private:
		template <class Query>
		[[nodiscard]] size_type hashOf(const Query & key) const
		{
			return mix_hash(static_cast<size_type>(m_hash(decay_arg(key))));
		}

		[[nodiscard]] size_type maximumBuckets() const AZO_NOEXCEPT
		{
			return std::bit_floor(m_buckets.max_size());
		}

		[[nodiscard]] size_type roundBuckets(const size_type count) const
		{
			if (count == 0)
			{
				return 0;
			}

			AZO_ENFORCE(count <= maximumBuckets(), "flat_hash table bucket count exceeded", count, maximumBuckets());

			size_type rounded = 8;
			while (rounded < count)
			{
				rounded *= 2;
			}

			return rounded;
		}

		[[nodiscard]] size_type bucketsFor(const size_type count) const
		{
			if (count == 0)
			{
				return 0;
			}

			AZO_ENFORCE(count <= max_size(), "flat_hash table capacity exceeded", count, max_size());

			size_type buckets = 8;
			while (buckets - (buckets / 4) < count)
			{
				buckets *= 2;
			}

			return buckets;
		}

		template <class Query>
		[[nodiscard]] size_type findIndex(const Query & key, size_type hash) const
		{
			if (m_control.empty())
			{
				return missing;
			}

			const std::uint8_t * const control = m_control.data();
			const bucket * const buckets	   = m_buckets.data();
			const size_type mask			   = bucket_count() - 1;
			const std::uint8_t tag			   = tagOf(hash);
			for (size_type group = hash & mask & ~(group_width - 1);; group = (group + group_width) & mask)
			{
				const std::uint64_t word = loadGroup(control + group);
				for (std::uint64_t matches = tagBytes(word, tag); matches != 0; matches &= matches - 1)
				{
					const size_type index = group + byteIndex(matches);
					// NOLINTNEXTLINE(bugprone-unchecked-optional-access): A matching tag marks a live bucket.
					if (m_equal(KeyOf{}(*azo::unchecked_access(buckets, index).value), decay_arg(key)))
					{
						return index;
					}
				}

				if (emptyBytes(word) != 0)
				{
					return missing;
				}
			}
		}

		[[nodiscard]] static size_type insertionIndex(const std::uint8_t * const control, const size_type mask, const size_type hash) AZO_NOEXCEPT
		{
			for (size_type group = hash & mask & ~(group_width - 1);; group = (group + group_width) & mask)
			{
				if (const std::uint64_t free = freeBytes(loadGroup(control + group)); free != 0)
				{
					return group + byteIndex(free);
				}
			}
		}

		[[nodiscard]] static std::uint64_t loadGroup(const std::uint8_t * const bytes) AZO_NOEXCEPT
		{
			std::uint64_t word = 0;
			std::memcpy(&word, bytes, sizeof(word));
			if constexpr (std::endian::native == std::endian::big)
			{
				word = std::byteswap(word);
			}

			return word;
		}

		[[nodiscard]] static constexpr bool isFull(const std::uint8_t control) AZO_NOEXCEPT
		{
			return control < empty_control;
		}

		[[nodiscard]] static constexpr std::uint8_t tagOf(const size_type hash) AZO_NOEXCEPT
		{
			return static_cast<std::uint8_t>(hash >> ((sizeof(size_type) * 8) - 7));
		}

		[[nodiscard]] static constexpr std::uint64_t laterBytes(const size_type skipped) AZO_NOEXCEPT
		{
			return ~std::uint64_t{ 0 } << (skipped * 8);
		}

		[[nodiscard]] static constexpr size_type byteIndex(const std::uint64_t bytes) AZO_NOEXCEPT
		{
			return static_cast<size_type>(std::countr_zero(bytes)) / 8;
		}

		[[nodiscard]] static constexpr std::uint64_t fullBytes(const std::uint64_t control) AZO_NOEXCEPT
		{
			return ~control & high_bytes;
		}

		// Bit 1 tells an empty byte from an erased one.
		[[nodiscard]] static constexpr std::uint64_t emptyBytes(const std::uint64_t control) AZO_NOEXCEPT
		{
			return control & ~(control << 6) & high_bytes;
		}

		[[nodiscard]] static constexpr std::uint64_t freeBytes(const std::uint64_t control) AZO_NOEXCEPT
		{
			return control & high_bytes;
		}

		// Finds every real match but can also flag bytes right after one.
		[[nodiscard]] static constexpr std::uint64_t tagBytes(const std::uint64_t control, const std::uint8_t tag) AZO_NOEXCEPT
		{
			const std::uint64_t difference = control ^ (low_bytes * tag);

			return (difference - low_bytes) & ~difference & high_bytes;
		}

		void prepareInsert()
		{
			AZO_ENFORCE(m_size < max_size(), "flat_hash table capacity exceeded", m_size, max_size());

			if (m_size + m_erased >= bucket_count() - (bucket_count() / 4))
			{
				// The spare quarter pays for this rehash before tombstones can force another.
				rehash(bucketsFor((std::min)(max_size(), m_size + 1 + (m_size / 4))));
			}
		}

		AZO_ATTR_NO_UNIQUE_ADDRESS Hash m_hash{};
		AZO_ATTR_NO_UNIQUE_ADDRESS Equal m_equal{};
		vector<bucket> m_buckets;
		vector<std::uint8_t> m_control;
		size_type m_size   = 0;
		size_type m_erased = 0;
	};
} // namespace azo::detail_flat_hash

// NOLINTEND(*-pro-bounds-pointer-arithmetic)
