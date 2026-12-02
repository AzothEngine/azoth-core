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
#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include "__detail/ebo.hpp"

#include <compare>
#include <cstddef>
#include <functional>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

namespace azo
{
	template <class... Ts>
	class compressed_tuple;

	template <std::size_t I, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> & t) AZO_NOEXCEPT;

	template <std::size_t I, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> const & t) AZO_NOEXCEPT;

	template <std::size_t I, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> && t) AZO_NOEXCEPT;

	template <std::size_t I, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> const && t) AZO_NOEXCEPT;

	namespace detail_stl
	{
		template <std::size_t I, class... Ts>
		struct nth_type;

		template <class T0, class... Ts>
		struct nth_type<0, T0, Ts...>
		{
			using type = T0;
		};

		template <std::size_t I, class T0, class... Ts>
		struct nth_type<I, T0, Ts...>
		{
			static_assert(I < 1 + sizeof...(Ts), "compressed_tuple: index out of range");
			using type = nth_type<I - 1, Ts...>::type;
		};

		template <std::size_t I, class... Ts>
		using nth_type_t = nth_type<I, Ts...>::type;

		template <class T, class... Ts>
		inline constexpr std::size_t TypeCount = (0u + ... + (std::is_same_v<T, Ts> ? 1u : 0u));

		template <class T, class... Ts>
		struct type_index;

		template <class T, class... Ts>
		struct type_index<T, T, Ts...> : std::integral_constant<std::size_t, 0>
		{
		};

		template <class T, class U, class... Ts>
		struct type_index<T, U, Ts...> : std::integral_constant<std::size_t, 1 + type_index<T, Ts...>::value>
		{
		};

		template <std::size_t I, class T, bool UseEbo = EboEligible<T>>
		class tuple_leaf;

		template <std::size_t I, class T>
		class tuple_leaf<I, T, true> : T
		{
		public:
			using value_type = T;

			constexpr tuple_leaf() = default;

			template <class U>
			constexpr explicit tuple_leaf(std::in_place_t /*unused*/, U && u)
			requires(std::is_constructible_v<T, U &&>)
				: T(AZO_FWD(u))
			{
			}

			constexpr value_type & val_ref() & AZO_NOEXCEPT
			{
				return static_cast<value_type &>(static_cast<T &>(*this));
			}

			[[nodiscard]] constexpr value_type const & val_ref() const & AZO_NOEXCEPT
			{
				return static_cast<value_type const &>(static_cast<T const &>(*this));
			}

			constexpr value_type && val_ref() && AZO_NOEXCEPT
			{
				return static_cast<value_type &&>(static_cast<T &&>(*this));
			}

			[[nodiscard]] constexpr value_type const && val_ref() const && AZO_NOEXCEPT
			{
				return static_cast<value_type const &&>(static_cast<T const &&>(*this));
			}
		};

		template <std::size_t I, class T>
		class tuple_leaf<I, T, false>
		{
		public:
			using value_type = T;

			constexpr tuple_leaf() = default;

			template <class U>
			constexpr explicit tuple_leaf(std::in_place_t /*unused*/, U && u)
			requires(std::is_constructible_v<value_type, U &&>)
				: m_value(AZO_FWD(u))
			{
			}

			constexpr value_type & val_ref() & AZO_NOEXCEPT
			{
				return m_value;
			}

			[[nodiscard]] constexpr value_type const & val_ref() const & AZO_NOEXCEPT
			{
				return m_value;
			}

			constexpr value_type && val_ref() && AZO_NOEXCEPT
			{
				return std::move(m_value);
			}

			[[nodiscard]] constexpr value_type const && val_ref() const && AZO_NOEXCEPT
			{
				return std::move(m_value);
			}

		private:
			AZO_ATTR_NO_UNIQUE_ADDRESS value_type m_value{};
		};

		// Reference elements store the address and return the referent.
		template <std::size_t I, class U>
		class tuple_leaf<I, U &, false>
		{
		public:
			using value_type = U &;

			tuple_leaf() = delete;

			constexpr explicit tuple_leaf(std::in_place_t /*unused*/, U & u) AZO_NOEXCEPT : m_ptr(std::addressof(u)) {}

			[[nodiscard]] constexpr U & val_ref() const AZO_NOEXCEPT
			{
				return *m_ptr;
			}

		private:
			U * m_ptr;
		};

		template <std::size_t I, class U>
		class tuple_leaf<I, U &&, false>
		{
		public:
			using value_type = U &&;

			tuple_leaf() = delete;

			// NOLINTNEXTLINE(*-rvalue-reference-param-not-moved): A reference element binds to u and must not move from it.
			constexpr explicit tuple_leaf(std::in_place_t /*unused*/, U && u) AZO_NOEXCEPT : m_ptr(std::addressof(u)) {}

			constexpr U & val_ref() const & AZO_NOEXCEPT
			{
				return *m_ptr;
			}

			constexpr U && val_ref() const && AZO_NOEXCEPT
			{
				return std::move(*m_ptr);
			}

		private:
			U * m_ptr;
		};

		template <class A, class B>
		struct concat_seq;

		template <std::size_t... A, std::size_t... B>
		struct concat_seq<std::index_sequence<A...>, std::index_sequence<B...>>
		{
			using type = std::index_sequence<A..., B...>;
		};

		template <std::size_t I, class... Ts>
		struct leaf_info
		{
			using elem_type					   = nth_type_t<I, Ts...>;
			using leaf_type					   = tuple_leaf<I, elem_type>;
			static constexpr std::size_t Align = alignof(leaf_type);
			static constexpr std::size_t Size  = sizeof(leaf_type);
		};

		// Storage order: higher alignment first, then larger size, then lower declaration index.
		template <std::size_t A, std::size_t B, class... Ts>
		struct better_index
			: std::bool_constant<(leaf_info<A, Ts...>::Align > leaf_info<B, Ts...>::Align) ||
								 (leaf_info<A, Ts...>::Align == leaf_info<B, Ts...>::Align && (leaf_info<A, Ts...>::Size > leaf_info<B, Ts...>::Size)) ||
								 (leaf_info<A, Ts...>::Align == leaf_info<B, Ts...>::Align && (leaf_info<A, Ts...>::Size == leaf_info<B, Ts...>::Size) &&
									 A < B)>
		{
		};

		template <std::size_t Best, class Seq, class... Ts>
		struct best_of_seq;

		template <std::size_t Best, class... Ts>
		struct best_of_seq<Best, std::index_sequence<>, Ts...> : std::integral_constant<std::size_t, Best>
		{
		};

		template <std::size_t Best, std::size_t Cur, std::size_t... Rest, class... Ts>
		struct best_of_seq<Best, std::index_sequence<Cur, Rest...>, Ts...>
			: best_of_seq<better_index<Cur, Best, Ts...>::value ? Cur : Best, std::index_sequence<Rest...>, Ts...>
		{
		};

		template <class Seq, class... Ts>
		struct best_index;

		template <std::size_t First, std::size_t... Rest, class... Ts>
		struct best_index<std::index_sequence<First, Rest...>, Ts...> : best_of_seq<First, std::index_sequence<Rest...>, Ts...>
		{
		};

		template <std::size_t Remove, class Seq>
		struct remove_index;

		template <std::size_t Remove>
		struct remove_index<Remove, std::index_sequence<>>
		{
			using type = std::index_sequence<>;
		};

		template <std::size_t Remove, std::size_t First, std::size_t... Rest>
		struct remove_index<Remove, std::index_sequence<First, Rest...>>
		{
			using tail = remove_index<Remove, std::index_sequence<Rest...>>::type;
			using type = std::conditional_t<(First == Remove), tail, typename concat_seq<std::index_sequence<First>, tail>::type>;
		};

		template <class Seq, class... Ts>
		struct sort_indices;

		template <class... Ts>
		struct sort_indices<std::index_sequence<>, Ts...>
		{
			using type = std::index_sequence<>;
		};

		template <std::size_t First, std::size_t... Rest, class... Ts>
		struct sort_indices<std::index_sequence<First, Rest...>, Ts...>
		{
			using seq						  = std::index_sequence<First, Rest...>;
			static constexpr std::size_t Best = best_index<seq, Ts...>::value;
			using remaining					  = remove_index<Best, seq>::type;
			using tail						  = sort_indices<remaining, Ts...>::type;
			using type						  = concat_seq<std::index_sequence<Best>, tail>::type;
		};

		template <std::size_t I, class U0, class... Us>
		constexpr decltype(auto) pack_arg(U0 && u0, Us &&... us) AZO_NOEXCEPT
		{
			if constexpr (I == 0)
			{
				return AZO_FWD(u0);
			}
			else
			{
				return pack_arg<I - 1>(AZO_FWD(us)...);
			}
		}

		// Inherits the leaves in storage order and exposes them by declaration index.
		template <class ElemSeq, class BaseSeq, class... Ts>
		class tuple_impl;

		template <std::size_t... Es, std::size_t... Bs, class... Ts>
		// NOLINTNEXTLINE(misc-multiple-inheritance): One base per element lets empty elements take no storage.
		class tuple_impl<std::index_sequence<Es...>, std::index_sequence<Bs...>, Ts...> : tuple_leaf<Bs, nth_type_t<Bs, Ts...>>...
		{
		public:
			constexpr tuple_impl() = default;

			template <class... Us>
			constexpr explicit tuple_impl(std::in_place_t /*unused*/, Us &&... us)
			requires((sizeof...(Us) == sizeof...(Ts)) &&
					 (std::is_constructible_v<tuple_leaf<Es, nth_type_t<Es, Ts...>>, std::in_place_t, nth_type_t<Es, Us...> &&> && ...))
				// NOLINTNEXTLINE(bugprone-use-after-move): Bs is a permutation and pack_arg<Bs> returns one argument so each is consumed once.
				: tuple_leaf<Bs, nth_type_t<Bs, Ts...>>(std::in_place, pack_arg<Bs>(AZO_FWD(us)...))...
			{
			}

			template <std::size_t I>
			constexpr decltype(auto) leaf_get() & AZO_NOEXCEPT
			{
				using t = nth_type_t<I, Ts...>;

				return static_cast<tuple_leaf<I, t> &>(*this).val_ref();
			}

			template <std::size_t I>
			[[nodiscard]] constexpr decltype(auto) leaf_get() const & AZO_NOEXCEPT
			{
				using t = nth_type_t<I, Ts...>;

				return static_cast<tuple_leaf<I, t> const &>(*this).val_ref();
			}

			template <std::size_t I>
			constexpr decltype(auto) leaf_get() && AZO_NOEXCEPT
			{
				using t = nth_type_t<I, Ts...>;

				return static_cast<tuple_leaf<I, t> &&>(*this).val_ref();
			}

			template <std::size_t I>
			[[nodiscard]] constexpr decltype(auto) leaf_get() const && AZO_NOEXCEPT
			{
				using t = nth_type_t<I, Ts...>;

				return static_cast<tuple_leaf<I, t> const &&>(*this).val_ref();
			}
		};

		using std::get;

		// An unqualified get supports both std tuples and compressed_tuple.
		template <std::size_t I, class T>
		constexpr decltype(auto) adl_get(T && t) AZO_NOEXCEPT_EXPR(get<I>(AZO_FWD(t)))
		{
			return get<I>(AZO_FWD(t));
		}

		template <class>
		struct is_compressed_tuple : std::false_type
		{
		};

		template <class... Ts>
		struct is_compressed_tuple<compressed_tuple<Ts...>> : std::true_type
		{
		};

		template <class T>
		inline constexpr bool IsCompressedTupleV = is_compressed_tuple<std::decay_t<T>>::value;

		template <class Tuple, std::size_t... Is>
		constexpr auto to_compressed_tuple_impl(Tuple && t, std::index_sequence<Is...> /*unused*/)
		{
			using tt = std::remove_reference_t<Tuple>;
			using r	 = compressed_tuple<std::tuple_element_t<Is, tt>...>;

			// NOLINTNEXTLINE(bugprone-use-after-move): Each index appears once so each element of t is forwarded once.
			return r(adl_get<Is>(AZO_FWD(t))...);
		}

		template <class Tuple>
		constexpr auto to_compressed_tuple(Tuple && t)
		{
			using tt				 = std::remove_reference_t<Tuple>;
			constexpr std::size_t sn = std::tuple_size_v<tt>;

			return to_compressed_tuple_impl(AZO_FWD(t), std::make_index_sequence<sn>{});
		}

		template <class A, class B, std::size_t... Ia, std::size_t... Ib>
		constexpr auto concat_two_impl(A && a, B && b, std::index_sequence<Ia...> /*unused*/, std::index_sequence<Ib...> /*unused*/)
		{
			using ra = std::remove_reference_t<A>;
			using rb = std::remove_reference_t<B>;
			using r	 = compressed_tuple<std::tuple_element_t<Ia, ra>..., std::tuple_element_t<Ib, rb>...>;

			// NOLINTNEXTLINE(bugprone-use-after-move): Ia and Ib each list their indices once so each element is forwarded once.
			return r(adl_get<Ia>(AZO_FWD(a))..., adl_get<Ib>(AZO_FWD(b))...);
		}

		template <class A, class B>
		constexpr auto concat_two(A && a, B && b)
		{
			using ra				 = std::remove_reference_t<A>;
			using rb				 = std::remove_reference_t<B>;
			constexpr std::size_t na = std::tuple_size_v<ra>;
			constexpr std::size_t nb = std::tuple_size_v<rb>;

			return concat_two_impl(AZO_FWD(a), AZO_FWD(b), std::make_index_sequence<na>{}, std::make_index_sequence<nb>{});
		}

		template <class T1, class T2, std::size_t... Is>
		constexpr bool equal_impl(T1 const & a, T2 const & b, std::index_sequence<Is...> /*unused*/)
		{
			return ((adl_get<Is>(a) == adl_get<Is>(b)) && ...);
		}

		template <class T1, class T2, std::size_t... Is>
		constexpr auto compare_impl(T1 const & a, T2 const & b, std::index_sequence<Is...> /*unused*/)
		{
			using category = std::common_comparison_category_t<decltype(adl_get<Is>(a) <=> adl_get<Is>(b))...>;

			category result = category::equivalent;

			// Walk in declaration order and stop at the first element that is not equivalent.
			[[maybe_unused]] bool const decided = (((result = adl_get<Is>(a) <=> adl_get<Is>(b)) != 0) || ...);

			return result;
		}

		template <class F, class Tuple, std::size_t... Is>
		constexpr decltype(auto) apply_impl(F && f, Tuple && t, std::index_sequence<Is...> /*unused*/)
			AZO_NOEXCEPT_EXPR(std::invoke(AZO_FWD(f), adl_get<Is>(AZO_FWD(t))...))
		{
			// NOLINTNEXTLINE(bugprone-use-after-move): Each index appears once so each element of t is forwarded once.
			return std::invoke(AZO_FWD(f), adl_get<Is>(AZO_FWD(t))...);
		}

		template <class T, class Tuple, std::size_t... Is>
		constexpr T make_from_tuple_impl(Tuple && t, std::index_sequence<Is...> /*unused*/)
			AZO_NOEXCEPT_EXPR(T(adl_get<Is>(AZO_FWD(t))...))
		{
			// NOLINTNEXTLINE(bugprone-use-after-move): Each index appears once so each element of t is forwarded once.
			return T(adl_get<Is>(AZO_FWD(t))...);
		}

		template <class Tuple>
		using tuple_indices = std::make_index_sequence<std::tuple_size_v<std::remove_reference_t<Tuple>>>;

		template <class T, class Tuple, class Sequence = tuple_indices<Tuple>>
		inline constexpr bool ConstructibleFromTuple = false;

		template <class T, class Tuple, std::size_t... Is>
		inline constexpr bool ConstructibleFromTuple<T, Tuple, std::index_sequence<Is...>> =
			std::is_constructible_v<T, decltype(adl_get<Is>(std::declval<Tuple>()))...>;
	} // namespace detail_stl

	template <class... Ts>
	class compressed_tuple
		: detail_stl::tuple_impl<std::index_sequence_for<Ts...>, typename detail_stl::sort_indices<std::index_sequence_for<Ts...>, Ts...>::type, Ts...>
	{
		using elem_seq	= std::index_sequence_for<Ts...>;
		using base_seq	= detail_stl::sort_indices<elem_seq, Ts...>::type;
		using impl_type = detail_stl::tuple_impl<elem_seq, base_seq, Ts...>;

		// Reject mismatched arity first. The length-sensitive checks would be hard errors.
		template <class... Us>
		static constexpr bool PackConstructible = []
		{
			if constexpr (sizeof...(Us) == sizeof...(Ts))
			{
				return std::is_constructible_v<impl_type, std::in_place_t, Us &&...>;
			}
			else
			{
				return false;
			}
		}();

		template <class... Us>
		static constexpr bool PackConvertible = []
		{
			if constexpr (sizeof...(Us) == sizeof...(Ts))
			{
				return (std::is_convertible_v<Us &&, Ts> && ...);
			}
			else
			{
				return false;
			}
		}();

	public:
		constexpr compressed_tuple()						 = default;
		constexpr compressed_tuple(compressed_tuple const &) = default;
		constexpr compressed_tuple(compressed_tuple &&)		 = default;

		constexpr compressed_tuple & operator=(compressed_tuple const & other)
		requires((std::is_assignable_v<Ts &, Ts const &> && ...))
		{
			assignFrom(other, std::index_sequence_for<Ts...>{});

			return *this;
		}

		constexpr compressed_tuple & operator=(compressed_tuple && other)
		requires((std::is_assignable_v<Ts &, Ts &&> && ...))
		{
			assignFrom(std::move(other), std::index_sequence_for<Ts...>{});

			return *this;
		}

		// The single-element guard keeps this constructor from hiding the copy constructors.
		template <class... Us>
		constexpr explicit(false) compressed_tuple(Us &&... us)
		requires(PackConstructible<Us...> && PackConvertible<Us...> && !(sizeof...(Ts) == 1 && (detail_stl::IsCompressedTupleV<Us> || ...)))
			: impl_type(std::in_place, AZO_FWD(us)...)
		{
		}

		template <class... Us>
		explicit constexpr compressed_tuple(Us &&... us)
		requires(PackConstructible<Us...> && !PackConvertible<Us...> && !(sizeof...(Ts) == 1 && (detail_stl::IsCompressedTupleV<Us> || ...)))
			: impl_type(std::in_place, AZO_FWD(us)...)
		{
		}

		template <class... Us>
		constexpr explicit(false) compressed_tuple(compressed_tuple<Us...> const & other)
		requires((sizeof...(Us) == sizeof...(Ts)) && (std::is_constructible_v<Ts, Us const &> && ...) && (std::is_convertible_v<Us const &, Ts> && ...))
			: compressed_tuple(other, std::index_sequence_for<Ts...>{})
		{
		}

		template <class... Us>
		explicit constexpr compressed_tuple(compressed_tuple<Us...> const & other)
		requires((sizeof...(Us) == sizeof...(Ts)) && (std::is_constructible_v<Ts, Us const &> && ...) && !(std::is_convertible_v<Us const &, Ts> && ...))
			: compressed_tuple(other, std::index_sequence_for<Ts...>{})
		{
		}

		template <class... Us>
		constexpr explicit(false) compressed_tuple(compressed_tuple<Us...> && other)
		requires((sizeof...(Us) == sizeof...(Ts)) && (std::is_constructible_v<Ts, Us &&> && ...) && (std::is_convertible_v<Us &&, Ts> && ...))
			: compressed_tuple(std::move(other), std::index_sequence_for<Ts...>{})
		{
		}

		template <class... Us>
		explicit constexpr compressed_tuple(compressed_tuple<Us...> && other)
		requires((sizeof...(Us) == sizeof...(Ts)) && (std::is_constructible_v<Ts, Us &&> && ...) && !(std::is_convertible_v<Us &&, Ts> && ...))
			: compressed_tuple(std::move(other), std::index_sequence_for<Ts...>{})
		{
		}

		template <class... Us>
		constexpr compressed_tuple & operator=(compressed_tuple<Us...> const & other)
		requires((sizeof...(Us) == sizeof...(Ts)) && (std::is_assignable_v<Ts &, Us const &> && ...))
		{
			assignFrom(other, std::index_sequence_for<Ts...>{});

			return *this;
		}

		template <class... Us>
		constexpr compressed_tuple & operator=(compressed_tuple<Us...> && other)
		requires((sizeof...(Us) == sizeof...(Ts)) && (std::is_assignable_v<Ts &, Us &&> && ...))
		{
			assignFrom(std::move(other), std::index_sequence_for<Ts...>{});

			return *this;
		}

		constexpr void swap(compressed_tuple & other) AZO_NOEXCEPT_EXPR(swapImpl(other, std::index_sequence_for<Ts...>{}))
		requires((std::is_swappable_v<Ts> && ...))
		{
			swapImpl(other, std::index_sequence_for<Ts...>{});
		}

		template <std::size_t I>
		[[nodiscard]] constexpr decltype(auto) get() & AZO_NOEXCEPT
		{
			return impl_type::template leaf_get<I>();
		}

		template <std::size_t I>
		[[nodiscard]] constexpr decltype(auto) get() const & AZO_NOEXCEPT
		{
			return impl_type::template leaf_get<I>();
		}

		template <std::size_t I>
		[[nodiscard]] constexpr decltype(auto) get() && AZO_NOEXCEPT
		{
			return static_cast<impl_type &&>(*this).template leaf_get<I>();
		}

		template <std::size_t I>
		[[nodiscard]] constexpr decltype(auto) get() const && AZO_NOEXCEPT
		{
			return static_cast<impl_type const &&>(*this).template leaf_get<I>();
		}

	private:
		template <class Other, std::size_t... Is>
		constexpr compressed_tuple(Other && other, std::index_sequence<Is...> /*unused*/)
			// Each index appears once so each element of other is forwarded once.
			// NOLINTNEXTLINE(bugprone-use-after-move)
			: impl_type(std::in_place, detail_stl::adl_get<Is>(AZO_FWD(other))...)
		{
		}

		template <class Other, std::size_t... Is>
		constexpr void assignFrom(Other && other, std::index_sequence<Is...> /*unused*/)
		{
			// NOLINTNEXTLINE(bugprone-use-after-move): Each index appears once so each element of other is forwarded once.
			((detail_stl::adl_get<Is>(*this) = detail_stl::adl_get<Is>(AZO_FWD(other))), ...);
		}

		template <std::size_t... Is>
		constexpr void swapImpl(compressed_tuple & other, std::index_sequence<Is...> /*unused*/) AZO_NOEXCEPT_COND((std::is_nothrow_swappable_v<Ts> && ...))
		{
			using std::swap;
			(AZO_DISCARD(swap(detail_stl::adl_get<Is>(*this), detail_stl::adl_get<Is>(other))), ...);
		}
	};

	template <std::size_t I, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> & t) AZO_NOEXCEPT
	{
		return t.template get<I>();
	}

	template <std::size_t I, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> const & t) AZO_NOEXCEPT
	{
		return t.template get<I>();
	}

	template <std::size_t I, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> && t) AZO_NOEXCEPT
	{
		return std::move(t).template get<I>();
	}

	template <std::size_t I, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> const && t) AZO_NOEXCEPT
	{
		return std::move(t).template get<I>();
	}

	template <class T, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> & t) AZO_NOEXCEPT
	{
		static_assert(detail_stl::TypeCount<T, Ts...> == 1, "get<T>: T must occur exactly once");

		return azo::get<detail_stl::type_index<T, Ts...>::value>(t);
	}

	template <class T, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> const & t) AZO_NOEXCEPT
	{
		static_assert(detail_stl::TypeCount<T, Ts...> == 1, "get<T>: T must occur exactly once");

		return azo::get<detail_stl::type_index<T, Ts...>::value>(t);
	}

	template <class T, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> && t) AZO_NOEXCEPT
	{
		static_assert(detail_stl::TypeCount<T, Ts...> == 1, "get<T>: T must occur exactly once");

		return azo::get<detail_stl::type_index<T, Ts...>::value>(std::move(t));
	}

	template <class T, class... Ts>
	constexpr decltype(auto) get(compressed_tuple<Ts...> const && t) AZO_NOEXCEPT
	{
		static_assert(detail_stl::TypeCount<T, Ts...> == 1, "get<T>: T must occur exactly once");

		return azo::get<detail_stl::type_index<T, Ts...>::value>(std::move(t));
	}

	template <class... Ts>
	requires((std::is_swappable_v<Ts> && ...))
	constexpr void swap(compressed_tuple<Ts...> & a, compressed_tuple<Ts...> & b) AZO_NOEXCEPT_EXPR(a.swap(b))
	{
		a.swap(b);
	}

	template <class... Ts, class... Us>
	[[nodiscard]] constexpr bool operator==(compressed_tuple<Ts...> const & a, compressed_tuple<Us...> const & b)
	{
		static_assert(sizeof...(Ts) == sizeof...(Us), "compressed_tuple: size mismatch in comparison");

		return detail_stl::equal_impl(a, b, std::index_sequence_for<Ts...>{});
	}

	template <class... Ts, class... Us>
	[[nodiscard]] constexpr auto operator<=>(compressed_tuple<Ts...> const & a, compressed_tuple<Us...> const & b)
	{
		static_assert(sizeof...(Ts) == sizeof...(Us), "compressed_tuple: size mismatch in comparison");

		return detail_stl::compare_impl(a, b, std::index_sequence_for<Ts...>{});
	}

	template <class... Ts>
	[[nodiscard]] constexpr auto MakeTuple(Ts &&... xs)
	{
		return compressed_tuple<std::decay_t<Ts>...>(AZO_FWD(xs)...);
	}

	template <class... Ts>
	[[nodiscard]] constexpr auto ForwardAsTuple(Ts &&... xs) AZO_NOEXCEPT
	{
		return compressed_tuple<Ts &&...>(AZO_FWD(xs)...);
	}

	template <class... Ts>
	[[nodiscard]] constexpr auto Tie(Ts &... xs) AZO_NOEXCEPT
	{
		return compressed_tuple<Ts &...>(xs...);
	}

	template <class F, class Tuple>
	constexpr decltype(auto) Apply(F && f, Tuple && t)
		AZO_NOEXCEPT_EXPR(detail_stl::apply_impl(AZO_FWD(f), AZO_FWD(t), detail_stl::tuple_indices<Tuple>{}))
	{
		return detail_stl::apply_impl(AZO_FWD(f), AZO_FWD(t), detail_stl::tuple_indices<Tuple>{});
	}

	template <class T, class Tuple>
	requires(detail_stl::ConstructibleFromTuple<T, Tuple>)
	[[nodiscard]] constexpr T MakeFromTuple(Tuple && t)
		AZO_NOEXCEPT_EXPR(detail_stl::make_from_tuple_impl<T>(AZO_FWD(t), detail_stl::tuple_indices<Tuple>{}))
	{
		return detail_stl::make_from_tuple_impl<T>(AZO_FWD(t), detail_stl::tuple_indices<Tuple>{});
	}

	[[nodiscard]] constexpr auto TupleCat()
	{
		return compressed_tuple{};
	}

	template <class T0>
	[[nodiscard]] constexpr auto TupleCat(T0 && t0)
	{
		return detail_stl::to_compressed_tuple(AZO_FWD(t0));
	}

	template <class T0, class T1, class... Rest>
	[[nodiscard]] constexpr auto TupleCat(T0 && t0, T1 && t1, Rest &&... rest)
	{
		auto a	= detail_stl::to_compressed_tuple(AZO_FWD(t0));
		auto b	= detail_stl::to_compressed_tuple(AZO_FWD(t1));
		auto ab = detail_stl::concat_two(std::move(a), std::move(b));

		if constexpr (sizeof...(Rest) == 0)
		{
			return ab;
		}
		else
		{
			return azo::TupleCat(std::move(ab), AZO_FWD(rest)...);
		}
	}
} // namespace azo

namespace std
{
	template <class... Ts>
	struct tuple_size<azo::compressed_tuple<Ts...>> : std::integral_constant<std::size_t, sizeof...(Ts)>
	{
	};

	template <std::size_t I, class... Ts>
	struct tuple_element<I, azo::compressed_tuple<Ts...>>
	{
		using type = azo::detail_stl::nth_type_t<I, Ts...>;
	};
} // namespace std
