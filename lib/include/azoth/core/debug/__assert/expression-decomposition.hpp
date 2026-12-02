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

// Copyright (c) 2021-2025 Jeremy Rifkin under the MIT license
// https://github.com/jeremy-rifkin/libassert

#ifndef AZO_ASSERT_EXPRESSION_DECOMPOSITION_HPP
#define AZO_ASSERT_EXPRESSION_DECOMPOSITION_HPP

#include <azoth/base/pp/forward.hpp>
#include <azoth/base/pp/noexcept.hpp>
#include <azoth/core/debug/__assert/platform.hpp>
#include <azoth/core/debug/__assert/utilities.hpp>

#include <string_view>
#include <type_traits>
#include <utility>


namespace azo::debug::detail_assert
{
	namespace ops
	{
		// Only a macro can pass an operator token and its spelling.
#define AZO_ASSERT_GEN_OP_BOILERPLATE(name, op)                                                                                                                \
	struct name                                                                                                                                                \
	{                                                                                                                                                          \
		static constexpr std::string_view OpString = #op;                                                                                                      \
		template <typename A, typename B>                                                                                                                      \
		[[nodiscard]] constexpr decltype(auto) operator()(A && lhs, B && rhs) const AZO_NOEXCEPT_EXPR(AZO_FWD(lhs) op AZO_FWD(rhs))                            \
		{                                                                                                                                                      \
			return AZO_FWD(lhs) op AZO_FWD(rhs);                                                                                                               \
		}                                                                                                                                                      \
	}
#define AZO_ASSERT_GEN_OP_BOILERPLATE_SPECIAL(name, op, cmp)                                                                                                   \
	struct name                                                                                                                                                \
	{                                                                                                                                                          \
		static constexpr std::string_view OpString = #op;                                                                                                      \
		template <typename A, typename B>                                                                                                                      \
		[[nodiscard]] constexpr decltype(auto) operator()(A && lhs, B && rhs) const AZO_NOEXCEPT_EXPR(AZO_FWD(lhs) op AZO_FWD(rhs))                            \
		{ /* no need to forward ints */                                                                                                                        \
			if constexpr (IsIntegralAndNotBool<A> && IsIntegralAndNotBool<B>)                                                                                  \
				return cmp(lhs, rhs);                                                                                                                          \
			else                                                                                                                                               \
				return AZO_FWD(lhs) op AZO_FWD(rhs);                                                                                                           \
		}                                                                                                                                                      \
	}
		AZO_ASSERT_GEN_OP_BOILERPLATE(shl, <<);

		AZO_ASSERT_GEN_OP_BOILERPLATE(shr, >>);

		AZO_ASSERT_GEN_OP_BOILERPLATE(spaceship, <=>);
#ifdef AZO_ASSERT_SAFE_COMPARISONS
		AZO_ASSERT_GEN_OP_BOILERPLATE_SPECIAL(eq, ==, cmp_equal);
		AZO_ASSERT_GEN_OP_BOILERPLATE_SPECIAL(neq, !=, cmp_not_equal);
		AZO_ASSERT_GEN_OP_BOILERPLATE_SPECIAL(gt, >, cmp_greater);
		AZO_ASSERT_GEN_OP_BOILERPLATE_SPECIAL(lt, <, cmp_less);
		AZO_ASSERT_GEN_OP_BOILERPLATE_SPECIAL(gteq, >=, cmp_greater_equal);
		AZO_ASSERT_GEN_OP_BOILERPLATE_SPECIAL(lteq, <=, cmp_less_equal);
#else
		AZO_ASSERT_GEN_OP_BOILERPLATE(eq, ==);

