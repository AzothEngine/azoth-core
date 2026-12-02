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

#include <azoth/base/pp/forward.hpp>
#include <azoth/base/pp/noexcept.hpp>
#include <azoth/core/debug/assert.hpp>
#include <azoth/core/stl/__detail/flat_hash_table.hpp>

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <tuple>
#include <type_traits>
#include <utility>

namespace azo
{
	template <class Key, class T, class Hash = std::hash<Key>, class Equal = std::equal_to<Key>>
	class flat_hash_map
	{
		// Immutable keys are copied when entries move.
		static_assert(std::is_copy_constructible_v<Key>);

		struct key_of
		{
			const Key & operator()(const std::pair<const Key, T> & entry) const AZO_NOEXCEPT
			{
				return entry.first;
			}
		};

		using table_type = detail_flat_hash::table<std::pair<const Key, T>, key_of, Hash, Equal>;

	public:
		using key_type		 = Key;
		using mapped_type	 = T;
		using value_type	 = std::pair<const Key, T>;
		using size_type		 = std::size_t;
		using hasher		 = Hash;
		using key_equal		 = Equal;
		using iterator		 = table_type::iterator;
		using const_iterator = table_type::const_iterator;

		flat_hash_map() = default;

		explicit flat_hash_map(size_type buckets, const Hash & hash = Hash{}, const Equal & equal = Equal{}) : m_table(buckets, hash, equal) {}

		flat_hash_map(std::initializer_list<value_type> entries)
		{
			insert(entries.begin(), entries.end());
		}

		template <std::input_iterator InputIt, std::sentinel_for<InputIt> Sentinel>
		flat_hash_map(InputIt first, Sentinel last)
		{
			insert(first, last);
		}

		[[nodiscard]] iterator begin() AZO_NOEXCEPT
		{
			return m_table.begin();
		}

		[[nodiscard]] const_iterator begin() const AZO_NOEXCEPT
		{
			return m_table.begin();
		}

		[[nodiscard]] const_iterator cbegin() const AZO_NOEXCEPT
		{
			return begin();
		}

		[[nodiscard]] iterator end() AZO_NOEXCEPT
		{
			return m_table.end();
		}

		[[nodiscard]] const_iterator end() const AZO_NOEXCEPT
		{
			return m_table.end();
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
		[[nodiscard]] iterator find(const Query & key)
		{
			return m_table.find(key);
		}

		template <class Query>
		[[nodiscard]] const_iterator find(const Query & key) const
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

		template <class Query>
		[[nodiscard]] T & at(const Query & key)
		{
			const auto entry = find(key);
			AZO_ENFORCE(entry != end(), "flat_hash_map key not found");

			return entry->second;
		}

		template <class Query>
		[[nodiscard]] const T & at(const Query & key) const
		{
			const auto entry = find(key);
			AZO_ENFORCE(entry != end(), "flat_hash_map key not found");

			return entry->second;
		}

		T & operator[](const Key & key)
		{
			return try_emplace(key).first->second;
		}

		T & operator[](Key && key)
		{
			return try_emplace(std::move(key)).first->second;
		}

		std::pair<iterator, bool> insert(const value_type & entry)
		{
			return m_table.insert(entry);
		}

		std::pair<iterator, bool> insert(value_type && entry)
		{
			return m_table.insert(std::move(entry));
		}

		template <std::input_iterator InputIt, std::sentinel_for<InputIt> Sentinel>
		void insert(InputIt first, Sentinel last)
		{
			for (const value_type & entry : std::ranges::subrange(first, last))
			{
				insert(entry);
			}
		}

		void insert(std::initializer_list<value_type> entries)
		{
			insert(entries.begin(), entries.end());
		}

		template <class... Args>
		std::pair<iterator, bool> emplace(Args &&... args)
		{
			value_type entry(AZO_FWD(args)...);

			return insert(std::move(entry));
		}

		template <class... Args>
		std::pair<iterator, bool> try_emplace(const Key & key, Args &&... args)
		{
			return m_table.try_insert(key, std::piecewise_construct, std::forward_as_tuple(key), std::forward_as_tuple(AZO_FWD(args)...));
		}

		template <class... Args>
		std::pair<iterator, bool> try_emplace(Key && key, Args &&... args)
		{
			// NOLINTNEXTLINE(bugprone-use-after-move): The move only binds a reference. try_insert reads the key before it builds the value.
			return m_table.try_insert(key, std::piecewise_construct, std::forward_as_tuple(std::move(key)), std::forward_as_tuple(AZO_FWD(args)...));
		}

		template <class Mapped>
		std::pair<iterator, bool> insert_or_assign(const Key & key, Mapped && value)
		{
			auto entry = find(key);
			if (entry == end())
			{
				return try_emplace(key, AZO_FWD(value));
			}

			entry->second = AZO_FWD(value);

			return { entry, false };
		}

		template <class Mapped>
		std::pair<iterator, bool> insert_or_assign(Key && key, Mapped && value)
		{
			auto entry = find(key);
			if (entry == end())
			{
				return try_emplace(std::move(key), AZO_FWD(value));
			}

			entry->second = detail_flat_hash::decay_arg(AZO_FWD(value));

			return { entry, false };
		}

		iterator erase(iterator position) AZO_NOEXCEPT
		{
			return m_table.erase(const_iterator(position));
		}

		iterator erase(const_iterator position) AZO_NOEXCEPT
		{
			return m_table.erase(position);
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

		void swap(flat_hash_map & other) AZO_NOEXCEPT
		{
			m_table.swap(other.m_table);
		}

		friend void swap(flat_hash_map & left, flat_hash_map & right) AZO_NOEXCEPT
		{
			left.swap(right);
		}

		friend bool operator==(const flat_hash_map & left, const flat_hash_map & right)
		{
			if (left.size() != right.size())
			{
				return false;
			}

			for (const auto & entry : left)
			{
				const auto found = right.find(entry.first);
				if (found == right.end() || !(found->second == entry.second))
				{
					return false;
				}
			}

			return true;
		}

	private:
		table_type m_table;
	};
} // namespace azo
