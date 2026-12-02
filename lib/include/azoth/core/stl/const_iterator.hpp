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
#include "azoth/core/traits/is_specialization_of.hpp"

#include <compare>
#include <concepts>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

namespace azo
{
	template <std::input_iterator Iterator>
	class basic_const_iterator;

	template <std::indirectly_readable Iterator>
	using iter_const_reference_t = std::common_reference_t<const std::iter_value_t<Iterator> &&, std::iter_reference_t<Iterator>>;

	namespace detail_const_iterator
	{
		template <typename Iterator>
		concept constant_iterator = std::input_iterator<Iterator> && std::same_as<iter_const_reference_t<Iterator>, std::iter_reference_t<Iterator>>;

		template <typename Candidate>
		concept not_a_const_iterator = !specialization_of<Candidate, basic_const_iterator>;

		template <typename Candidate, typename Other>
		concept different_from = !std::same_as<std::remove_cvref_t<Candidate>, std::remove_cvref_t<Other>>;

		template <std::indirectly_readable Iterator>
		using iter_const_rvalue_reference_t = std::common_reference_t<const std::iter_value_t<Iterator> &&, std::iter_rvalue_reference_t<Iterator>>;

		template <typename Iterator>
		struct concept_tag
		{
			using type = std::input_iterator_tag;
		};

		template <std::forward_iterator Iterator>
		struct concept_tag<Iterator>
		{
			using type = std::forward_iterator_tag;
		};

		template <std::bidirectional_iterator Iterator>
		struct concept_tag<Iterator>
		{
			using type = std::bidirectional_iterator_tag;
		};

		template <std::random_access_iterator Iterator>
		struct concept_tag<Iterator>
		{
			using type = std::random_access_iterator_tag;
		};

		template <std::contiguous_iterator Iterator>
		struct concept_tag<Iterator>
		{
			using type = std::contiguous_iterator_tag;
		};

		template <typename Iterator>
		struct category_base
		{
		};

		template <std::forward_iterator Iterator>
		struct category_base<Iterator>
		{
			using iterator_category = typename std::iterator_traits<Iterator>::iterator_category;
		};
	} // namespace detail_const_iterator

	template <std::input_iterator Iterator>
	class basic_const_iterator : public detail_const_iterator::category_base<Iterator>
	{
		using reference		   = iter_const_reference_t<Iterator>;
		using rvalue_reference = detail_const_iterator::iter_const_rvalue_reference_t<Iterator>;

	public:
		using iterator_type	   = Iterator;
		using iterator_concept = typename detail_const_iterator::concept_tag<Iterator>::type;
		using value_type	   = std::iter_value_t<Iterator>;
		using difference_type  = std::iter_difference_t<Iterator>;

		basic_const_iterator()
		requires std::default_initializable<Iterator>
		= default;

		constexpr explicit(false) basic_const_iterator(Iterator current) AZO_NOEXCEPT_COND(std::is_nothrow_move_constructible_v<Iterator>)
			: m_current(std::move(current))
		{
		}

		template <std::convertible_to<Iterator> Other>
		constexpr explicit(false) basic_const_iterator(basic_const_iterator<Other> current) AZO_NOEXCEPT_EXPR(Iterator(std::move(current).base()))
			: m_current(std::move(current).base())
		{
		}

		template <detail_const_iterator::different_from<basic_const_iterator> Other>
		requires std::convertible_to<Other, Iterator>
		constexpr explicit(false) basic_const_iterator(Other && current) AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<Iterator, Other &&>)
			: m_current(AZO_FWD(current))
		{
		}

		[[nodiscard]] constexpr const Iterator & base() const & AZO_NOEXCEPT
		{
			return m_current;
		}

		[[nodiscard]] constexpr Iterator base() && AZO_NOEXCEPT_COND(std::is_nothrow_convertible_v<Iterator &&, Iterator>)
		{
			return std::move(m_current);
		}

		[[nodiscard]] constexpr reference operator*() const
		{
			return static_cast<reference>(*m_current);
		}

		[[nodiscard]] constexpr const auto * operator->() const
		requires std::is_lvalue_reference_v<std::iter_reference_t<Iterator>> && std::same_as<std::remove_cvref_t<std::iter_reference_t<Iterator>>, value_type>
		{
			if constexpr (std::contiguous_iterator<Iterator>)
			{
				return std::to_address(m_current);
			}
			else
			{
				return std::addressof(*m_current);
			}
		}

		constexpr basic_const_iterator & operator++()
		{
			++m_current;

			return *this;
		}

		constexpr void operator++(int)
		{
			++m_current;
		}