		AZO_ASSERT_GEN_OP_BOILERPLATE(neq, !=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(gt, >);

		AZO_ASSERT_GEN_OP_BOILERPLATE(lt, <);

		AZO_ASSERT_GEN_OP_BOILERPLATE(gteq, >=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(lteq, <=);
#endif
		AZO_ASSERT_GEN_OP_BOILERPLATE(band, &);

		AZO_ASSERT_GEN_OP_BOILERPLATE(bxor, ^);

		AZO_ASSERT_GEN_OP_BOILERPLATE(bor, |);
#ifdef AZO_ASSERT_DECOMPOSE_BINARY_LOGICAL
		struct land
		{
			static constexpr std::string_view OpString = "&&";

			template <typename A, typename B>
			[[nodiscard]] constexpr decltype(auto) operator()(A && lhs, B && rhs) const
			{

					// Supports old-style ASSERT(foo && "Message")
	#if AZO_ASSERT_IS_GCC
				if constexpr (IsStringLiteral<B>)
				{
		#pragma GCC diagnostic push
		#pragma GCC diagnostic ignored "-Wnonnull-compare"
					return AZO_FWD(lhs) && AZO_FWD(rhs);
		#pragma GCC diagnostic pop
				}
				else
				{
					return AZO_FWD(lhs) && AZO_FWD(rhs);
				}
	#else
				return AZO_FWD(lhs) && AZO_FWD(rhs);
	#endif
			}
		};

		AZO_ASSERT_GEN_OP_BOILERPLATE(lor, ||);
#endif
		AZO_ASSERT_GEN_OP_BOILERPLATE(assign, =);

		AZO_ASSERT_GEN_OP_BOILERPLATE(add_assign, +=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(sub_assign, -=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(mul_assign, *=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(div_assign, /=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(mod_assign, %=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(shl_assign, <<=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(shr_assign, >>=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(band_assign, &=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(bxor_assign, ^=);

		AZO_ASSERT_GEN_OP_BOILERPLATE(bor_assign, |=);
#undef AZO_ASSERT_GEN_OP_BOILERPLATE
#undef AZO_ASSERT_GEN_OP_BOILERPLATE_SPECIAL

		constexpr bool ret_lhs(std::string_view opString) AZO_NOEXCEPT
		{
			return opString == "==" || opString == "!=" || opString == "<" || opString == ">" || opString == "<=" || opString == ">=" || opString == "&&" ||
				   opString == "||";
		}
	} // namespace ops

	// Expression decomposition follows lest:
	// https://github.com/martinmoene/lest/blob/master/include/lest/lest.hpp#L829-L853

	// The assert handler computes the value only once.

	template <typename A = nothing, typename B = nothing, typename C = nothing>
	struct expression_decomposer;

	template <>
	struct expression_decomposer<nothing, nothing, nothing>
	{
		explicit constexpr expression_decomposer() = default;

		template <typename O>
			[[nodiscard]] constexpr auto operator<<(O && operand) && AZO_NOEXCEPT_EXPR(expression_decomposer<O, nothing, nothing>(AZO_FWD(operand)))
		{
			return expression_decomposer<O, nothing, nothing>(AZO_FWD(operand));
		}
	};

	// Each generated member must contain its operator token.
#define AZO_ASSERT_GEN_OP_BOILERPLATE_SPACESHIP AZO_ASSERT_GEN_OP_BOILERPLATE(ops::spaceship, <=>)

#ifdef AZO_ASSERT_DECOMPOSE_BINARY_LOGICAL
	#define AZO_ASSERT_GEN_OP_BOILERPLATE_BINARY_LOGICAL                                                                                                       \
		AZO_ASSERT_GEN_OP_BOILERPLATE(ops::land, &&)                                                                                                           \
		AZO_ASSERT_GEN_OP_BOILERPLATE(ops::lor, ||)
#else
	#define AZO_ASSERT_GEN_OP_BOILERPLATE_BINARY_LOGICAL
#endif

#define AZO_ASSERT_DO_GEN_OP_BOILERPLATE                                                                                                                       \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::shl, <<)                                                                                                                \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::shr, >>)                                                                                                                \
	AZO_ASSERT_GEN_OP_BOILERPLATE_SPACESHIP                                                                                                                    \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::eq, ==)                                                                                                                 \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::neq, !=)                                                                                                                \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::gt, >)                                                                                                                  \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::lt, <)                                                                                                                  \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::gteq, >=)                                                                                                               \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::lteq, <=)                                                                                                               \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::band, &)                                                                                                                \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::bxor, ^)                                                                                                                \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::bor, |)                                                                                                                 \
	AZO_ASSERT_GEN_OP_BOILERPLATE_BINARY_LOGICAL                                                                                                               \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::add_assign, +=)                                                                                                         \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::sub_assign, -=)                                                                                                         \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::mul_assign, *=)                                                                                                         \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::div_assign, /=)                                                                                                         \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::mod_assign, %=)                                                                                                         \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::shl_assign, <<=)                                                                                                        \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::shr_assign, >>=)                                                                                                        \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::band_assign, &=)                                                                                                        \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::bxor_assign, ^=)                                                                                                        \
	AZO_ASSERT_GEN_OP_BOILERPLATE(ops::bor_assign, |=)

	template <typename A>
	struct expression_decomposer<A, nothing, nothing>
	{
		// NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members): Captured lvalues retain operand identity and value category.
		A a;
		explicit constexpr expression_decomposer() = delete;

		template <typename U>
		requires(!Isa<U, expression_decomposer>)
		explicit constexpr expression_decomposer(U && a) AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<A, U &&>) : a(AZO_FWD(a))
		{
		}

		[[nodiscard]] constexpr A & get_value() AZO_NOEXCEPT
		{
			return a;
		}

		[[nodiscard]] explicit constexpr operator bool()
		{
			// for ternary support
			return static_cast<bool>(get_value());
		}

		// True returns the lhs. False returns the full computed value.
		[[nodiscard]] constexpr bool ret_lhs() AZO_NOEXCEPT
		{
			// Without a top-level binary operation only A can be returned.
			return true;
		}

		[[nodiscard]] constexpr decltype(auto) take_lhs() AZO_NOEXCEPT
		{
			// Requires ret_lhs(). Keeps the operand's value category.
			return std::forward<A>(a);
		}

