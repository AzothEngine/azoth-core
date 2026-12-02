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
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/vector.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

namespace azo
{
	template <std::unsigned_integral Id = std::uint32_t>
	requires(!std::same_as<Id, bool>)
	class sparse_set
	{
	public:
		using value_type	 = Id;
		using size_type		 = std::size_t;
		using iterator		 = azo::vector<Id>::const_iterator;
		using const_iterator = iterator;

		sparse_set() = default;

		/**
		 * \brief The universe bounds IDs independently of the set size.
		 */
		explicit sparse_set(size_type universe) : m_sparse(universe) {}

		~sparse_set() = default;

		sparse_set(const sparse_set &) = default;

		sparse_set(sparse_set && other) AZO_NOEXCEPT : m_sparse(std::move(other.m_sparse)), m_dense(std::move(other.m_dense))
		{
			other.m_sparse.clear();
			other.m_dense.clear();
		}

		sparse_set & operator=(const sparse_set & other)
		{
			if (this != &other)
			{
				sparse_set replacement(other);
				swap(replacement);
			}

			return *this;
		}

		sparse_set & operator=(sparse_set && other) AZO_NOEXCEPT
		{
			if (this != &other)
			{
				sparse_set replacement(std::move(other));
				swap(replacement);
			}

			return *this;
		}

		[[nodiscard]] size_type size() const AZO_NOEXCEPT
		{
			return m_dense.size();
		}

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_dense.empty();
		}

		[[nodiscard]] size_type universe_size() const AZO_NOEXCEPT
		{
			return m_sparse.size();
		}

		[[nodiscard]] size_type capacity() const AZO_NOEXCEPT
		{
			return m_dense.capacity();
		}

		[[nodiscard]] iterator begin() const AZO_NOEXCEPT
		{
			return m_dense.begin();
		}

		[[nodiscard]] iterator end() const AZO_NOEXCEPT
		{
			return m_dense.end();
		}

		[[nodiscard]] const_iterator cbegin() const AZO_NOEXCEPT
		{
			return begin();
		}

		[[nodiscard]] const_iterator cend() const AZO_NOEXCEPT
		{
			return end();
		}

		[[nodiscard]] std::span<const Id> values() const AZO_NOEXCEPT
		{
			return m_dense;
		}

		void set_universe(size_type universe)
		{
			const bool excluded = std::any_of(begin(),
				end(),
				[universe](Id id)
				{
					return !std::cmp_less(id, universe);
				});

			AZO_ENFORCE(!excluded, "sparse_set universe excludes an element", universe);

			m_sparse.resize(universe);
		}

		void reserve(size_type count)
		{
			AZO_ENFORCE(count <= universe_size(), "sparse_set capacity exceeds universe", count, universe_size());

			m_dense.reserve(count);
		}

		void clear() AZO_NOEXCEPT
		{
			m_dense.clear();
		}

		[[nodiscard]] bool contains(Id id) const AZO_NOEXCEPT
		{
			if (!std::cmp_less(id, universe_size()))
			{
				return false;
			}

			const size_type index = at(m_sparse, static_cast<size_type>(id));

			return index < size() && at(m_dense, index) == id;
		}

		[[nodiscard]] iterator find(Id id) const AZO_NOEXCEPT
		{
			return contains(id) ? begin() + static_cast<std::ptrdiff_t>(at(m_sparse, static_cast<size_type>(id))) : end();
		}

		std::pair<iterator, bool> insert(Id id)
		{
			AZO_ENFORCE(std::cmp_less(id, universe_size()), "sparse_set ID outside universe", id, universe_size());

			if (contains(id))
			{
				return { find(id), false };
			}

			const size_type index = size();
			m_dense.push_back(id);
			at(m_sparse, static_cast<size_type>(id)) = index;

			return { begin() + static_cast<std::ptrdiff_t>(index), true };
		}

		bool erase(Id id) AZO_NOEXCEPT
		{
			if (!contains(id))
			{
				return false;
			}

			const size_type index						= at(m_sparse, static_cast<size_type>(id));
			const Id moved								= m_dense.back();
			at(m_dense, index)							= moved;
			at(m_sparse, static_cast<size_type>(moved)) = index;
			m_dense.pop_back();

			return true;
		}

		void swap(sparse_set & other) AZO_NOEXCEPT
		{
			m_sparse.swap(other.m_sparse);
			m_dense.swap(other.m_dense);
		}

		friend void swap(sparse_set & left, sparse_set & right) AZO_NOEXCEPT
		{
			left.swap(right);
		}

		friend bool operator==(const sparse_set & left, const sparse_set & right)
		{
			return left.size() == right.size() && std::all_of(left.begin(),
													  left.end(),
													  [&right](Id id)
													  {
														  return right.contains(id);
													  });
		}

	private:
		azo::vector<size_type> m_sparse;
		azo::vector<Id> m_dense;
	};
} // namespace azo
