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

// Portions of this file are derived from Tsche's variant library, used under the MIT License:
// See: https://github.com/Tsche/variant
/*
 * MIT License
 *
 * Copyright (c) 2024 Tsche
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#pragma once

#include "azoth/core/stl/array.hpp"

#include <azoth/base/config/platform.hpp>
#include <azoth/base/pp/discard.hpp>
#include <azoth/base/pp/forward.hpp>
#include <azoth/base/pp/has_builtin.hpp>
#include <azoth/base/pp/noexcept.hpp>
#include <azoth/core/export/api.hpp>
#include <azoth/core/stl/array.hpp>
#include <azoth/core/stl/__detail/always_false.hpp>

#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <memory>
#include <numeric>
#include <type_traits>
#include <utility>
#include <version>

namespace azo::detail_variant
{
	// Keep the fallback out of ADL when std::forward_like is available.
#if __cpp_lib_forward_like < 202207L
	template <typename T, typename U>
	[[nodiscard]] constexpr auto && forward_like(U && obj) AZO_NOEXCEPT
	{
		if constexpr (std::is_const_v<std::remove_reference_t<T>>)
		{
			if constexpr (std::is_lvalue_reference_v<T &&>)
			{
				return static_cast<std::remove_reference_t<U> const &>(obj);
			}
			else
			{
				return static_cast<std::remove_reference_t<U> const &&>(obj);
			}
		}
		else
		{
			if constexpr (std::is_lvalue_reference_v<T &&>)
			{
				return static_cast<U &>(obj);
			}
			else
			{
				return static_cast<std::remove_reference_t<U> &&>(obj);
			}
		}
	}
#else
	using std::forward_like;
#endif

	template <typename T, typename U>
	using like_t = decltype(forward_like<T>(std::declval<U>()));

#if __cpp_lib_within_lifetime < 202306L
	template <class T>
	constexpr bool is_within_lifetime(T const * ptr) AZO_NOEXCEPT
	{
		// constexpr because clang rejects consteval here.
	#if AZOTH_HAS_BUILTIN(__builtin_constant_p)
		#define AZOTH_VARIANT_HAS_IS_WITHIN_LIFETIME true
		if constexpr (requires { ptr->index(); })
		{
			return __builtin_constant_p(ptr->index());
		}
		else
		{
			return __builtin_constant_p(*ptr);
		}
	#else
		#define AZOTH_VARIANT_HAS_IS_WITHIN_LIFETIME false
		return 0;
	#endif
	}
#else
	#define AZOTH_VARIANT_HAS_IS_WITHIN_LIFETIME true
	using std::is_within_lifetime;
#endif
} // namespace azo::detail_variant

namespace azo::detail_variant
{
	template <typename T>
	concept has_alternatives = requires { typename T::alternatives; };

	template <typename T>
	concept has_get = requires(T obj) { obj.template get<0>(); };

	template <typename T>
	concept has_index = requires(T const & obj)
	{
		{ obj.index() } -> std::convertible_to<std::size_t>;
	};

	template <typename T>
	concept has_unwrap = requires(T obj)
	{
		{ obj.unwrap() } -> std::same_as<typename T::type &>;
		{ std::as_const(obj).unwrap() } -> std::same_as<typename T::type const &>;
		{ std::move(obj).unwrap() } -> std::same_as<typename T::type &&>;
		{ std::move(std::as_const(obj)).unwrap() } -> std::same_as<typename T::type const &&>;
	};

	[[noreturn]] AZO_CORE_API void fail_bad_variant_access(bool valueless);
} // namespace azo::detail_variant

// The header selects the variant storage layout even when the build supplies no threshold.
#ifndef AZOTH_CONFIG_VARIANT_TREE_THRESHOLD
	#define AZOTH_CONFIG_VARIANT_TREE_THRESHOLD 42

#endif

// The default depends on the includer's compiler.
#ifndef AZOTH_CONFIG_VARIANT_MACRO_VISIT
	#ifdef _MSC_VER
		#define AZOTH_CONFIG_VARIANT_MACRO_VISIT 1

	#else
		#define AZOTH_CONFIG_VARIANT_MACRO_VISIT 0

	#endif
#endif

#if defined(__clang__) || defined(__GNUC__)
	#define AZO_VARIANT_ALWAYS_INLINE [[gnu::always_inline]]
#elifdef _MSC_VER
	#define AZO_VARIANT_ALWAYS_INLINE [[msvc::forceinline]]
#else
	#define AZO_VARIANT_ALWAYS_INLINE
#endif

namespace azo::detail_variant
{
	namespace detail_type_list
	{
		template <std::size_t Idx, typename T>
		struct tagged
		{
			using type						   = T;
			static constexpr std::size_t value = Idx;
		};

		template <std::size_t Idx, typename T>
		constexpr T get_type_impl([[maybe_unused]] tagged<Idx, T> tag)
		{
			static_assert(azo::detail_stl::always_false<T>, "get_type_impl not allowed in an evaluated context");

			return {};
		}

		template <typename T, std::size_t Idx>
		constexpr tagged<Idx, T> get_index_impl([[maybe_unused]] tagged<Idx, T> tag)
		{
			static_assert(azo::detail_stl::always_false<T>, "get_index_impl not allowed in an evaluated context");

			return {};
		}
	} // namespace detail_type_list

	template <typename... Ts>
	struct type_list
	{
		static constexpr std::size_t size = sizeof...(Ts);

		template <typename = std::index_sequence_for<Ts...>>
		struct get_helper;

		template <std::size_t... Idx>
		struct get_helper<std::index_sequence<Idx...>> : detail_type_list::tagged<Idx, Ts>...
		{
		};

		template <std::size_t Idx>
		requires(Idx < sizeof...(Ts))
		using type_at =
#if AZOTH_HAS_BUILTIN(__type_pack_element)
			__type_pack_element<Idx, Ts...>;
#else
			decltype(detail_type_list::get_type_impl<Idx>(get_helper{}));
#endif

		// Absent or ambiguous types map to sizeof...(Ts).
		template <typename T>
		static constexpr std::size_t index_of = sizeof...(Ts);

		template <typename T>
		// The constraint fails if T repeats because get_index_impl is then ambiguous.
		requires requires(get_helper<> obj) { detail_type_list::get_index_impl<T>(obj); }
		static constexpr std::size_t index_of<T> = decltype(detail_type_list::get_index_impl<T>(get_helper<>{}))::value;

		using index_type = std::conditional_t<(sizeof...(Ts) >= 255), unsigned short, unsigned char>;

		template <template <typename> class Trait>
		static constexpr bool all = (Trait<Ts>::value && ...);

		template <template <typename> class Trait>
		static constexpr bool any = (Trait<Ts>::value || ...);
	};

	template <std::size_t Idx, typename List>
	using type_at = List::template type_at<Idx>;

	template <typename T, typename List>
	constexpr inline std::size_t index_of = List::template index_of<T>;
} // namespace azo::detail_variant

namespace azo::detail_variant
{
	// Represents a valueless union.
	struct error_type
	{
	};

	template <typename>
	struct in_place_tag : std::false_type
	{
	};

	template <typename T>
	struct in_place_tag<std::in_place_type_t<T>> : std::true_type
	{
	};

	template <std::size_t V>
	struct in_place_tag<std::in_place_index_t<V>> : std::true_type
	{
	};

	template <typename T>
	concept is_in_place = in_place_tag<T>::value;

	template <bool, template <typename...> class T, template <typename...> class F>
	struct conditional_template;

	template <template <typename...> class T, template <typename...> class F>
	struct conditional_template<true, T, F>
	{
		template <typename... Ts>
		using type = T<Ts...>;
	};

	template <template <typename...> class T, template <typename...> class F>
	struct conditional_template<false, T, F>
	{
		template <typename... Ts>
		using type = F<Ts...>;
	};

	template <typename T>
	concept is_hashable = std::is_default_constructible_v<std::hash<T>> && std::is_copy_constructible_v<std::hash<T>> &&
						  std::is_move_constructible_v<std::hash<T>> && std::is_invocable_r_v<std::size_t, std::hash<T>, T const &>;
} // namespace azo::detail_variant

// NOLINTBEGIN(cppcoreguidelines-pro-type-union-access): variant storage explicitly manages alternative lifetimes.
namespace azo::detail_variant
{
	template <bool Trivial, typename... Ts>
	union recursive_union;

	template <bool Trivial, typename T>
	union recursive_union<Trivial, T>
	{
		T value;

		constexpr recursive_union(recursive_union const &)			   = default;
		constexpr recursive_union(recursive_union &&)				   = default;
		constexpr recursive_union & operator=(recursive_union const &) = default;
		constexpr recursive_union & operator=(recursive_union &&)	   = default;
		constexpr ~recursive_union()								   = default;

		constexpr ~recursive_union()
		requires(!Trivial)
		{
		}

		template <typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<0> idx, Args &&... args) : value(AZO_FWD(args)...)
		{
		}

		[[nodiscard]] constexpr std::size_t index() const
		requires(has_index<T>)
		{
			return value.tag;
		}

		template <std::size_t N, typename Self>
		constexpr decltype(auto) get(this Self && self)
		{
			static_assert(N == 0);
			if constexpr (has_unwrap<T>)
			{
				return AZO_FWD(self).value.unwrap();
			}
			else
			{
				return forward_like<Self>(AZO_FWD(self).value);
			}
		}
	};

	template <bool Trivial, typename T0, typename... Ts>
	requires(sizeof...(Ts) != 0)
	union recursive_union<Trivial, T0, Ts...>
	{
		T0 alternative_0;
		recursive_union<Trivial, Ts...> tail;

		constexpr recursive_union(recursive_union const &)			   = default;
		constexpr recursive_union(recursive_union &&)				   = default;
		constexpr recursive_union & operator=(recursive_union const &) = default;
		constexpr recursive_union & operator=(recursive_union &&)	   = default;
		constexpr ~recursive_union()								   = default;

		constexpr ~recursive_union()
		requires(!Trivial)
		{
		}

		template <typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<0> idx, Args &&... args) : alternative_0(AZO_FWD(args)...)
		{
		}

		template <std::size_t N, typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<N> idx, Args &&... args)
			: tail{ std::in_place_index_t<N - 1>{}, AZO_FWD(args)... }
		{
		}

		[[nodiscard]] constexpr std::size_t index() const
		requires(has_index<T0>)
		{
			if (is_within_lifetime(&alternative_0.tag))
			{
				return alternative_0.tag;
			}

			return tail.index();
		}

		template <std::size_t N, typename Self>
		constexpr decltype(auto) get(this Self && self)
		{
			if constexpr (N == 0)
			{
				if constexpr (has_unwrap<T0>)
				{
					return AZO_FWD(self).alternative_0.unwrap();
				}
				else
				{
					return forward_like<Self>(AZO_FWD(self).alternative_0);
				}
			}
			else
			{
				return AZO_FWD(self).tail.template get<N - 1>();
			}
		}
	};

	template <bool Trivial, typename T0, typename T1, typename... Ts>
	requires(sizeof...(Ts) != 0)
	union recursive_union<Trivial, T0, T1, Ts...>
	{
		T0 alternative_0;
		T1 alternative_1;
		recursive_union<Trivial, Ts...> tail;

		constexpr recursive_union(recursive_union const &)			   = default;
		constexpr recursive_union(recursive_union &&)				   = default;
		constexpr recursive_union & operator=(recursive_union const &) = default;
		constexpr recursive_union & operator=(recursive_union &&)	   = default;
		constexpr ~recursive_union()								   = default;

		constexpr ~recursive_union()
		requires(!Trivial)
		{
		}

		template <typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<0> idx, Args &&... args) : alternative_0(AZO_FWD(args)...)
		{
		}

		template <typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<1> idx, Args &&... args) : alternative_1(AZO_FWD(args)...)
		{
		}

		template <std::size_t N, typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<N> idx, Args &&... args)
			: tail{ std::in_place_index_t<N - 2>{}, AZO_FWD(args)... }
		{
		}

		[[nodiscard]] constexpr std::size_t index() const
		requires(has_index<T0> && has_index<T1>)
		{
			if (is_within_lifetime(&alternative_0.tag))
			{
				return alternative_0.tag;
			}

			if (is_within_lifetime(&alternative_1.tag))
			{
				return alternative_1.tag;
			}

			return tail.index();
		}

		template <std::size_t N, typename Self>
		constexpr decltype(auto) get(this Self && self)
		{
			if constexpr (N == 0)
			{
				if constexpr (has_unwrap<T0>)
				{
					return AZO_FWD(self).alternative_0.unwrap();
				}
				else
				{
					return forward_like<Self>(AZO_FWD(self).alternative_0);
				}
			}
			else if constexpr (N == 1)
			{
				if constexpr (has_unwrap<T1>)
				{
					return AZO_FWD(self).alternative_1.unwrap();
				}
				else
				{
					return forward_like<Self>(AZO_FWD(self).alternative_1);
				}
			}
			else
			{
				return AZO_FWD(self).tail.template get<N - 2>();
			}
		}
	};

	template <bool Trivial, typename T0, typename T1, typename T2, typename T3, typename... Ts>
	requires(sizeof...(Ts) != 0)
	union recursive_union<Trivial, T0, T1, T2, T3, Ts...>
	{
		T0 alternative_0;
		T1 alternative_1;
		T2 alternative_2;
		T3 alternative_3;
		recursive_union<Trivial, Ts...> tail;

		constexpr recursive_union(recursive_union const &)			   = default;
		constexpr recursive_union(recursive_union &&)				   = default;
		constexpr recursive_union & operator=(recursive_union const &) = default;
		constexpr recursive_union & operator=(recursive_union &&)	   = default;
		constexpr ~recursive_union()								   = default;

		constexpr ~recursive_union()
		requires(!Trivial)
		{
		}

		template <typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<0> idx, Args &&... args) : alternative_0(AZO_FWD(args)...)
		{
		}

		template <typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<1> idx, Args &&... args) : alternative_1(AZO_FWD(args)...)
		{
		}

		template <typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<2> idx, Args &&... args) : alternative_2(AZO_FWD(args)...)
		{
		}

		template <typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<3> idx, Args &&... args) : alternative_3(AZO_FWD(args)...)
		{
		}

		template <std::size_t N, typename... Args>
		constexpr explicit recursive_union([[maybe_unused]] std::in_place_index_t<N> idx, Args &&... args)
			: tail{ std::in_place_index_t<N - 4>{}, AZO_FWD(args)... }
		{
		}

		[[nodiscard]] constexpr std::size_t index() const
		requires(has_index<T0> && has_index<T1> && has_index<T2> && has_index<T3>)
		{
			if (is_within_lifetime(&alternative_0.tag))
			{
				return alternative_0.tag;
			}

			if (is_within_lifetime(&alternative_1.tag))
			{
				return alternative_1.tag;
			}

			if (is_within_lifetime(&alternative_2.tag))
			{
				return alternative_2.tag;
			}

			if (is_within_lifetime(&alternative_3.tag))
			{
				return alternative_3.tag;
			}

			return tail.index();
		}

		template <std::size_t N, typename Self>
		constexpr decltype(auto) get(this Self && self)
		{
			if constexpr (N == 0)
			{
				if constexpr (has_unwrap<T0>)
				{
					return AZO_FWD(self).alternative_0.unwrap();
				}
				else
				{
					return forward_like<Self>(AZO_FWD(self).alternative_0);
				}
			}
			else if constexpr (N == 1)
			{
				if constexpr (has_unwrap<T1>)
				{
					return AZO_FWD(self).alternative_1.unwrap();
				}
				else
				{
					return forward_like<Self>(AZO_FWD(self).alternative_1);
				}
			}
			else if constexpr (N == 2)
			{
				if constexpr (has_unwrap<T2>)
				{
					return AZO_FWD(self).alternative_2.unwrap();
				}
				else
				{
					return forward_like<Self>(AZO_FWD(self).alternative_2);
				}
			}
			else if constexpr (N == 3)
			{
				if constexpr (has_unwrap<T3>)
				{
					return AZO_FWD(self).alternative_3.unwrap();
				}
				else
				{
					return forward_like<Self>(AZO_FWD(self).alternative_3);
				}
			}
			else
			{
				return AZO_FWD(self).tail.template get<N - 4>();
			}
		}
	};
} // namespace azo::detail_variant

// A balanced alternative tree keeps template recursion shallow.

namespace azo::detail_variant
{
	namespace detail_tree_union
	{
		template <bool Trivial, typename... Ts>
		union tree_union;

		template <bool Trivial>
		union tree_union<Trivial>
		{
		};

		template <bool Trivial, typename... Ts, typename... Us>
		union tree_union<Trivial, tree_union<Trivial, Ts...>, tree_union<Trivial, Us...>>
		{
			static constexpr std::size_t size = tree_union<Trivial, Ts...>::size + tree_union<Trivial, Us...>::size;
			tree_union<Trivial, Ts...> left;
			tree_union<Trivial, Us...> right;

			constexpr tree_union(tree_union const &)				 = default;
			constexpr tree_union(tree_union &&) AZO_NOEXCEPT			 = default;
			constexpr tree_union & operator=(tree_union const &)	 = default;
			constexpr tree_union & operator=(tree_union &&) AZO_NOEXCEPT = default;
			constexpr ~tree_union()									 = default;

			constexpr ~tree_union()
			requires(!Trivial)
			{
			}

			template <std::size_t Idx, typename... Args>
			constexpr explicit tree_union(std::in_place_index_t<Idx> idx, Args &&... args)
			requires(Idx < tree_union<Trivial, Ts...>::size)
				: left{ idx, AZO_FWD(args)... }
			{
			}

			template <std::size_t Idx, typename... Args>
			constexpr explicit tree_union([[maybe_unused]] std::in_place_index_t<Idx> idx, Args &&... args)
			requires(Idx >= tree_union<Trivial, Ts...>::size)
				: right{ std::in_place_index<Idx - tree_union<Trivial, Ts...>::size>, AZO_FWD(args)... }
			{
			}

			[[nodiscard]] constexpr std::size_t index() const
			{
				if (is_within_lifetime(&left))
				{
					return left.index();
				}

				return right.index();
			}

			template <std::size_t Idx, typename Self>
			constexpr decltype(auto) get(this Self && self)
			{
				if constexpr (Idx < tree_union<Trivial, Ts...>::size)
				{
					return AZO_FWD(self).left.template get<Idx>();
				}
				else
				{
					return AZO_FWD(self).right.template get<Idx - tree_union<Trivial, Ts...>::size>();
				}
			}
		};

		template <bool Trivial, typename... Ts, typename U>
		union tree_union<Trivial, tree_union<Trivial, Ts...>, U>
		{
			static constexpr std::size_t size = 1 + tree_union<Trivial, Ts...>::size;
			tree_union<Trivial, Ts...> left;
			U right;

			constexpr tree_union(tree_union const &)				 = default;
			constexpr tree_union(tree_union &&) AZO_NOEXCEPT			 = default;
			constexpr tree_union & operator=(tree_union const &)	 = default;
			constexpr tree_union & operator=(tree_union &&) AZO_NOEXCEPT = default;
			constexpr ~tree_union()									 = default;

			constexpr ~tree_union()
			requires(!Trivial)
			{
			}

			template <std::size_t Idx, typename... Args>
			constexpr explicit tree_union(std::in_place_index_t<Idx> idx, Args &&... args)
			requires(Idx < tree_union<Trivial, Ts...>::size)
				: left{ idx, AZO_FWD(args)... }
			{
			}

			template <std::size_t Idx, typename... Args>
			constexpr explicit tree_union([[maybe_unused]] std::in_place_index_t<Idx> idx, Args &&... args)
			requires(Idx == tree_union<Trivial, Ts...>::size)
				: right(AZO_FWD(args)...)
			{
			}

			[[nodiscard]] constexpr std::size_t index() const
			{
				if (is_within_lifetime(&right.tag))
				{
					return right.tag;
				}

				return left.index();
			}

			template <std::size_t Idx, typename Self>
			constexpr decltype(auto) get(this Self && self)
			{
				if constexpr (Idx < tree_union<Trivial, Ts...>::size)
				{
					return AZO_FWD(self).left.template get<Idx>();
				}
				else
				{
					static_assert(Idx == tree_union<Trivial, Ts...>::size, "Index out of bounds");
					if constexpr (has_unwrap<U>)
					{
						return AZO_FWD(self).right.unwrap();
					}
					else
					{
						return forward_like<Self>(AZO_FWD(self).right);
					}
				}
			}
		};

		template <bool Trivial, typename T, typename U>
		union tree_union<Trivial, T, U>
		{
			T left;
			U right;

			static constexpr std::size_t size = 2;

			constexpr tree_union(tree_union const &)				 = default;
			constexpr tree_union(tree_union &&) AZO_NOEXCEPT			 = default;
			constexpr tree_union & operator=(tree_union const &)	 = default;
			constexpr tree_union & operator=(tree_union &&) AZO_NOEXCEPT = default;
			constexpr ~tree_union()									 = default;

			constexpr ~tree_union()
			requires(!Trivial)
			{
			}

			template <typename... Args>
			constexpr explicit tree_union([[maybe_unused]] std::in_place_index_t<0> idx, Args &&... args) : left(AZO_FWD(args)...)
			{
			}

			template <typename... Args>
			constexpr explicit tree_union([[maybe_unused]] std::in_place_index_t<1> idx, Args &&... args) : right(AZO_FWD(args)...)
			{
			}

			[[nodiscard]] constexpr std::size_t index() const
			{
				if (is_within_lifetime(&left.tag))
				{
					return left.tag;
				}

				if (is_within_lifetime(&right.tag))
				{
					return right.tag;
				}

				std::unreachable();
			}

			template <std::size_t Idx, typename Self>
			constexpr decltype(auto) get(this Self && self)
			{
				if constexpr (Idx == 0)
				{
					if constexpr (has_unwrap<T>)
					{
						return AZO_FWD(self).left.unwrap();
					}
					else
					{
						return forward_like<Self>(AZO_FWD(self).left);
					}
				}
				else
				{
					static_assert(Idx == 1, "Index out of bounds");
					if constexpr (has_unwrap<U>)
					{
						return AZO_FWD(self).right.unwrap();
					}
					else
					{
						return forward_like<Self>(AZO_FWD(self).right);
					}
				}
			}
		};

		template <bool Trivial, typename T>
		union tree_union<Trivial, T>
		{
			T left;
			static constexpr std::size_t size = 1;

			constexpr tree_union(tree_union const &)				 = default;
			constexpr tree_union(tree_union &&) AZO_NOEXCEPT			 = default;
			constexpr tree_union & operator=(tree_union const &)	 = default;
			constexpr tree_union & operator=(tree_union &&) AZO_NOEXCEPT = default;
			constexpr ~tree_union()									 = default;

			constexpr ~tree_union()
			requires(!Trivial)
			{
			}

			template <typename... Args>
			constexpr explicit tree_union([[maybe_unused]] std::in_place_index_t<0> idx, Args &&... args) : left(AZO_FWD(args)...)
			{
			}

			[[nodiscard]] constexpr std::size_t index() const
			{
				if (is_within_lifetime(&left.tag))
				{
					return left.tag;
				}

				std::unreachable();
			}

			template <std::size_t Idx, typename Self>
			constexpr decltype(auto) get(this Self && self)
			{
				static_assert(Idx == 0);
				if constexpr (has_unwrap<T>)
				{
					return AZO_FWD(self).left.unwrap();
				}
				else
				{
					return forward_like<Self>(AZO_FWD(self).left);
				}
			}
		};

		template <bool, typename, typename>
		struct to_cbt_impl;

		template <bool Trivial>
		struct to_cbt_impl<Trivial, type_list<>, type_list<>>
		{
			using type = tree_union<Trivial>;
		};

		template <bool Trivial, typename T>
		struct to_cbt_impl<Trivial, type_list<T>, type_list<>>
		{
			using type = tree_union<Trivial, T>;
		};

		template <bool Trivial, typename T, typename U>
		struct to_cbt_impl<Trivial, type_list<>, type_list<tree_union<Trivial, T, U>>>
		{
			using type = tree_union<Trivial, T, U>;
		};

		template <bool Trivial, typename... Out>
		struct to_cbt_impl<Trivial, type_list<>, type_list<Out...>>
		{
			using type = to_cbt_impl<Trivial, type_list<Out...>, type_list<>>::type;
		};

		template <bool Trivial, typename T, typename... Out>
		struct to_cbt_impl<Trivial, type_list<T>, type_list<Out...>>
		{
			using type = to_cbt_impl<Trivial, type_list<Out..., T>, type_list<>>::type;
		};

		template <bool Trivial, typename T1, typename T2, typename... In, typename... Out>
		struct to_cbt_impl<Trivial, type_list<T1, T2, In...>, type_list<Out...>>
		{
			using type = to_cbt_impl<Trivial, type_list<In...>, type_list<Out..., tree_union<Trivial, T1, T2>>>::type;
		};
	} // namespace detail_tree_union

	template <bool Trivial, typename... Ts>
	using tree_union = detail_tree_union::to_cbt_impl<Trivial, type_list<Ts...>, type_list<>>::type;
} // namespace azo::detail_variant

// NOLINTEND(cppcoreguidelines-pro-type-union-access)

// key encodes runtime indices for per-index visitor dispatch.

namespace azo
{
	template <std::size_t, typename>
	struct variant_alternative;

	template <typename>
	struct variant_size;

	template <std::size_t Idx, detail_variant::has_get V>
	constexpr decltype(auto) get_unchecked(V && variant) AZO_NOEXCEPT;
} // namespace azo

namespace azo::detail_variant
{
	template <int I>
	struct visit_strategy;

	template <std::size_t... Dimensions>
	struct key
	{
		static constexpr std::size_t size	   = sizeof...(Dimensions);
		static constexpr std::size_t max_index = (Dimensions * ... * 1);

		static consteval auto generate_offsets()
		{
			azo::array<std::size_t, size> strides{};
			std::size_t product = 1;
			std::ranges::transform(azo::array<std::size_t, size>{ Dimensions... },
				strides.begin(),
				[&product](std::size_t dimension)
				{
					return std::exchange(product, product * dimension);
				});

			return strides;
		}

		static constexpr auto offsets = generate_offsets();

		std::size_t index = static_cast<std::size_t>(-1);
		azo::array<std::size_t, size> subindices{};

		constexpr explicit key(std::size_t flatIndex) AZO_NOEXCEPT : index(flatIndex)
		{
			std::size_t key = flatIndex;
			std::ranges::transform(azo::array<std::size_t, size>{ Dimensions... },
				subindices.begin(),
				[&key](std::size_t dimension)
				{
					auto const digit = key % dimension;
					key /= dimension;
					return digit;
				});
		}

		constexpr explicit key(std::convertible_to<std::size_t> auto... indices) AZO_NOEXCEPT_COND(
			(std::is_nothrow_convertible_v<decltype(indices), std::size_t> && ...))
		requires(sizeof...(indices) > 1)
			: index(0),
			  subindices{ static_cast<std::size_t>(indices)... }
		{
			static_assert(sizeof...(indices) == size, "Number of indices must match the number of dimensions.");
			index = std::inner_product(subindices.begin(), subindices.end(), offsets.begin(), std::size_t{});
		}

		constexpr explicit operator std::size_t() const AZO_NOEXCEPT
		{
			return index;
		}

		[[nodiscard]] constexpr std::size_t at(std::size_t position) const
		{
			return subindices.at(position);
		}

		friend constexpr auto operator<=>(key const & self, std::size_t other)
		{
			return self.index <=> other;
		}

		friend constexpr bool operator==(key const & self, std::size_t other)
		{
			return self.index == other;
		}
	};

	template <typename... Variants>
	struct visit_impl
	{
		using key_type						   = key<variant_size<std::remove_cvref_t<Variants>>::value...>;
		static constexpr std::size_t max_index = key_type::max_index;

		template <key_type Tag, typename = std::make_index_sequence<sizeof...(Variants)>>
		struct dispatch;

		template <key_type Tag, std::size_t... Idx>
		struct dispatch<Tag, std::index_sequence<Idx...>>
		{
			template <typename R, typename F, typename... U>
			AZO_VARIANT_ALWAYS_INLINE constexpr static R visit(F && visitor, U &&... variants)
			{
				return std::invoke_r<R>(AZO_FWD(visitor), azo::get_unchecked<Tag.at(Idx)>(AZO_FWD(variants))...);
			}
		};

		template <typename R, std::size_t Idx, typename F, typename... U>
		AZO_VARIANT_ALWAYS_INLINE constexpr static R visit(F && visitor, U &&... variants)
		{
			return dispatch<key_type{ Idx }>::template visit<R>(AZO_FWD(visitor), AZO_FWD(variants)...);
		}
	};

	template <typename Variant>
	struct visit_impl<Variant>
	{
		using key_type						   = std::size_t;
		static constexpr std::size_t max_index = variant_size<std::remove_cvref_t<Variant>>::value;

		template <typename R, std::size_t Idx, typename F, typename U>
		AZO_VARIANT_ALWAYS_INLINE constexpr static R visit(F && visitor, U && variant)
		{
			return std::invoke_r<R>(AZO_FWD(visitor), azo::get_unchecked<Idx>(AZO_FWD(variant)));
		}
	};

	// Non-exhaustive result type check: the visitor invoked on each variant's first alternative.
	template <typename F, typename... Vs>
	using visit_result_t = std::invoke_result_t<F, like_t<Vs, typename variant_alternative<0, std::remove_cvref_t<Vs>>::type>...>;
} // namespace azo::detail_variant

namespace azo
{
	template <typename F, typename... Vs>
	constexpr decltype(auto) visit(F && visitor, Vs &&... variant);
} // namespace azo

namespace azo::detail_variant
{
	// NOLINTBEGIN(cppcoreguidelines-pro-type-union-access): Storage access follows the active tag and explicit lifetime transitions.
	template <typename V, std::size_t... Idx>
	constexpr void destroy_active(V & storage, [[maybe_unused]] std::index_sequence<Idx...> indices) AZO_NOEXCEPT_COND(
		(std::is_nothrow_destructible_v<type_at<Idx, typename V::alternatives>> && ...))
	{
		auto const index = storage.index();
		((index == Idx ? std::destroy_at(std::addressof(storage.template get<Idx>())) : void()), ...);
	}

	template <template <typename...> class Generator, typename... Ts>
	class storage
	{
	public:
		using alternatives				 = type_list<Ts...>;
		using index_type				 = alternatives::index_type;
		static constexpr index_type npos = static_cast<index_type>(~0U);

	private:
		using union_type = Generator<Ts...>;

		union
		{
			error_type m_dummy = {};
			union_type m_value;
		};

		index_type m_tag{ npos };

	public:
		template <std::size_t Idx, typename... Args>
		constexpr explicit storage(std::in_place_index_t<Idx> idx, Args &&... args) : m_value(idx, AZO_FWD(args)...),
																					  m_tag(Idx)
		{
		}

		constexpr storage() {}

		constexpr storage(storage const & other)			 = default;
		constexpr storage(storage && other)					 = default;
		constexpr storage & operator=(storage const & other) = default;
		constexpr storage & operator=(storage && other)		 = default;

		constexpr ~storage()
		requires std::is_trivially_destructible_v<union_type>
		= default;

		constexpr ~storage()
		{
			reset();
		}

		[[nodiscard]] constexpr std::size_t index() const AZO_NOEXCEPT
		{
			return m_tag;
		}

		constexpr void reset() AZO_NOEXCEPT_COND((std::is_nothrow_destructible_v<Ts> && ...))
		{
			if (m_tag != npos)
			{
				destroy_active(*this, std::index_sequence_for<Ts...>{});
				m_tag = npos;
			}
		}

		template <std::size_t Idx, typename... Args>
		constexpr void emplace(Args &&... args) AZO_NOEXCEPT_COND(
			(std::is_nothrow_destructible_v<Ts> && ...) && std::is_nothrow_constructible_v<type_at<Idx, alternatives>, Args...>)
		{
			reset();
			std::construct_at(&m_value, std::in_place_index<Idx>, AZO_FWD(args)...);
			m_tag = Idx;
		}

		template <std::size_t Idx, typename Self>
		constexpr decltype(auto) get(this Self && self)
		{
			return AZO_FWD(self).m_value.template get<Idx>();
		}

		[[nodiscard]] constexpr bool valueless_by_exception() const AZO_NOEXCEPT
		{
			return m_tag == npos;
		}
	};
} // namespace azo::detail_variant

namespace azo::detail_variant
{
	template <auto Idx, typename ValueType>
	struct tagged_wrapper
	{
		using type = ValueType;

		template <typename... Args>
		constexpr explicit tagged_wrapper(Args &&... args)
			: tag{ Idx },
			  // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-array-to-pointer-decay): String literals initialize pointer constructors.
			  storage(AZO_FWD(args)...)
		{
		}

		[[nodiscard]] constexpr std::size_t index() const AZO_NOEXCEPT
		{
			return tag;
		}

		[[nodiscard]] constexpr ValueType & unwrap() &
		{
			return storage;
		}

		[[nodiscard]] constexpr ValueType const & unwrap() const &
		{
			return storage;
		}

		[[nodiscard]] constexpr ValueType && unwrap() &&
		{
			return std::move(storage);
		}

		[[nodiscard]] constexpr ValueType const && unwrap() const &&
		{
			return std::move(storage);
		}

		decltype(Idx) tag;
		ValueType storage; // NOLINT(cppcoreguidelines-avoid-const-or-ref-data-members): Alternatives preserve const qualification.
	};

	template <template <typename...> class Generator, typename... Ts>
	union inverted_storage
	{
		static_assert(
			(std::is_standard_layout_v<Ts> && ...), "Inverted storage relies on a standard-layout union, so every alternative must be standard-layout.");

		using alternatives				 = type_list<Ts...>;
		using index_type				 = alternatives::index_type;
		static constexpr index_type npos = static_cast<index_type>(~0U);

		template <std::size_t... Is>
		static constexpr auto generate_union([[maybe_unused]] std::index_sequence<Is...> indices)
			-> Generator<tagged_wrapper<static_cast<index_type>(Is), Ts>...>;

		using union_type = decltype(generate_union(std::index_sequence_for<Ts...>()));

		tagged_wrapper<npos, error_type> dummy;

		struct container
		{
			union_type value;

			template <std::size_t Idx, typename... Args>
			constexpr explicit container(std::in_place_index_t<Idx> idx, Args &&... args) : value(idx, AZO_FWD(args)...)
			{
			}
		} storage;

	public:
		template <std::size_t Idx, typename... Args>
		constexpr explicit inverted_storage(std::in_place_index_t<Idx> idx, Args &&... args) : storage{ idx, AZO_FWD(args)... }
		{
		}

		constexpr inverted_storage() : dummy() {}

		constexpr inverted_storage(inverted_storage const & other)			   = default;
		constexpr inverted_storage(inverted_storage && other)				   = default;
		constexpr inverted_storage & operator=(inverted_storage const & other) = default;
		constexpr inverted_storage & operator=(inverted_storage && other)	   = default;

		constexpr ~inverted_storage()
		requires std::is_trivially_destructible_v<union_type>
		= default;

		constexpr ~inverted_storage()
		{
			reset();
		}

		[[nodiscard]] constexpr std::size_t index() const AZO_NOEXCEPT
		{
			if consteval
			{
				if (!is_within_lifetime(&dummy.tag))
				{
					return storage.value.index();
				}

				return dummy.index();
			}
			else
			{
				index_type activeTag{};

				// Every active standard-layout wrapper begins with its tag.
				std::memcpy(&activeTag, static_cast<void const *>(this), sizeof(activeTag));
				return activeTag;
			}
		}

		constexpr void reset() AZO_NOEXCEPT_COND((std::is_nothrow_destructible_v<Ts> && ...))
		{
			if (index() != npos)
			{
				destroy_active(*this, std::index_sequence_for<Ts...>{});
				std::construct_at(&dummy);
			}
		}

		template <std::size_t Idx, typename... Args>
		constexpr void emplace(Args &&... args) AZO_NOEXCEPT_COND(
			(std::is_nothrow_destructible_v<Ts> && ...) && std::is_nothrow_constructible_v<type_at<Idx, alternatives>, Args...>)
		{
			reset();
#if AZOTH_COMPILER_EXCEPTIONS
			try
			{
#endif
				std::construct_at(&storage, std::in_place_index<Idx>, AZO_FWD(args)...);
#if AZOTH_COMPILER_EXCEPTIONS
			}
			catch (...)
			{
				std::construct_at(&dummy);
				throw;
			}
#endif
		}

		template <std::size_t Idx, typename Self>
		constexpr decltype(auto) get(this Self && self)
		{
			return AZO_FWD(self).storage.value.template get<Idx>();
		}

		[[nodiscard]] constexpr bool valueless_by_exception() const AZO_NOEXCEPT
		{
			return index() == npos;
		}
	};

	// NOLINTEND(cppcoreguidelines-pro-type-union-access)
} // namespace azo::detail_variant

namespace azo::detail_variant
{
	template <int>
	struct visit_strategy;

	template <>
	struct visit_strategy<-1>
	{
		template <typename R, typename F, typename... Vs, std::size_t... Idx>
		constexpr static decltype(auto) visit_impl([[maybe_unused]] std::index_sequence<Idx...> indices, F && visitor, Vs &&... variants)
		{
			using impl		 = detail_variant::visit_impl<Vs...>;
			auto const index = typename impl::key_type(variants.index()...);

			using function_type = R (*)(F &&, Vs &&...);
			static constexpr azo::array<function_type, sizeof...(Idx)> dispatch{ &impl::template visit<R, Idx>... };
			if (index < impl::max_index)
			{
				return dispatch.at(static_cast<std::size_t>(index))(AZO_FWD(visitor), AZO_FWD(variants)...);
			}

			fail_bad_variant_access(false);
		}

		template <typename R, typename F, typename... Vs>
		constexpr static decltype(auto) visit(F && visitor, Vs &&... variants)
		{
			constexpr auto states = detail_variant::visit_impl<Vs...>::max_index;

			return visit_impl<R>(std::make_index_sequence<states>{}, AZO_FWD(visitor), AZO_FWD(variants)...);
		}
	};
} // namespace azo::detail_variant

#if AZOTH_CONFIG_VARIANT_MACRO_VISIT
// NOLINTBEGIN(readability-function-size): Case generation requires a literal switch.
// Unroll per-index operations for macro visitation.

	#define AZO_VARIANT_STAMP4(offset, x) x(offset) x((offset) + 1) x((offset) + 2) x((offset) + 3)

	#define AZO_VARIANT_STAMP16(offset, x)                                                                                                                     \
		AZO_VARIANT_STAMP4(offset, x)                                                                                                                          \
		AZO_VARIANT_STAMP4((offset) + 4, x)                                                                                                                    \
		AZO_VARIANT_STAMP4((offset) + 8, x)                                                                                                                    \
		AZO_VARIANT_STAMP4((offset) + 12, x)

	#define AZO_VARIANT_STAMP64(offset, x)                                                                                                                     \
		AZO_VARIANT_STAMP16(offset, x)                                                                                                                         \
		AZO_VARIANT_STAMP16((offset) + 16, x)                                                                                                                  \
		AZO_VARIANT_STAMP16((offset) + 32, x)                                                                                                                  \
		AZO_VARIANT_STAMP16((offset) + 48, x)

	#define AZO_VARIANT_STAMP256(offset, x)                                                                                                                    \
		AZO_VARIANT_STAMP64(offset, x)                                                                                                                         \
		AZO_VARIANT_STAMP64((offset) + 64, x)                                                                                                                  \
		AZO_VARIANT_STAMP64((offset) + 128, x)                                                                                                                 \
		AZO_VARIANT_STAMP64((offset) + 192, x)

	#define AZO_VARIANT_STAMP(offset, x) x(AZO_VARIANT_STAMP##offset, offset)

// Macro-generated switches let MSVC build jump tables for visitation.

namespace azo
{
	template <typename T>
	struct variant_size;
} // namespace azo

namespace azo::detail_variant
{
	template <int I>
	struct visit_strategy;

	#define AZO_VARIANT_VISIT_CASE(Idx)                                                                                                                        \
	case Idx:                                                                                                                                                  \
		if constexpr ((Idx) < visit_impl<Vs...>::max_index)                                                                                                    \
		{                                                                                                                                                      \
			return visit_impl<Vs...>::template visit<R, Idx>(AZO_FWD(visitor), AZO_FWD(variants)...);                                         \
		}                                                                                                                                                      \
		std::unreachable();

	#define AZO_VARIANT_VISIT_STAMP(stamper, n)                                                                                                                \
		const auto key = typename visit_impl<Vs...>::key_type(variants.index()...);                                                                            \
		switch (static_cast<std::size_t>(key))                                                                                                                 \
		{                                                                                                                                                      \
			stamper(0, AZO_VARIANT_VISIT_CASE);                                                                                                                \
		default: fail_bad_variant_access(sizeof...(Vs) == 1);                                                                                                  \
		}

	#define AZO_VARIANT_GENERATE_STRATEGY(Idx, Count)                                                                                                          \
		template <>                                                                                                                                            \
		struct visit_strategy<Idx>                                                                                                                             \
		{                                                                                                                                                      \
			template <typename R, typename F, typename... Vs>                                                                                                  \
			static constexpr R visit(F && visitor, Vs &&... variants)                                                                                          \
			{                                                                                                                                                  \
				AZO_VARIANT_STAMP(Count, AZO_VARIANT_VISIT_STAMP);                                                                                             \
			}                                                                                                                                                  \
		}

	AZO_VARIANT_GENERATE_STRATEGY(

		1,
		4);
	AZO_VARIANT_GENERATE_STRATEGY(

		2,
		16);
	AZO_VARIANT_GENERATE_STRATEGY(

		3,
		64);
	AZO_VARIANT_GENERATE_STRATEGY(

		4,
		256);

	#undef AZO_VARIANT_VISIT_CASE
	#undef AZO_VARIANT_VISIT_STAMP
	#undef AZO_VARIANT_GENERATE_STRATEGY
} // namespace azo::detail_variant

// NOLINTEND(readability-function-size)
#else

template <>
struct azo::detail_variant::visit_strategy<0>
{
	template <typename R, std::size_t First, std::size_t Last, typename F, typename... Vs>
	constexpr static R visit_impl(std::size_t index, F && visitor, Vs &&... variants)
	{
		if constexpr (Last - First == 1)
		{
			return detail_variant::visit_impl<Vs...>::template visit<R, First>(AZO_FWD(visitor), AZO_FWD(variants)...);
		}
		else
		{
			constexpr auto middle = First + ((Last - First) / 2);
			if (index < middle)
			{
				return visit_impl<R, First, middle>(index, AZO_FWD(visitor), AZO_FWD(variants)...);
			}

			return visit_impl<R, middle, Last>(index, AZO_FWD(visitor), AZO_FWD(variants)...);
		}
	}

	template <typename R, typename F, typename... Vs>
	constexpr static R visit(F && visitor, Vs &&... variants)
	{
		auto const index	  = typename detail_variant::visit_impl<Vs...>::key_type{ variants.index()... };
		constexpr auto states = detail_variant::visit_impl<Vs...>::max_index;
		if (index >= states)
		{
			fail_bad_variant_access(sizeof...(Vs) == 1);
		}

		return visit_impl<R, 0, states>(static_cast<std::size_t>(index), AZO_FWD(visitor), AZO_FWD(variants)...);
	}
};
#endif

namespace azo
{
	// ReSharper disable once CppRedundantFwdClassOrEnumSpecifier
	template <std::size_t, typename>
	struct variant_alternative;

	// ReSharper disable once CppRedundantFwdClassOrEnumSpecifier
	template <typename>
	struct variant_size;

	template <std::size_t Idx, typename V>
	using variant_alternative_t = variant_alternative<Idx, std::remove_reference_t<V>>::type;

	template <typename T>
	inline constexpr std::size_t variant_size_v = azo::variant_size<T>::value; // NOLINT(readability-identifier-naming): mirrors std::variant_size_v

	inline constexpr std::size_t variant_npos = -1ULL; // NOLINT(readability-identifier-naming): mirrors std::variant_npos

	// Comparison operators need the explicit-result visit overload.
	template <typename R, typename F, typename... Vs>
	constexpr decltype(auto) visit(F && visitor, Vs &&... variants);

	namespace detail_variant
	{
		template <typename Source, typename Dest>
		concept allowed_conversion = requires(Source && obj) { std::array<Dest, 1>{ AZO_FWD(obj) }; };

		template <std::size_t Idx, typename T>
		struct build_fun
		{
			template <allowed_conversion<T> U>
			auto operator()(T, U &&) -> std::integral_constant<std::size_t, Idx>;
		};

		template <typename V, typename = std::make_index_sequence<V::size>>
		struct build_funs;

		template <template <typename...> class V, typename... Ts, std::size_t... Idx>
		struct build_funs<V<Ts...>, std::index_sequence<Idx...>> : build_fun<Idx, Ts>...
		{
			using build_fun<Idx, Ts>::operator()...;
		};

		template <typename T, typename V>
		inline constexpr auto selected_index = variant_npos;

		template <typename T, typename V>
		requires std::invocable<build_funs<V>, T, T>
		inline constexpr auto selected_index<T, V> = std::invoke_result_t<build_funs<V>, T, T>::value;

		template <template <typename...> class Storage, typename... Ts>
		class variant
		{
		public:
			using alternatives		   = Storage<Ts...>::alternatives;
			static constexpr auto npos = Storage<Ts...>::npos;
			Storage<Ts...> storage;

			static_assert(alternatives::size > 0, "variant must contain at least one alternative");
			static_assert(!alternatives::template any<std::is_reference>, "variant must not have reference alternatives");
			static_assert(!alternatives::template any<std::is_void>, "variant must not have void alternatives");

			// Builds alternative 0 if it is default constructible.
			constexpr variant() AZO_NOEXCEPT_COND(std::is_nothrow_default_constructible_v<variant_alternative_t<0, variant>>)
			requires(std::is_default_constructible_v<variant_alternative_t<0, variant>>)
				: variant(std::in_place_index<0>)
			{
			}

			constexpr variant(variant const & other) = default;

			constexpr variant(variant const & other) AZO_NOEXCEPT_COND(alternatives::template all<std::is_nothrow_copy_constructible>)
			requires(!alternatives::template all<std::is_trivially_copy_constructible> && alternatives::template all<std::is_copy_constructible>)
			{
				assignFrom(other);
			}

			constexpr variant(variant && other) = default;

			constexpr variant(variant && other) AZO_NOEXCEPT_COND(alternatives::template all<std::is_nothrow_move_constructible>)
			requires(!alternatives::template all<std::is_trivially_move_constructible> && alternatives::template all<std::is_move_constructible>)
			{
				assignFrom(std::move(other));
			}

			// Converting constructor: pick the alternative via std::variant's overload-resolution rules.
			template <typename T>
			requires(alternatives::size != 0 && !std::same_as<std::remove_cvref_t<T>, variant> && !is_in_place<std::remove_cvref_t<T>> &&
					 selected_index<T, alternatives> != variant_npos && std::is_constructible_v<type_at<selected_index<T, alternatives>, alternatives>, T>)
			// NOLINTNEXTLINE(*-explicit-constructor, *-explicit-conversions)
			constexpr variant(T && obj) AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<type_at<selected_index<T, alternatives>, alternatives>, T>)
				: storage(std::in_place_index<selected_index<T, alternatives>>, AZO_FWD(obj))
			{
			}

			template <typename T, typename... Args>
			requires(index_of<T, alternatives> != alternatives::size && std::is_constructible_v<T, Args...>)
			constexpr explicit variant([[maybe_unused]] std::in_place_type_t<T> type, Args &&... args)
				AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<T, Args...>)
				: storage(std::in_place_index<index_of<T, alternatives>>, AZO_FWD(args)...)
			{
			}

			template <typename T, typename U, typename... Args>
			requires(index_of<T, alternatives> != alternatives::size && std::is_constructible_v<T, std::initializer_list<U> &, Args...>)
			constexpr explicit variant([[maybe_unused]] std::in_place_type_t<T> type, std::initializer_list<U> initList, Args &&... args)
				AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<T, std::initializer_list<U> &, Args...>)
				: storage(std::in_place_index<index_of<T, alternatives>>, initList, AZO_FWD(args)...)
			{
			}

			template <std::size_t Idx, typename... Args>
			requires(std::is_constructible_v<type_at<Idx, alternatives>, Args...>)
			constexpr explicit variant(std::in_place_index_t<Idx> idx, Args &&... args)
				AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<type_at<Idx, alternatives>, Args...>)
				: storage(idx, AZO_FWD(args)...)
			{
			}

			template <std::size_t Idx, typename U, typename... Args>
			requires(std::is_constructible_v<type_at<Idx, alternatives>, std::initializer_list<U> &, Args...>)
			constexpr explicit variant(std::in_place_index_t<Idx> idx, std::initializer_list<U> initList, Args &&... args)
				AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<type_at<Idx, alternatives>, std::initializer_list<U> &, Args...>)
				: storage(idx, initList, AZO_FWD(args)...)
			{
			}

			constexpr variant & operator=(variant const & other) = default;
			constexpr variant & operator=(variant && other)		 = default;

			constexpr variant & operator=(variant const & other)
			requires(
				!((std::is_trivially_copy_constructible_v<Ts> && std::is_trivially_copy_assignable_v<Ts> && std::is_trivially_destructible_v<Ts>) && ...) &&
				alternatives::template all<std::is_copy_constructible> && alternatives::template all<std::is_copy_assignable>)
			{
				if (this != std::addressof(other))
				{
					assignFrom<true>(other);
				}

				return *this;
			}

			constexpr variant & operator=(variant && other) AZO_NOEXCEPT_COND(
				alternatives::template all<std::is_nothrow_move_constructible> && alternatives::template all<std::is_nothrow_move_assignable>)
			requires(
				!((std::is_trivially_move_constructible_v<Ts> && std::is_trivially_move_assignable_v<Ts> && std::is_trivially_destructible_v<Ts>) && ...) &&
				alternatives::template all<std::is_move_constructible> && alternatives::template all<std::is_move_assignable>)
			{
				if (this != std::addressof(other))
				{
					assignFrom<true>(std::move(other));
				}

				return *this;
			}

			// Converting assignment selects the alternative by the rules of the converting constructor.
			template <typename T>
			requires(!std::same_as<std::remove_cvref_t<T>, variant> && selected_index<T, alternatives> != variant_npos &&
					 std::is_assignable_v<type_at<selected_index<T, alternatives>, alternatives> &, T> &&
					 std::is_constructible_v<type_at<selected_index<T, alternatives>, alternatives>, T>)
			constexpr variant & operator=(T && obj)
				AZO_NOEXCEPT_COND(std::is_nothrow_assignable_v<type_at<selected_index<T, alternatives>, alternatives> &, T> &&
						std::is_nothrow_constructible_v<type_at<selected_index<T, alternatives>, alternatives>, T>)
			{
				constexpr std::size_t selected = selected_index<T, alternatives>;
				using alternative			   = type_at<selected, alternatives>;
				if (index() == selected)
				{
					// NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-array-to-pointer-decay): String literals assign to pointer alternatives.
					this->template get<selected>() = AZO_FWD(obj);
				}
				else if constexpr (std::is_nothrow_constructible_v<alternative, T> || !std::is_nothrow_move_constructible_v<alternative>)
				{
					this->template emplace<selected>(AZO_FWD(obj));
				}
				else
				{
					// A throwing conversion must leave the current value in place.
					alternative converted(AZO_FWD(obj)); // NOLINT(cppcoreguidelines-pro-bounds-array-to-pointer-decay)
					this->template emplace<selected>(std::move(converted));
				}

				return *this;
			}

			constexpr ~variant() = default;

			template <typename T, typename... Args>
			requires(index_of<T, alternatives> != alternatives::size && std::is_constructible_v<T, Args...>)
			constexpr T & emplace(Args &&... args)
			{
				return this->template emplace<index_of<T, alternatives>>(AZO_FWD(args)...);
			}

			template <typename T, typename U, typename... Args>
			requires(index_of<T, alternatives> != alternatives::size && std::is_constructible_v<T, std::initializer_list<U> &, Args...>)
			constexpr T & emplace(std::initializer_list<U> initList, Args &&... args)
			{
				return this->template emplace<index_of<T, alternatives>>(initList, AZO_FWD(args)...);
			}

			template <std::size_t Idx, typename... Args>
			requires(std::is_constructible_v<type_at<Idx, alternatives>, Args...>)
			constexpr type_at<Idx, alternatives> & emplace(Args &&... args)
			{
				storage.template emplace<Idx>(AZO_FWD(args)...);

				return this->template get<Idx>();
			}

			template <std::size_t Idx, typename U, typename... Args>
			requires(std::is_constructible_v<type_at<Idx, alternatives>, std::initializer_list<U> &, Args...>)
			constexpr type_at<Idx, alternatives> & emplace(std::initializer_list<U> initList, Args &&... args)
			{
				storage.template emplace<Idx>(initList, AZO_FWD(args)...);

				return this->template get<Idx>();
			}

			template <std::size_t Idx, typename Self>
			constexpr decltype(auto) get(this Self && self)
			{
				return AZO_FWD(self).storage.template get<Idx>();
			}

			template <typename T, typename Self>
			constexpr decltype(auto) get(this Self && self)
			{
				return AZO_FWD(self).storage.template get<index_of<T, alternatives>>();
			}

			template <typename Self, typename V>
			constexpr decltype(auto) visit(this Self && self, V && visitor)
			{
				return azo::visit(AZO_FWD(visitor), AZO_FWD(self));
			}

			[[nodiscard]] constexpr bool valueless_by_exception() const AZO_NOEXCEPT
			{
				return storage.index() == npos;
			}

			[[nodiscard]] constexpr std::size_t index() const AZO_NOEXCEPT
			{
				if (auto idx = storage.index(); idx != npos)
				{
					return idx;
				}

				return variant_npos;
			}

			constexpr void swap(variant & other) AZO_NOEXCEPT_COND(((std::is_nothrow_move_constructible_v<Ts> && std::is_nothrow_swappable_v<Ts>) && ...))
			requires((std::is_move_constructible_v<Ts> && std::is_swappable_v<Ts>) && ...)
			{
				if (valueless_by_exception() && other.valueless_by_exception())
				{
					return;
				}

				if (index() == other.index())
				{
					swapActive(other, std::index_sequence_for<Ts...>{});
					return;
				}

				// Different alternatives (or one side valueless): exchange through a temporary.
				variant tmp = std::move(*this);
				assignFrom(std::move(other));
				other.assignFrom(std::move(tmp));
			}

		private:
			// Preserve the source index, including duplicate alternatives.
			template <bool Assign = false, typename Src, std::size_t Idx = 0, std::size_t Last = alternatives::size>
#if __has_cpp_attribute(clang::reinitializes) || (defined(__RESHARPER__) && defined(__clang__))
			[[clang::reinitializes]]
#endif
			constexpr void assignFrom(Src && src)
			{
				if (src.valueless_by_exception())
				{
					storage.reset();
					return;
				}

				if constexpr (Last - Idx > 1)
				{
					constexpr auto middle = Idx + ((Last - Idx) / 2);
					if (src.index() < middle)
					{
						assignFrom<Assign, Src, Idx, middle>(AZO_FWD(src));
					}
					else
					{
						assignFrom<Assign, Src, middle, Last>(AZO_FWD(src));
					}
				}
				else
				{
					if constexpr (Assign)
					{
						if (index() == Idx)
						{
							this->template get<Idx>() = AZO_FWD(src).template get<Idx>();
							return;
						}
						using alternative = type_at<Idx, alternatives>;
						if constexpr (std::is_lvalue_reference_v<Src> && !std::is_nothrow_copy_constructible_v<alternative> &&
									  std::is_nothrow_move_constructible_v<alternative>)
						{
							alternative copied(src.template get<Idx>());
							this->template emplace<Idx>(std::move(copied));
							return;
						}
					}

					this->template emplace<Idx>(AZO_FWD(src).template get<Idx>());
				}
			}

			// Both variants share the active index: swap the live alternative in place.
			template <std::size_t... Is>
			constexpr void swapActive(variant & other, [[maybe_unused]] std::index_sequence<Is...> indices)
			{
				using std::swap;
				((index() == Is ? AZO_DISCARD(swap(this->template get<Is>(), other.template get<Is>())) : AZO_DISCARD(0)), ...);
			}
		};

		template <template <typename...> class Storage, typename... Ts>
		constexpr auto swap(variant<Storage, Ts...> & lhs, variant<Storage, Ts...> & rhs) AZO_NOEXCEPT_EXPR(lhs.swap(rhs)) -> decltype(lhs.swap(rhs))
		{
			return lhs.swap(rhs);
		}

		template <template <typename...> class S1, template <typename...> class S2, typename... Ts>
		requires(std::three_way_comparable<Ts> && ...)
		constexpr auto operator<=>(variant<S1, Ts...> const & lhs, variant<S2, Ts...> const & rhs)
			-> std::common_comparison_category_t<std::compare_three_way_result_t<Ts>...>
		{
			using comparison_result = std::common_comparison_category_t<std::compare_three_way_result_t<Ts>...>;

			if (lhs.valueless_by_exception() && rhs.valueless_by_exception())
			{
				return std::strong_ordering::equal;
			}

			if (lhs.valueless_by_exception())
			{
				return std::strong_ordering::less;
			}

			if (rhs.valueless_by_exception())
			{
				return std::strong_ordering::greater;
			}

			if (auto indexComparison = lhs.index() <=> rhs.index(); indexComparison != 0)
			{
				return indexComparison;
			}

			// Every index pair must compile but only matching indices execute.
			return azo::visit<comparison_result>(
				[]<typename T1, typename T2>(T1 const & lhsValue, T2 const & rhsValue) -> comparison_result
				{
					if constexpr (std::same_as<T1, T2>)
					{
						return lhsValue <=> rhsValue;
					}
					else
					{
						return std::strong_ordering::equal;
					}
				},
				lhs,
				rhs);
		}

		template <typename Operator>
		struct comparison_visitor
		{
			template <typename T1, typename T2>
			constexpr bool operator()(T1 && lhs, T2 && rhs)
			{
				if constexpr (std::same_as<std::remove_cvref_t<T1>, std::remove_cvref_t<T2>>)
				{
					static_assert(std::is_convertible_v<decltype(Operator{}(AZO_FWD(lhs), AZO_FWD(rhs))), bool>,
						"relational operator result isn't implicitly convertible to bool");
					return Operator{}(AZO_FWD(lhs), AZO_FWD(rhs));
				}
				else
				{
					return false;
				}
			}
		};

		template <template <typename...> class S1, template <typename...> class S2, typename... Ts>
		constexpr bool operator==(variant<S1, Ts...> const & lhs, variant<S2, Ts...> const & rhs)
		{
			if (lhs.index() != rhs.index())
			{
				return false;
			}

			if (lhs.valueless_by_exception())
			{
				return true;
			}

			return azo::visit<bool>(comparison_visitor<std::equal_to<>>{}, lhs, rhs);
		}

		template <template <typename...> class S1, template <typename...> class S2, typename... Ts>
		constexpr bool operator!=(variant<S1, Ts...> const & lhs, variant<S2, Ts...> const & rhs)
		{
			if (lhs.index() != rhs.index())
			{
				return true;
			}

			if (lhs.valueless_by_exception())
			{
				return false;
			}

			return azo::visit<bool>(comparison_visitor<std::not_equal_to<>>{}, lhs, rhs);
		}

		template <template <typename...> class S1, template <typename...> class S2, typename... Ts>
		constexpr bool operator<(variant<S1, Ts...> const & lhs, variant<S2, Ts...> const & rhs)
		{
			if (rhs.valueless_by_exception())
			{
				return false;
			}

			if (lhs.valueless_by_exception())
			{
				return true;
			}

			if (lhs.index() < rhs.index())
			{
				return true;
			}

			if (lhs.index() > rhs.index())
			{
				return false;
			}

			return azo::visit<bool>(comparison_visitor<std::less<>>{}, lhs, rhs);
		}

		template <template <typename...> class S1, template <typename...> class S2, typename... Ts>
		constexpr bool operator>(variant<S1, Ts...> const & lhs, variant<S2, Ts...> const & rhs)
		{
			if (lhs.valueless_by_exception())
			{
				return false;
			}

			if (rhs.valueless_by_exception())
			{
				return true;
			}

			if (lhs.index() > rhs.index())
			{
				return true;
			}

			if (lhs.index() < rhs.index())
			{
				return false;
			}

			return azo::visit<bool>(comparison_visitor<std::greater<>>{}, lhs, rhs);
		}

		template <template <typename...> class S1, template <typename...> class S2, typename... Ts>
		constexpr bool operator<=(variant<S1, Ts...> const & lhs, variant<S2, Ts...> const & rhs)
		{
			if (lhs.valueless_by_exception())
			{
				return true;
			}

			if (rhs.valueless_by_exception())
			{
				return false;
			}

			if (lhs.index() < rhs.index())
			{
				return true;
			}

			if (lhs.index() > rhs.index())
			{
				return false;
			}

			return azo::visit<bool>(comparison_visitor<std::less_equal<>>{}, lhs, rhs);
		}

		template <template <typename...> class S1, template <typename...> class S2, typename... Ts>
		constexpr bool operator>=(variant<S1, Ts...> const & lhs, variant<S2, Ts...> const & rhs)
		{
			if (rhs.valueless_by_exception())
			{
				return true;
			}

			if (lhs.valueless_by_exception())
			{
				return false;
			}

			if (lhs.index() > rhs.index())
			{
				return true;
			}

			if (lhs.index() < rhs.index())
			{
				return false;
			}

			return azo::visit<bool>(comparison_visitor<std::greater_equal<>>{}, lhs, rhs);
		}
	} // namespace detail_variant

	struct monostate
	{
	};

	constexpr bool operator==([[maybe_unused]] monostate lhs, [[maybe_unused]] monostate rhs) AZO_NOEXCEPT
	{
		return true;
	}

	constexpr std::strong_ordering operator<=>([[maybe_unused]] monostate lhs, [[maybe_unused]] monostate rhs) AZO_NOEXCEPT
	{
		return std::strong_ordering::equal;
	}

	// [variant.helper], variant helper classes

	template <typename T>
	struct variant_size;

	template <typename T>
	struct variant_size : std::integral_constant<std::size_t, std::remove_cv_t<T>::alternatives::size>
	{
		// Defining the primary template supports storage types and diagnoses non-variant arguments.
		static_assert(detail_variant::has_alternatives<std::remove_cv_t<T>>, "variant_size must be used on azo::variant or its underlying storage.");
	};

	template <template <typename...> class Storage, typename... Ts>
	struct variant_size<detail_variant::variant<Storage, Ts...>> : std::integral_constant<std::size_t, sizeof...(Ts)>
	{
	};

	template <template <typename...> class Storage, typename... Ts>
	struct variant_size<detail_variant::variant<Storage, Ts...> const> : std::integral_constant<std::size_t, sizeof...(Ts)>
	{
	};

	template <template <typename...> class Storage, typename... Ts>
	struct variant_size<detail_variant::variant<Storage, Ts...> volatile> : std::integral_constant<std::size_t, sizeof...(Ts)>
	{
	};

	template <template <typename...> class Storage, typename... Ts>
	struct variant_size<detail_variant::variant<Storage, Ts...> const volatile> : std::integral_constant<std::size_t, sizeof...(Ts)>
	{
	};

	template <std::size_t Idx, detail_variant::has_alternatives T>
	struct variant_alternative<Idx, T>
	{
		static_assert(Idx < T::alternatives::size, "variant_alternative index out of range");
		using type = detail_variant::type_at<Idx, typename T::alternatives>;
	};

	template <std::size_t Idx, detail_variant::has_alternatives T>
	struct variant_alternative<Idx, T const>
	{
		static_assert(Idx < T::alternatives::size, "variant_alternative index out of range");
		using type = detail_variant::type_at<Idx, typename T::alternatives> const;
	};

	template <std::size_t Idx, detail_variant::has_alternatives T>
	struct variant_alternative<Idx, T volatile>
	{
		static_assert(Idx < T::alternatives::size, "variant_alternative index out of range");
		using type = detail_variant::type_at<Idx, typename T::alternatives> volatile;
	};

	template <std::size_t Idx, detail_variant::has_alternatives T>
	struct variant_alternative<Idx, T const volatile>
	{
		static_assert(Idx < T::alternatives::size, "variant_alternative index out of range");
		using type = detail_variant::type_at<Idx, typename T::alternatives> const volatile;
	};

	// [variant.get], value access

	template <std::size_t Idx, template <typename...> class Storage, typename... Types>
	constexpr bool holds_alternative(detail_variant::variant<Storage, Types...> const & obj) AZO_NOEXCEPT
	{
		// The index overload is an extension to std::holds_alternative.
		return obj.index() == Idx;
	}

	template <class T, template <typename...> class Storage, typename... Types>
	constexpr bool holds_alternative(detail_variant::variant<Storage, Types...> const & obj) AZO_NOEXCEPT
	{
		return holds_alternative<detail_variant::index_of<T, typename detail_variant::variant<Storage, Types...>::alternatives>>(obj);
	}

	template <std::size_t Idx, detail_variant::has_get V>
	constexpr decltype(auto) get_unchecked(V && variant) AZO_NOEXCEPT
	{
		return AZO_FWD(variant).template get<Idx>();
	}

	template <typename T, detail_variant::has_get V>
	constexpr decltype(auto) get_unchecked(V && variant) AZO_NOEXCEPT
	{
		return AZO_FWD(variant).template get<T>();
	}

	template <std::size_t Idx, detail_variant::has_get V>
	constexpr decltype(auto) get(V && variant)
	{
		if (variant.index() != Idx) [[unlikely]]
		{
			detail_variant::fail_bad_variant_access(variant.valueless_by_exception());
		}

		return AZO_FWD(variant).template get<Idx>();
	}

	template <typename T, detail_variant::has_get V>
	constexpr decltype(auto) get(V && variant)
	{
		constexpr std::size_t idx = detail_variant::index_of<T, typename std::remove_cvref_t<V>::alternatives>;
		if (variant.index() != idx) [[unlikely]]
		{
			detail_variant::fail_bad_variant_access(variant.valueless_by_exception());
		}

		return AZO_FWD(variant).template get<T>();
	}

	template <std::size_t Idx, detail_variant::has_get V>
	constexpr auto * get_if(V * variant) AZO_NOEXCEPT
	{
		static_assert(Idx < std::remove_cvref_t<V>::alternatives::size, "index must be in [0, number of alternatives)");
		static_assert(!std::is_void_v<variant_alternative_t<Idx, std::remove_cvref_t<V>>>, "alternative type must not be void");

		if (variant && variant->index() == Idx)
		{
			return std::addressof(azo::get_unchecked<Idx>(*variant));
		}

		return decltype(std::addressof(azo::get_unchecked<Idx>(*variant))){ nullptr };
	}

	template <typename T, detail_variant::has_get V>
	constexpr auto * get_if(V * variant) AZO_NOEXCEPT
	{
		constexpr std::size_t index = detail_variant::index_of<T, typename std::remove_cvref_t<V>::alternatives>;
		static_assert(index < std::remove_cvref_t<V>::alternatives::size, "T must occur exactly once in alternatives");

		return get_if<index>(variant);
	}

	template <typename R, typename F, typename... Vs>
	constexpr decltype(auto) visit(F && visitor, Vs &&... variants)
	{
		if constexpr (sizeof...(Vs) == 0)
		{
			return std::invoke_r<R>(AZO_FWD(visitor));
		}
		else
		{
			constexpr std::size_t maxIndex = detail_variant::visit_impl<Vs...>::max_index;
			constexpr int strategy		   = []
			{
				if constexpr (maxIndex > 256)
				{
					return -1;
				}

				if constexpr (!AZOTH_CONFIG_VARIANT_MACRO_VISIT)
				{
					return 0;
				}

				if constexpr (maxIndex <= 4)
				{
					return 1;
				}

				if constexpr (maxIndex <= 16)
				{
					return 2;
				}

				if constexpr (maxIndex <= 64)
				{
					return 3;
				}

				return 4;
			}();
			// Multi-variant keys can wrap when a variant is valueless.
			if constexpr (sizeof...(Vs) > 1 || strategy == -1)
			{
				if ((variants.valueless_by_exception() || ...))
				{
					detail_variant::fail_bad_variant_access(true);
				}
			}
			using visit_helper = detail_variant::visit_strategy<strategy>;
			return visit_helper::template visit<R>(AZO_FWD(visitor), AZO_FWD(variants)...);
		}
	}

	template <typename F, typename... Vs>
	constexpr decltype(auto) visit(F && visitor, Vs &&... variants)
	{
		using return_type = detail_variant::visit_result_t<F, Vs...>;

		return azo::visit<return_type>(AZO_FWD(visitor), AZO_FWD(variants)...);
	}

	namespace detail_variant
	{
		template <template <bool, typename...> class Generator>
		struct generator_wrapper
		{
			template <typename... Ts>
			using type = Generator<(... && std::is_trivially_destructible_v<Ts>), Ts...>;
		};

		template <typename... Ts>
		using union_generator = conditional_template<sizeof...(Ts) < AZOTH_CONFIG_VARIANT_TREE_THRESHOLD, generator_wrapper<recursive_union>::type,
			generator_wrapper<tree_union>::type>::template type<Ts...>;

		template <template <typename...> class Generator, template <template <typename...> class, typename...> class Storage>
		struct storage_wrapper
		{
			template <typename... Ts>
			using type = Storage<Generator, Ts...>;
		};

		template <typename... Ts>
		using variant_storage = conditional_template<AZOTH_VARIANT_HAS_IS_WITHIN_LIFETIME && (std::is_standard_layout_v<Ts> && ...),
			storage_wrapper<union_generator, inverted_storage>::type, storage_wrapper<union_generator, storage>::type>::template type<Ts...>;
	} // namespace detail_variant

	// Uses inverted storage for standard-layout alternatives with a recoverable tag or else a tagged union.
	template <typename... Ts>
	using variant = detail_variant::variant<detail_variant::variant_storage, Ts...>;
} // namespace azo

template <>
struct std::hash<azo::monostate>
{
	using result_type	= std::size_t;
	using argument_type = azo::monostate;

	std::size_t operator()([[maybe_unused]] azo::monostate const & state) const AZO_NOEXCEPT
	{
		constexpr std::size_t monostateHash = 0xb03c924ec92d7c6f;

		return monostateHash;
	}
};

template <template <typename...> class Storage, typename... Ts>
requires(azo::detail_variant::is_hashable<Ts> && ...)
struct std::hash<azo::detail_variant::variant<Storage, Ts...>>
{
	using result_type	= std::size_t;
	using argument_type = azo::detail_variant::variant<Storage, Ts...>;

	std::size_t operator()(argument_type const & obj) const AZO_NOEXCEPT_COND((std::is_nothrow_invocable_v<std::hash<std::remove_const_t<Ts>>, Ts const &> && ...))
	{
		if (obj.valueless_by_exception())
		{
			constexpr std::size_t valuelessHash = 0x22c08c8cbcae8fc4;
			return valuelessHash;
		}

		return obj.index() + azo::visit(
								 []<typename T>(T const & value)
								 {
									 return std::hash<std::remove_cvref_t<T>>{}(value);
								 },
								 obj);
	}
};