#define AZO_ASSERT_GEN_OP_BOILERPLATE(functor, op)                                                                                                             \
	template <typename O>                                                                                                                                      \
	[[nodiscard]] constexpr auto operator op(O && operand) &&                                                                                                  \
	{                                                                                                                                                          \
		return expression_decomposer<A, O, functor>(std::forward<A>(a), AZO_FWD(operand));                                                                     \
	}
		AZO_ASSERT_DO_GEN_OP_BOILERPLATE
		// NOLINTNEXTLINE(misc-unconventional-assign-operator): Returns an operand-assignment expression.
		AZO_ASSERT_GEN_OP_BOILERPLATE(ops::assign, =)
#undef AZO_ASSERT_GEN_OP_BOILERPLATE
	};

	template <typename T>
	T deduce_type(T &&);

	template <typename A, typename B, typename C>
	struct expression_decomposer
	{
		static_assert(!IsNothing<A> && !IsNothing<B> && !IsNothing<C>);
		// NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members): Captured lvalues retain operand identity and value category.
		A a;

		// NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members): Captured lvalues retain operand identity and value category.
		B b;
		explicit constexpr expression_decomposer() = delete;

		template <typename U, typename V>
		explicit constexpr expression_decomposer(U && a, V && b)
			AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<A, U &&> && std::is_nothrow_constructible_v<B, V &&>)
			: a(AZO_FWD(a)),
			  b(AZO_FWD(b))
		{
		}

		[[nodiscard]] constexpr decltype(auto) get_value() AZO_NOEXCEPT_EXPR(C()(a, b))
		{
			return C()(a, b);
		}

		[[nodiscard]] explicit constexpr operator bool()
		{
			// for ternary support
			return static_cast<bool>(get_value());
		}

		// True returns the lhs. False returns the full computed value.
		[[nodiscard]] constexpr bool ret_lhs() AZO_NOEXCEPT_EXPR(ops::ret_lhs(C::OpString))
		{
			return ops::ret_lhs(C::OpString);
		}

		[[nodiscard]] constexpr decltype(auto) take_lhs() AZO_NOEXCEPT
		{
			// Requires ret_lhs().
			return std::forward<A>(a);
		}

#define AZO_ASSERT_GEN_OP_BOILERPLATE(functor, op)                                                                                                             \
	template <typename O>                                                                                                                                      \
	[[nodiscard]] constexpr auto operator op(O && operand) &&                                                                                                  \
	{                                                                                                                                                          \
		static_assert(!IsNothing<A>);                                                                                                                          \
		using v = decltype(deduce_type(get_value())); /* deduce_type turns T&& into T while leaving T& as T& */                                                \
                                                                                                                                                               \
		return expression_decomposer<v, O, functor>(get_value(), AZO_FWD(operand));                                                                            \
	}
		AZO_ASSERT_DO_GEN_OP_BOILERPLATE

		// NOLINTNEXTLINE(misc-unconventional-assign-operator): Returns an operand-assignment expression.
		AZO_ASSERT_GEN_OP_BOILERPLATE(ops::assign, =)
#undef AZO_ASSERT_GEN_OP_BOILERPLATE
	};

#undef AZO_ASSERT_GEN_OP_BOILERPLATE_SPACESHIP
#undef AZO_ASSERT_GEN_OP_BOILERPLATE_BINARY_LOGICAL
#undef AZO_ASSERT_DO_GEN_OP_BOILERPLATE

	// for ternary support
	template <typename U>
	expression_decomposer(U &&) -> expression_decomposer<U>;

	expression_decomposer() -> expression_decomposer<>;
} // namespace azo::debug::detail_assert

#endif
