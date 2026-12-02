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
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/array.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>

namespace azo
{
	template <std::size_t Capacity>
	class static_string
	{
	public:
		constexpr static_string() AZO_NOEXCEPT = default;

		template <std::size_t Length>
		consteval explicit(false) static_string(const char (&literal)[Length]) AZO_NOEXCEPT // NOLINT(*-avoid-c-arrays)
		{
			static_assert(Length > 0 && Length - 1 <= Capacity);
			std::copy_n(std::begin(literal), Length - 1, m_bytes.begin());

			m_length			  = Length - 1;
			at(m_bytes, m_length) = '\0';
		}

		[[nodiscard]] constexpr bool try_assign(std::string_view value) AZO_NOEXCEPT
		{
			if (value.size() > Capacity)
			{
				return false;
			}

			std::ranges::copy(value, m_bytes.begin());

			m_length			  = value.size();
			at(m_bytes, m_length) = '\0';

			return true;
		}

		[[nodiscard]] constexpr bool try_append(std::string_view value) AZO_NOEXCEPT
		{
			if (value.size() > Capacity - m_length)
			{
				return false;
			}

			std::ranges::copy(value, std::next(m_bytes.begin(), static_cast<std::ptrdiff_t>(m_length)));
			m_length += value.size();

			at(m_bytes, m_length) = '\0';

			return true;
		}

		constexpr void clear() AZO_NOEXCEPT
		{
			m_length		= 0;
			m_bytes.front() = '\0';
		}

		[[nodiscard]] constexpr std::size_t size() const AZO_NOEXCEPT
		{
			return m_length;
		}

		[[nodiscard]] static consteval std::size_t capacity() AZO_NOEXCEPT
		{
			return Capacity;
		}

		[[nodiscard]] constexpr bool empty() const AZO_NOEXCEPT
		{
			return m_length == 0;
		}

		[[nodiscard]] constexpr const char * data() const AZO_NOEXCEPT
		{
			return m_bytes.data();
		}

		[[nodiscard]] constexpr const char * c_str() const AZO_NOEXCEPT
		{
			return m_bytes.data();
		}

		[[nodiscard]] constexpr std::string_view view() const AZO_NOEXCEPT
		{
			return { m_bytes.data(), m_length };
		}

		[[nodiscard]] explicit constexpr operator std::string_view() const AZO_NOEXCEPT
		{
			return view();
		}

		[[nodiscard]] friend constexpr bool operator==(const static_string & left, std::string_view right) AZO_NOEXCEPT
		{
			return left.view() == right;
		}

	private:
		azo::array<char, Capacity + 1> m_bytes{};
		std::size_t m_length = 0;
	};
} // namespace azo
