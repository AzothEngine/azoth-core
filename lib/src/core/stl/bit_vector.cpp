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

#include "azoth/core/stl/bit_vector.hpp"

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/bounds.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

namespace azo
{
	bit_vector::bit_vector(const size_type count, const bool value)
	{
		resize(count, value);
	}

	bit_vector::bit_vector(bit_vector && other) AZO_NOEXCEPT : m_words(std::move(other.m_words)), m_size(std::exchange(other.m_size, 0))
	{
		other.m_words.clear();
	}

	bit_vector & bit_vector::operator=(bit_vector && other) AZO_NOEXCEPT
	{
		if (this != &other)
		{
			bit_vector replacement(std::move(other));
			swap(replacement);
		}

		return *this;
	}

	bit_vector::size_type bit_vector::capacity() const AZO_NOEXCEPT
	{
		return m_words.capacity() > npos / WordBits ? npos : m_words.capacity() * WordBits;
	}

	void bit_vector::reserve(const size_type count)
	{
		m_words.reserve(wordCount(count));
	}

	void bit_vector::shrink_to_fit()
	{
		m_words.shrink_to_fit();
	}

	void bit_vector::clear() AZO_NOEXCEPT
	{
		m_words.clear();
		m_size = 0;
	}

	bool bit_vector::any() const AZO_NOEXCEPT
	{
		return std::ranges::any_of(m_words,
			[](const word_type word)
			{
				return word != 0;
			});
	}

	bool bit_vector::none() const AZO_NOEXCEPT
	{
		return !any();
	}

	bool bit_vector::all() const AZO_NOEXCEPT
	{
		return count() == m_size;
	}

	bit_vector & bit_vector::operator|=(const bit_vector & other)
	{
		checkSize(other);
		for (auto [word, otherWord] : std::views::zip(m_words, other.m_words))
		{
			word |= otherWord;
		}

		return *this;
	}

	bit_vector & bit_vector::operator^=(const bit_vector & other)
	{
		checkSize(other);
		for (auto [word, otherWord] : std::views::zip(m_words, other.m_words))
		{
			word ^= otherWord;
		}

		return *this;
	}

	bit_vector & bit_vector::subtract(const bit_vector & other)
	{
		checkSize(other);
		for (auto [word, otherWord] : std::views::zip(m_words, other.m_words))
		{
			word &= ~otherWord;
		}

		return *this;
	}

	bit_vector & bit_vector::operator<<=(const size_type shift) AZO_NOEXCEPT
	{
		if (shift >= m_size)
		{
			return reset();
		}

		if (shift == 0)
		{
			return *this;
		}

		const size_type whole = shift / WordBits;
		const size_type part  = shift % WordBits;
		for (size_type index = m_words.size(); index-- != 0;)
		{
			word_type word = index >= whole ? at(m_words, index - whole) << part : 0;
			if (part != 0 && index > whole)
			{
				word |= at(m_words, index - whole - 1) >> (WordBits - part);
			}

			at(m_words, index) = word;
		}

		trim();

		return *this;
	}

	bit_vector & bit_vector::operator>>=(const size_type shift) AZO_NOEXCEPT
	{
		if (shift >= m_size)
		{
			return reset();
		}

		if (shift == 0)
		{
			return *this;
		}

		const size_type whole = shift / WordBits;
		const size_type part  = shift % WordBits;
		for (size_type index = 0; index < m_words.size(); ++index)
		{
			word_type word = index < m_words.size() - whole ? at(m_words, index + whole) >> part : 0;
			if (part != 0 && index < m_words.size() - whole - 1)
			{
				word |= at(m_words, index + whole + 1) << (WordBits - part);
			}

			at(m_words, index) = word;
		}

		return *this;
	}

	void bit_vector::swap(bit_vector & other) AZO_NOEXCEPT
	{
		m_words.swap(other.m_words);
		std::swap(m_size, other.m_size);
	}

	void swap(bit_vector & left, bit_vector & right) AZO_NOEXCEPT
	{
		left.swap(right);
	}

	bit_vector operator&(bit_vector left, const bit_vector & right)
	{
		left &= right;

		return left;
	}

	bit_vector operator|(bit_vector left, const bit_vector & right)
	{
		left |= right;

		return left;
	}

	bit_vector operator^(bit_vector left, const bit_vector & right)
	{
		left ^= right;

		return left;
	}

	bit_vector operator~(bit_vector bits)
	{
		bits.flip();

		return bits;
	}

	bit_vector operator<<(bit_vector bits, const bit_vector::size_type shift)
	{
		bits <<= shift;

		return bits;
	}

	bit_vector operator>>(bit_vector bits, const bit_vector::size_type shift)
	{
		bits >>= shift;

		return bits;
	}
} // namespace azo
