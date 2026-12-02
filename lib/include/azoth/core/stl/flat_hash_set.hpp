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

#include "azoth/core/stl/__detail/flat_hash_table.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>

namespace azo
{
	template <class Key, class Hash = std::hash<Key>, class Equal = std::equal_to<Key>>
	class flat_hash_set
	{
		static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_copy_constructible_v<Key> || std::is_nothrow_move_constructible_v<Key>);

		struct key_of
		{
			const Key & operator()(const Key & key) const AZO_NOEXCEPT
			{
				return key;
			}

			// Deleted: it would return a reference to a temporary key.
			const Key & operator()(const Key && key) const = delete;
		};

		using table_type = detail_flat_hash::table<Key, key_of, Hash, Equal>;

	public:
		using key_type		 = Key;
		using value_type	 = Key;
		using size_type		 = std::size_t;
		using hasher		 = Hash;
		using key_equal		 = Equal;
		using iterator		 = table_type::const_iterator;
		using const_iterator = iterator;

		flat_hash_set() = default;

		explicit flat_hash_set(size_type buckets, const Hash & hash = Hash{}, const Equal & equal = Equal{}) : m_table(buckets, hash, equal) {}

		flat_hash_set(std::initializer_list<Key> keys)
		{
			insert(keys.begin(), keys.end());
		}

		template <std::input_iterator InputIt, std::sentinel_for<InputIt> Sentinel>
		flat_hash_set(InputIt first, Sentinel last)
		{
			insert(first, last);
		}

		[[nodiscard]] iterator begin() const AZO_NOEXCEPT
		{
			return m_table.begin();
		}

		[[nodiscard]] iterator end() const AZO_NOEXCEPT
		{
			return m_table.end();
		}

		[[nodiscard]] const_iterator cbegin() const AZO_NOEXCEPT
		{
			return begin();
		}

		[[nodiscard]] const_iterator cend() const AZO_NOEXCEPT
		{
			return end();
		}

		[[nodiscard]] size_type size() const AZO_NOEXCEPT
		{
			return m_table.size();
		}

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_table.empty();
		}

		[[nodiscard]] size_type max_size() const AZO_NOEXCEPT
		{
			return m_table.max_size();
		}

		[[nodiscard]] size_type bucket_count() const AZO_NOEXCEPT
		{
			return m_table.bucket_count();
		}

		[[nodiscard]] float load_factor() const AZO_NOEXCEPT
		{
			return m_table.load_factor();
		}

		[[nodiscard]] static constexpr float max_load_factor() AZO_NOEXCEPT
		{
			return table_type::max_load_factor();
		}

		[[nodiscard]] Hash hash_function() const
		{
			return m_table.hash_function();
		}

		[[nodiscard]] Equal key_eq() const
		{
			return m_table.key_eq();
		}

		template <class Query>
		[[nodiscard]] iterator find(const Query & key) const
		{
			return m_table.find(key);
		}

		template <class Query>
		[[nodiscard]] bool contains(const Query & key) const
		{
			return m_table.contains(key);
		}

		template <class Query>
		[[nodiscard]] size_type count(const Query & key) const
		{
			return static_cast<size_type>(contains(key));
		}

		std::pair<iterator, bool> insert(const Key & key)
		{
			const auto inserted = m_table.insert(key);

			return { iterator(inserted.first), inserted.second };
		}

		std::pair<iterator, bool> insert(Key && key)
		{
			const auto inserted = m_table.insert(std::move(key));

			return { iterator(inserted.first), inserted.second };
		}

		template <std::input_iterator InputIt, std::sentinel_for<InputIt> Sentinel>
		void insert(InputIt first, Sentinel last)
		{
			for (const Key & key : std::ranges::subrange(first, last))
			{
				insert(key);
			}
		}

		void insert(std::initializer_list<Key> keys)
		{
			insert(keys.begin(), keys.end());
		}

		template <class... Args>
		std::pair<iterator, bool> emplace(Args &&... args)
		{
			Key key(detail_flat_hash::decay_arg(AZO_FWD(args))...);

			return insert(std::move(key));
		}

		iterator erase(iterator position) AZO_NOEXCEPT
		{
			return iterator(m_table.erase(position));
		}

		template <class Query>
		size_type erase(const Query & key)
		{
			return m_table.erase(key);
		}

		void clear() AZO_NOEXCEPT
		{
			m_table.clear();
		}

		void reserve(size_type count)
		{
			m_table.reserve(count);
		}

		// Growth and rehash invalidate iterators and references.
		void rehash(size_type count)
		{
			m_table.rehash(count);
		}

		void swap(flat_hash_set & other) AZO_NOEXCEPT
		{
			m_table.swap(other.m_table);
		}

		friend void swap(flat_hash_set & left, flat_hash_set & right) AZO_NOEXCEPT
		{
			left.swap(right);
		}

		friend bool operator==(const flat_hash_set & left, const flat_hash_set & right)
		{
			if (left.size() != right.size())
			{
				return false;
			}

			return std::ranges::all_of(left,
				[&right](const Key & key)
				{
					return right.contains(key);
				});
		}

	private:
		table_type m_table;
	};
} // namespace azo