		constexpr basic_const_iterator operator++(int)
		requires std::forward_iterator<Iterator>
		{
			auto previous = *this;
			++m_current;

			return previous;
		}

		constexpr basic_const_iterator & operator--()
		requires std::bidirectional_iterator<Iterator>
		{
			--m_current;

			return *this;
		}

		constexpr basic_const_iterator operator--(int)
		requires std::bidirectional_iterator<Iterator>
		{
			auto previous = *this;
			--m_current;

			return previous;
		}

		constexpr basic_const_iterator & operator+=(difference_type count)
		requires std::random_access_iterator<Iterator>
		{
			m_current += count;

			return *this;
		}

		constexpr basic_const_iterator & operator-=(difference_type count)
		requires std::random_access_iterator<Iterator>
		{
			m_current -= count;

			return *this;
		}

		[[nodiscard]] constexpr reference operator[](difference_type count) const
		requires std::random_access_iterator<Iterator>
		{
			return static_cast<reference>(m_current[count]);
		}

		template <std::sentinel_for<Iterator> Sentinel>
		[[nodiscard]] constexpr bool operator==(const Sentinel & sentinel) const
		{
			return m_current == sentinel;
		}

		template <detail_const_iterator::not_a_const_iterator Constant>
		requires detail_const_iterator::constant_iterator<Constant> && std::convertible_to<const Iterator &, Constant>
		[[nodiscard]] constexpr explicit(false) operator Constant() const &
		{
			return m_current;
		}

		template <detail_const_iterator::not_a_const_iterator Constant>
		requires detail_const_iterator::constant_iterator<Constant> && std::convertible_to<Iterator, Constant>
		[[nodiscard]] constexpr explicit(false) operator Constant() &&
		{
			return std::move(m_current);
		}

		[[nodiscard]] constexpr bool operator<(const basic_const_iterator & other) const
		requires std::random_access_iterator<Iterator>
		{
			return m_current < other.m_current;
		}

		[[nodiscard]] constexpr bool operator>(const basic_const_iterator & other) const
		requires std::random_access_iterator<Iterator>
		{
			return m_current > other.m_current;
		}

		[[nodiscard]] constexpr bool operator<=(const basic_const_iterator & other) const
		requires std::random_access_iterator<Iterator>
		{
			return m_current <= other.m_current;
		}

		[[nodiscard]] constexpr bool operator>=(const basic_const_iterator & other) const
		requires std::random_access_iterator<Iterator>
		{
			return m_current >= other.m_current;
		}

		[[nodiscard]] constexpr auto operator<=>(const basic_const_iterator & other) const
		requires std::random_access_iterator<Iterator> && std::three_way_comparable<Iterator>
		{
			return m_current <=> other.m_current;
		}

		template <detail_const_iterator::different_from<basic_const_iterator> Other>
		[[nodiscard]] constexpr bool operator<(const Other & other) const
		requires std::random_access_iterator<Iterator> && std::totally_ordered_with<Iterator, Other>
		{
			return m_current < other;
		}

		template <detail_const_iterator::different_from<basic_const_iterator> Other>
		[[nodiscard]] constexpr bool operator>(const Other & other) const
		requires std::random_access_iterator<Iterator> && std::totally_ordered_with<Iterator, Other>
		{
			return m_current > other;
		}

		template <detail_const_iterator::different_from<basic_const_iterator> Other>
		[[nodiscard]] constexpr bool operator<=(const Other & other) const
		requires std::random_access_iterator<Iterator> && std::totally_ordered_with<Iterator, Other>
		{
			return m_current <= other;
		}

		template <detail_const_iterator::different_from<basic_const_iterator> Other>
		[[nodiscard]] constexpr bool operator>=(const Other & other) const
		requires std::random_access_iterator<Iterator> && std::totally_ordered_with<Iterator, Other>
		{
			return m_current >= other;
		}

		template <detail_const_iterator::different_from<basic_const_iterator> Other>
		[[nodiscard]] constexpr auto operator<=>(const Other & other) const
		requires std::random_access_iterator<Iterator> && std::totally_ordered_with<Iterator, Other> && std::three_way_comparable_with<Iterator, Other>
		{
			return m_current <=> other;
		}

		template <detail_const_iterator::not_a_const_iterator Left, std::same_as<Iterator> Right>
		[[nodiscard]] friend constexpr bool operator<(const Left & left, const basic_const_iterator<Right> & right)
		requires std::random_access_iterator<Iterator> && std::totally_ordered_with<Iterator, Left>
		{
			return left < right.base();
		}

