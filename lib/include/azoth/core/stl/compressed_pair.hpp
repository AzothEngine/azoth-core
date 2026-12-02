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

#include "__detail/ebo.hpp"

#include <compare>
#include <concepts>
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace azo
{
	template <class First, class Second, class = void>
	class compressed_pair;

	namespace detail_stl
	{
		// Tag gives identical element types distinct wrapper bases.
		template <class Type, std::size_t, class = void>
		struct compressed_pair_element
		{
			using reference		  = Type &;
			using const_reference = Type const &;

			template <class Dummy = Type>
			constexpr compressed_pair_element() AZO_NOEXCEPT_COND(std::is_nothrow_default_constructible_v<Type>)
			requires(std::is_default_constructible_v<Dummy>)
			{
			}

			template <class Arg>
			explicit constexpr compressed_pair_element(Arg && arg) AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<Type, Arg>)
			requires(!std::same_as<std::remove_cvref_t<Arg>, compressed_pair_element> && std::is_constructible_v<Type, Arg>)
				: m_value(AZO_FWD(arg)) // NOLINT(cppcoreguidelines-pro-bounds-array-to-pointer-decay). Preserve array constructor arguments.
			{
			}

			template <class... Args, std::size_t... Index>
			constexpr compressed_pair_element(std::tuple<Args...> & args, [[maybe_unused]] std::index_sequence<Index...> indices) AZO_NOEXCEPT_COND(
				std::is_nothrow_constructible_v<Type, Args...>)
			requires(std::is_constructible_v<Type, Args...>)
				// NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-array-to-pointer-decay). Preserve array arguments.
				: m_value(std::forward<Args>(std::get<Index>(args))...)
			{
			}

			[[nodiscard]] constexpr reference get() AZO_NOEXCEPT
			{
				return m_value;
			}

			[[nodiscard]] constexpr const_reference get() const AZO_NOEXCEPT
			{
				return m_value;
			}

		private:
			Type m_value{}; // NOLINT(*-avoid-const-or-ref-data-members). Preserve the selected element type.
		};

		template <class Type, std::size_t Tag>
		struct compressed_pair_element<Type, Tag, std::enable_if_t<EboEligible<Type>>> : Type
		{
			using reference		  = Type &;
			using const_reference = Type const &;
			using base_type		  = Type;

			template <class Dummy = Type>
			constexpr compressed_pair_element() AZO_NOEXCEPT_COND(std::is_nothrow_default_constructible_v<base_type>)
			requires(std::is_default_constructible_v<Dummy>)
				: base_type{}
			{
			}

			template <class Arg>
			explicit constexpr compressed_pair_element(Arg && arg) AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<base_type, Arg>)
			requires(!std::same_as<std::remove_cvref_t<Arg>, compressed_pair_element> && std::is_constructible_v<base_type, Arg>)
				: base_type(AZO_FWD(arg))
			{
			}

			template <class... Args, std::size_t... Index>
			constexpr compressed_pair_element(std::tuple<Args...> & args, [[maybe_unused]] std::index_sequence<Index...> indices) AZO_NOEXCEPT_COND(
				std::is_nothrow_constructible_v<base_type, Args...>)
			requires(std::is_constructible_v<base_type, Args...>)
				: base_type(std::forward<Args>(std::get<Index>(args))...)
			{
			}

			[[nodiscard]] constexpr reference get() AZO_NOEXCEPT
			{
				return *this;
			}

			[[nodiscard]] constexpr const_reference get() const AZO_NOEXCEPT
			{
				return *this;
			}
		};
	} // namespace detail_stl

	template <class First, class Second, class>
	// NOLINTNEXTLINE(misc-multiple-inheritance). Tagged element bases provide empty base optimization.
	class compressed_pair final : detail_stl::compressed_pair_element<First, 0u>, detail_stl::compressed_pair_element<Second, 1u>
	{
		using first_base  = detail_stl::compressed_pair_element<First, 0u>;
		using second_base = detail_stl::compressed_pair_element<Second, 1u>;

	public:
		using first_type  = First;
		using second_type = Second;

		template <bool Dummy = true>
		constexpr compressed_pair() AZO_NOEXCEPT_COND(std::is_nothrow_default_constructible_v<first_base> && std::is_nothrow_default_constructible_v<second_base>)
		requires(Dummy && std::is_default_constructible_v<first_type> && std::is_default_constructible_v<second_type>)
			: first_base{},
			  second_base{}
		{
		}

		template <class Arg, class Other>
		constexpr compressed_pair(Arg && arg, Other && other) AZO_NOEXCEPT_COND(
			std::is_nothrow_constructible_v<first_base, Arg> && std::is_nothrow_constructible_v<second_base, Other>)
		requires(std::is_constructible_v<first_type, Arg> && std::is_constructible_v<second_type, Other>)
			: first_base{ AZO_FWD(arg) },
			  second_base{ AZO_FWD(other) }
		{
		}

		template <class... Args, class... Other>
		constexpr compressed_pair([[maybe_unused]] std::piecewise_construct_t piecewise, std::tuple<Args...> args, std::tuple<Other...> other) AZO_NOEXCEPT_COND(
			std::is_nothrow_constructible_v<first_type, Args...> && std::is_nothrow_constructible_v<second_type, Other...>)
		requires(std::is_constructible_v<first_type, Args...> && std::is_constructible_v<second_type, Other...>)
			: first_base{ args, std::index_sequence_for<Args...>{} },
			  second_base{ other, std::index_sequence_for<Other...>{} }
		{
		}

		template <class U, class V>
		explicit(!std::is_convertible_v<U const &, first_type> || !std::is_convertible_v<V const &, second_type>) constexpr compressed_pair(
			std::pair<U, V> const & other) AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<first_type, U const &> &&
													std::is_nothrow_constructible_v<second_type, V const &>)
		requires(std::is_constructible_v<first_type, U const &> && std::is_constructible_v<second_type, V const &>)
			: compressed_pair(other.first, other.second)
		{
		}

		template <class U, class V>
		explicit(!std::is_convertible_v<U &&, first_type> || !std::is_convertible_v<V &&, second_type>) constexpr compressed_pair(
			// NOLINTNEXTLINE(*-rvalue-reference-param-not-moved). Forward members separately to preserve references.
			std::pair<U, V> && other) AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<first_type, U &&> && std::is_nothrow_constructible_v<second_type, V &&>)
		requires(std::is_constructible_v<first_type, U &&> && std::is_constructible_v<second_type, V &&>)
			: compressed_pair(std::forward<U>(other.first), std::forward<V>(other.second))
		{
		}

		template <class U, class V>
		constexpr compressed_pair & operator=(std::pair<U, V> const & other) AZO_NOEXCEPT_COND(
			std::is_nothrow_assignable_v<first_type &, U const &> && std::is_nothrow_assignable_v<second_type &, V const &>)
		requires(std::is_assignable_v<first_type &, U const &> && std::is_assignable_v<second_type &, V const &>)
		{
			first()	 = other.first;
			second() = other.second;

			return *this;
		}

		template <class U, class V>
		// NOLINTNEXTLINE(*-rvalue-reference-param-not-moved). Forward members separately to preserve references.
		constexpr compressed_pair & operator=(std::pair<U, V> && other) AZO_NOEXCEPT_COND(
			std::is_nothrow_assignable_v<first_type &, U &&> && std::is_nothrow_assignable_v<second_type &, V &&>)
		requires(std::is_assignable_v<first_type &, U &&> && std::is_assignable_v<second_type &, V &&>)
		{
			first()	 = std::forward<U>(other.first);
			second() = std::forward<V>(other.second);

			return *this;
		}

		// NOLINTNEXTLINE(*-explicit-constructor,misc-explicit-constructor). Implicit conversion provides std pair interoperability.
		constexpr operator std::pair<first_type, second_type>() const
			AZO_NOEXCEPT_COND(std::is_nothrow_copy_constructible_v<first_type> && std::is_nothrow_copy_constructible_v<second_type>)
		requires(std::is_copy_constructible_v<first_type> && std::is_copy_constructible_v<second_type>)
		{
			return { first(), second() };
		}

		[[nodiscard]] constexpr first_type & first() AZO_NOEXCEPT
		{
			return static_cast<first_base &>(*this).get();
		}

		[[nodiscard]] constexpr first_type const & first() const AZO_NOEXCEPT
		{
			return static_cast<first_base const &>(*this).get();
		}

		[[nodiscard]] constexpr second_type & second() AZO_NOEXCEPT
		{
			return static_cast<second_base &>(*this).get();
		}

		[[nodiscard]] constexpr second_type const & second() const AZO_NOEXCEPT
		{
			return static_cast<second_base const &>(*this).get();
		}

		// Hides the element bases' get so structured bindings find one member get.
		template <std::size_t I>
		[[nodiscard]] constexpr decltype(auto) get() & AZO_NOEXCEPT
		{
			static_assert(I < 2, "get<I>(compressed_pair): index out of range");
			if constexpr (I == 0)
			{
				return first();
			}
			else
			{
				return second();
			}
		}

		template <std::size_t I>
		[[nodiscard]] constexpr decltype(auto) get() const & AZO_NOEXCEPT
		{
			static_assert(I < 2, "get<I>(compressed_pair): index out of range");
			if constexpr (I == 0)
			{
				return first();
			}
			else
			{
				return second();
			}
		}

		template <std::size_t I>
		[[nodiscard]] constexpr decltype(auto) get() && AZO_NOEXCEPT
		{
			static_assert(I < 2, "get<I>(compressed_pair): index out of range");
			if constexpr (I == 0)
			{
				return std::forward<First>(first());
			}
			else
			{
				return std::forward<Second>(second());
			}
		}

		template <std::size_t I>
		[[nodiscard]] constexpr decltype(auto) get() const && AZO_NOEXCEPT
		{
			static_assert(I < 2, "get<I>(compressed_pair): index out of range");
			if constexpr (I == 0)
			{
				return std::forward<First const>(first());
			}
			else
			{
				return std::forward<Second const>(second());
			}
		}

		constexpr void swap(compressed_pair & other) AZO_NOEXCEPT_COND(std::is_nothrow_swappable_v<first_type> && std::is_nothrow_swappable_v<second_type>)
		requires(std::is_swappable_v<first_type> && std::is_swappable_v<second_type>)
		{
			using std::swap;
			swap(first(), other.first());
			swap(second(), other.second());
		}
	};

	template <class T, class U>
	compressed_pair(T &&, U &&) -> compressed_pair<std::decay_t<T>, std::decay_t<U>>;

	template <class T, class U>
	requires(std::is_swappable_v<T> && std::is_swappable_v<U>)
	constexpr void swap(compressed_pair<T, U> & lhs, compressed_pair<T, U> & rhs) AZO_NOEXCEPT_EXPR(lhs.swap(rhs))
	{
		lhs.swap(rhs);
	}

	template <class T, class U>
	[[nodiscard]] constexpr bool operator==(compressed_pair<T, U> const & lhs, compressed_pair<T, U> const & rhs)
	{
		return lhs.first() == rhs.first() && lhs.second() == rhs.second();
	}

	template <class T, class U>
	[[nodiscard]] constexpr auto operator<=>(compressed_pair<T, U> const & lhs, compressed_pair<T, U> const & rhs)
	{
		using Category = std::common_comparison_category_t<decltype(lhs.first() <=> rhs.first()), decltype(lhs.second() <=> rhs.second())>;

		if (Category const cmp = lhs.first() <=> rhs.first(); cmp != 0)
		{
			return cmp;
		}

		return static_cast<Category>(lhs.second() <=> rhs.second());
	}

	template <std::size_t I, class First, class Second>
	[[nodiscard]] constexpr decltype(auto) get(compressed_pair<First, Second> & p) AZO_NOEXCEPT
	{
		return p.template get<I>();
	}

	template <std::size_t I, class First, class Second>
	[[nodiscard]] constexpr decltype(auto) get(compressed_pair<First, Second> const & p) AZO_NOEXCEPT
	{
		return p.template get<I>();
	}

	template <std::size_t I, class First, class Second>
	[[nodiscard]] constexpr decltype(auto) get(compressed_pair<First, Second> && p) AZO_NOEXCEPT
	{
		return std::move(p).template get<I>();
	}

	template <std::size_t I, class First, class Second>
	[[nodiscard]] constexpr decltype(auto) get(compressed_pair<First, Second> const && p) AZO_NOEXCEPT
	{
		return std::move(p).template get<I>();
	}

	template <class T, class U>
	requires(std::is_constructible_v<compressed_pair<std::decay_t<T>, std::decay_t<U>>, T &&, U &&>)
	[[nodiscard]] constexpr compressed_pair<std::decay_t<T>, std::decay_t<U>> make_compressed_pair(T && t, U && u)
		AZO_NOEXCEPT_EXPR(compressed_pair<std::decay_t<T>, std::decay_t<U>>(AZO_FWD(t), AZO_FWD(u)))
	{
		return compressed_pair<std::decay_t<T>, std::decay_t<U>>(AZO_FWD(t), AZO_FWD(u));
	}
} // namespace azo

namespace std
{
	template <class First, class Second>
	struct tuple_size<azo::compressed_pair<First, Second>> : std::integral_constant<std::size_t, 2>
	{
	};

	template <std::size_t Index, class First, class Second>
	struct tuple_element<Index, azo::compressed_pair<First, Second>> : std::conditional<Index == 0, First, Second>
	{
		static_assert(Index < 2, "compressed_pair index out of range");
	};
} // namespace std
