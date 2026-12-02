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
#include "azoth/core/export/api.hpp"
#include "azoth/core/stl/unchecked_access.hpp"
#include "azoth/core/stl/vector.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <ranges>
#include <span>
#include <utility>

namespace azo
{
	class bit_vector
	{
	public:
		using size_type					= std::size_t;
		using word_type					= std::uint64_t;
		static constexpr size_type npos = (std::numeric_limits<size_type>::max)(); // NOLINT(readability-identifier-naming): mirrors std::string::npos

		bit_vector() = default;

		AZO_CORE_API explicit bit_vector(size_type count, bool value = false);

		~bit_vector() = default;

		bit_vector(const bit_vector &) = default;

		bit_vector & operator=(const bit_vector &) = default;

		AZO_CORE_API bit_vector(bit_vector && other) AZO_NOEXCEPT;

		AZO_CORE_API bit_vector & operator=(bit_vector && other) AZO_NOEXCEPT;

		[[nodiscard]] size_type size() const AZO_NOEXCEPT
		{
			return m_size;
		}

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_size == 0;
		}

		[[nodiscard]] AZO_CORE_API size_type capacity() const AZO_NOEXCEPT;

		[[nodiscard]] size_type max_size() const AZO_NOEXCEPT
		{
			return m_words.max_size() > npos / WordBits ? npos : m_words.max_size() * WordBits;
		}

		[[nodiscard]] std::span<const word_type> words() const AZO_NOEXCEPT
		{
			return m_words;
		}

		AZO_CORE_API void reserve(size_type count);

		AZO_CORE_API void shrink_to_fit();

		AZO_CORE_API void clear() AZO_NOEXCEPT;

		void resize(const size_type count, const bool value = false)
		{
			const size_type previous = m_size;
			m_words.resize(wordCount(count), value ? AllBits : 0);
			if (value && count > previous && previous % WordBits != 0)
			{
				at(m_words, previous / WordBits) |= AllBits << (previous % WordBits);
			}

			m_size = count;
			trim();
		}

		void push_back(const bool value)
		{
			AZO_ENFORCE(m_size < max_size(), "bit_vector capacity exceeded", m_size, max_size());

			resize(m_size + 1, value);
		}

		[[nodiscard]] bool test(const size_type index) const
		{
			checkIndex(index);

			return (at(m_words, index / WordBits) & (word_type{ 1 } << (index % WordBits))) != 0;
		}

		[[nodiscard]] bool operator[](const size_type index) const
		{
			return test(index);
		}

		[[nodiscard]] bool unchecked_at(const size_type index) const AZO_NOEXCEPT
		{
			return (azo::unchecked_access(m_words, index / WordBits) & (word_type{ 1 } << (index % WordBits))) != 0;
		}

		bit_vector & set(const size_type index, const bool value = true)
		{
			checkIndex(index);
			const word_type mask = word_type{ 1 } << (index % WordBits);
			if (value)
			{
				at(m_words, index / WordBits) |= mask;
			}
			else
			{
				at(m_words, index / WordBits) &= ~mask;
			}

			return *this;
		}

		bit_vector & reset(const size_type index)
		{
			return set(index, false);
		}

		bit_vector & flip(const size_type index)
		{
			checkIndex(index);
			at(m_words, index / WordBits) ^= word_type{ 1 } << (index % WordBits);

			return *this;
		}

		bit_vector & set() AZO_NOEXCEPT
		{
			std::ranges::fill(m_words, AllBits);
			trim();

			return *this;
		}

		bit_vector & reset() AZO_NOEXCEPT
		{
			std::ranges::fill(m_words, 0);

			return *this;
		}

		bit_vector & flip() AZO_NOEXCEPT
		{
			for (word_type & word : m_words)
			{
				word = ~word;
			}

			trim();

			return *this;
		}

		[[nodiscard]] size_type count() const AZO_NOEXCEPT
		{
			size_type count = 0;
			for (const word_type word : m_words)
			{
				count += static_cast<size_type>(std::popcount(word));
			}

			return count;
		}

		[[nodiscard]] AZO_CORE_API bool any() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API bool none() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API bool all() const AZO_NOEXCEPT;

		[[nodiscard]] size_type find_first() const AZO_NOEXCEPT
		{
			return findFrom(0);
		}

		[[nodiscard]] size_type find_next(const size_type index) const AZO_NOEXCEPT
		{
			return index == npos || m_size == 0 || index >= m_size - 1 ? npos : findFrom(index + 1);
		}

		bit_vector & operator&=(const bit_vector & other)
		{
			checkSize(other);
			for (auto [word, otherWord] : std::views::zip(m_words, other.m_words))
			{
				word &= otherWord;
			}

			return *this;
		}

		AZO_CORE_API bit_vector & operator|=(const bit_vector & other);

		AZO_CORE_API bit_vector & operator^=(const bit_vector & other);

		AZO_CORE_API bit_vector & subtract(const bit_vector & other);

		AZO_CORE_API bit_vector & operator<<=(size_type shift) AZO_NOEXCEPT;

		AZO_CORE_API bit_vector & operator>>=(size_type shift) AZO_NOEXCEPT;

		AZO_CORE_API void swap(bit_vector & other) AZO_NOEXCEPT;

		friend AZO_CORE_API void swap(bit_vector & left, bit_vector & right) AZO_NOEXCEPT;

		friend bool operator==(const bit_vector &, const bit_vector &) = default;

		friend AZO_CORE_API bit_vector operator&(bit_vector left, const bit_vector & right);

		friend AZO_CORE_API bit_vector operator|(bit_vector left, const bit_vector & right);

		friend AZO_CORE_API bit_vector operator^(bit_vector left, const bit_vector & right);

		friend AZO_CORE_API bit_vector operator~(bit_vector bits);

		friend AZO_CORE_API bit_vector operator<<(bit_vector bits, size_type shift);

		friend AZO_CORE_API bit_vector operator>>(bit_vector bits, size_type shift);

	private:
		static constexpr size_type WordBits = std::numeric_limits<word_type>::digits;
		static constexpr word_type AllBits	= (std::numeric_limits<word_type>::max)();

		[[nodiscard]] static size_type wordCount(const size_type count) AZO_NOEXCEPT
		{
			return (count / WordBits) + static_cast<size_type>(count % WordBits != 0);
		}

		void trim() AZO_NOEXCEPT
		{
			if (m_size % WordBits != 0)
			{
				m_words.back() &= AllBits >> (WordBits - (m_size % WordBits));
			}
		}

		void checkIndex(const size_type index) const
		{
			AZO_ENFORCE(index < m_size, "bit_vector index out of range", index, m_size);
		}

		void checkSize(const bit_vector & other) const
		{
			AZO_ENFORCE(m_size == other.m_size, "bit_vector sizes differ", m_size, other.m_size);
		}

		[[nodiscard]] size_type findFrom(const size_type first) const AZO_NOEXCEPT
		{
			if (first >= m_size)
			{
				return npos;
			}

			size_type index = first / WordBits;
			word_type word	= at(m_words, index) & (AllBits << (first % WordBits));
			for (;;)
			{
				if (word != 0)
				{
					return (index * WordBits) + static_cast<size_type>(std::countr_zero(word));
				}

				if (++index == m_words.size())
				{
					return npos;
				}

				word = at(m_words, index);
			}
		}

		azo::vector<word_type> m_words;
		size_type m_size = 0;
	};
} // namespace azo