		template <detail_const_iterator::not_a_const_iterator Left, std::same_as<Iterator> Right>
		[[nodiscard]] friend constexpr bool operator>(const Left & left, const basic_const_iterator<Right> & right)
		requires std::random_access_iterator<Iterator> && std::totally_ordered_with<Iterator, Left>
		{
			return left > right.base();
		}

		template <detail_const_iterator::not_a_const_iterator Left, std::same_as<Iterator> Right>
		[[nodiscard]] friend constexpr bool operator<=(const Left & left, const basic_const_iterator<Right> & right)
		requires std::random_access_iterator<Iterator> && std::totally_ordered_with<Iterator, Left>
		{
			return left <= right.base();
		}

		template <detail_const_iterator::not_a_const_iterator Left, std::same_as<Iterator> Right>
		[[nodiscard]] friend constexpr bool operator>=(const Left & left, const basic_const_iterator<Right> & right)
		requires std::random_access_iterator<Iterator> && std::totally_ordered_with<Iterator, Left>
		{
			return left >= right.base();
		}

		[[nodiscard]] friend constexpr basic_const_iterator operator+(const basic_const_iterator & iterator, difference_type count)
		requires std::random_access_iterator<Iterator>
		{
			return basic_const_iterator(iterator.m_current + count);
		}

		[[nodiscard]] friend constexpr basic_const_iterator operator+(difference_type count, const basic_const_iterator & iterator)
		requires std::random_access_iterator<Iterator>
		{
			return basic_const_iterator(iterator.m_current + count);
		}

		[[nodiscard]] friend constexpr basic_const_iterator operator-(const basic_const_iterator & iterator, difference_type count)
		requires std::random_access_iterator<Iterator>
		{
			return basic_const_iterator(iterator.m_current - count);
		}

		template <std::sized_sentinel_for<Iterator> Sentinel>
		[[nodiscard]] constexpr difference_type operator-(const Sentinel & sentinel) const
		{
			return m_current - sentinel;
		}

		template <detail_const_iterator::not_a_const_iterator Sentinel>
		requires std::sized_sentinel_for<Sentinel, Iterator>
		[[nodiscard]] friend constexpr difference_type operator-(const Sentinel & sentinel, const basic_const_iterator & iterator)
		{
			return sentinel - iterator.m_current;
		}

		[[nodiscard]] friend constexpr rvalue_reference iter_move(const basic_const_iterator & iterator) AZO_NOEXCEPT_EXPR(
			static_cast<rvalue_reference>(std::ranges::iter_move(iterator.m_current)))
		{
			return static_cast<rvalue_reference>(std::ranges::iter_move(iterator.m_current));
		}

	private:
		Iterator m_current = Iterator();
	};

	template <std::input_iterator Iterator>
	using const_iterator = std::conditional_t<detail_const_iterator::constant_iterator<Iterator>, Iterator, basic_const_iterator<Iterator>>;

	namespace detail_const_iterator
	{
		template <typename Sentinel>
		struct const_sentinel_for
		{
			using type = Sentinel;
		};

		template <std::input_iterator Sentinel>
		struct const_sentinel_for<Sentinel>
		{
			using type = const_iterator<Sentinel>;
		};
	} // namespace detail_const_iterator

	template <std::semiregular Sentinel>
	using const_sentinel = typename detail_const_iterator::const_sentinel_for<Sentinel>::type;

	template <std::input_iterator Iterator>
	[[nodiscard]] constexpr const_iterator<Iterator> make_const_iterator(Iterator iterator)
	{
		return iterator;
	}

	template <std::semiregular Sentinel>
	[[nodiscard]] constexpr const_sentinel<Sentinel> make_const_sentinel(Sentinel sentinel)
	{
		return sentinel;
	}
} // namespace azo

template <typename Iterator, std::common_with<Iterator> Other>
requires std::input_iterator<std::common_type_t<Iterator, Other>>
struct std::common_type<azo::basic_const_iterator<Iterator>, Other>
{
	using type = azo::basic_const_iterator<std::common_type_t<Iterator, Other>>;
};

template <typename Iterator, std::common_with<Iterator> Other>
requires std::input_iterator<std::common_type_t<Iterator, Other>>
struct std::common_type<Other, azo::basic_const_iterator<Iterator>>
{
	using type = azo::basic_const_iterator<std::common_type_t<Iterator, Other>>;
};

template <typename Iterator, std::common_with<Iterator> Other>
requires std::input_iterator<std::common_type_t<Iterator, Other>>
struct std::common_type<azo::basic_const_iterator<Iterator>, azo::basic_const_iterator<Other>>
{
	using type = azo::basic_const_iterator<std::common_type_t<Iterator, Other>>;
};
