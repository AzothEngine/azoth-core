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

// NOLINTBEGIN(readability-identifier-naming): Macro-local names must stay unique at every expansion site.

#ifndef AZO_ASSERT_ASSERT_MACROS_HPP
#define AZO_ASSERT_ASSERT_MACROS_HPP

// IWYU pragma: private, include "azoth/core/debug/assert.hpp"

// Copyright (c) 2021-2025 Jeremy Rifkin under the MIT license
// https://github.com/jeremy-rifkin/libassert

#include <azoth/core/debug/__assert/platform.hpp>

#include <array>		   // IWYU pragma: keep
#include <source_location> // IWYU pragma: keep
#include <span>			   // IWYU pragma: keep
#include <string_view>	   // IWYU pragma: keep
#include <utility>		   // IWYU pragma: keep

// Macros keep expression text and caller location and value category. A disabled AZO_ASSERT skips evaluation.

// Macro mapping utility by William Swanson https://github.com/swansontec/map-macro/blob/master/map.h
#define AZO_ASSERT_EVAL0(...) __VA_ARGS__
#define AZO_ASSERT_EVAL1(...) AZO_ASSERT_EVAL0(AZO_ASSERT_EVAL0(AZO_ASSERT_EVAL0(__VA_ARGS__)))
#define AZO_ASSERT_EVAL2(...) AZO_ASSERT_EVAL1(AZO_ASSERT_EVAL1(AZO_ASSERT_EVAL1(__VA_ARGS__)))
#define AZO_ASSERT_EVAL3(...) AZO_ASSERT_EVAL2(AZO_ASSERT_EVAL2(AZO_ASSERT_EVAL2(__VA_ARGS__)))
#define AZO_ASSERT_EVAL4(...) AZO_ASSERT_EVAL3(AZO_ASSERT_EVAL3(AZO_ASSERT_EVAL3(__VA_ARGS__)))
#define AZO_ASSERT_EVAL(...)  AZO_ASSERT_EVAL4(AZO_ASSERT_EVAL4(AZO_ASSERT_EVAL4(__VA_ARGS__)))
#define AZO_ASSERT_MAP_END(...)
#define AZO_ASSERT_MAP_OUT
#define AZO_ASSERT_MAP_COMMA				  ,
#define AZO_ASSERT_MAP_GET_END2()			  0, AZO_ASSERT_MAP_END
#define AZO_ASSERT_MAP_GET_END1(...)		  AZO_ASSERT_MAP_GET_END2
#define AZO_ASSERT_MAP_GET_END(...)			  AZO_ASSERT_MAP_GET_END1
#define AZO_ASSERT_MAP_NEXT0(test, next, ...) next AZO_ASSERT_MAP_OUT
#define AZO_ASSERT_MAP_NEXT1(test, next)	  AZO_ASSERT_MAP_NEXT0(test, next, 0)
#define AZO_ASSERT_MAP_NEXT(test, next)		  AZO_ASSERT_MAP_NEXT1(AZO_ASSERT_MAP_GET_END test, next)
#define AZO_ASSERT_MAP0(f, x, peek, ...)	  f(x) AZO_ASSERT_MAP_NEXT(peek, AZO_ASSERT_MAP1)(f, peek, __VA_ARGS__)
#define AZO_ASSERT_MAP1(f, x, peek, ...)	  f(x) AZO_ASSERT_MAP_NEXT(peek, AZO_ASSERT_MAP0)(f, peek, __VA_ARGS__)
#define AZO_ASSERT_MAP_LIST_NEXT1(test, next) AZO_ASSERT_MAP_NEXT0(test, AZO_ASSERT_MAP_COMMA next, 0)
#define AZO_ASSERT_MAP_LIST_NEXT(test, next)  AZO_ASSERT_MAP_LIST_NEXT1(AZO_ASSERT_MAP_GET_END test, next)
#define AZO_ASSERT_MAP_LIST0(f, x, peek, ...) f(x) AZO_ASSERT_MAP_LIST_NEXT(peek, AZO_ASSERT_MAP_LIST1)(f, peek, __VA_ARGS__)
#define AZO_ASSERT_MAP_LIST1(f, x, peek, ...) f(x) AZO_ASSERT_MAP_LIST_NEXT(peek, AZO_ASSERT_MAP_LIST0)(f, peek, __VA_ARGS__)
#define AZO_ASSERT_MAP(f, ...)				  AZO_ASSERT_EVAL(AZO_ASSERT_MAP1(f, __VA_ARGS__, ()()(), ()()(), ()()(), 0))

#define AZO_ASSERT_STRINGIFY(x) std::string_view{ #x },
#define AZO_ASSERT_COMMA		,

#if AZO_ASSERT_IS_CLANG || AZO_ASSERT_IS_GCC
	#if AZO_ASSERT_IS_GCC
		#define AZO_ASSERT_EXPRESSION_DECOMP_WARNING_PRAGMA                                                                                                    \
			_Pragma("GCC diagnostic ignored \"-Wparentheses\"") _Pragma("GCC diagnostic ignored \"-Wuseless-cast\"")

	#else
		#define AZO_ASSERT_EXPRESSION_DECOMP_WARNING_PRAGMA                                                                                                    \
			_Pragma("GCC diagnostic ignored \"-Wparentheses\"") _Pragma("GCC diagnostic ignored \"-Woverloaded-shift-op-parentheses\"")
	#endif
#else
	#define AZO_ASSERT_EXPRESSION_DECOMP_WARNING_PRAGMA
#endif

namespace azo::debug
{
	// NOLINTNEXTLINE(readability-identifier-naming): Loud because users read it in the compile error.
	inline void ERROR_ASSERTION_FAILURE_IN_CONSTEXPR_CONTEXT()
	{
		// A non-constexpr no-op makes assertion failure invalid during constant evaluation.
	}

} // namespace azo::debug

#if defined(__cpp_constexpr) && __cpp_constexpr >= 202211L
	#define AZO_ASSERT_STATIC_DATA(name, type, expr_str, ...)                                                                                                  \
		using azo_assert_params_t = azo::debug::detail_assert::assert_static_parameters;                                                                       \
		static constexpr std::array azo_assert_arg_strings{ AZO_ASSERT_MAP(AZO_ASSERT_STRINGIFY AZO_ASSERT_VA_ARGS(__VA_ARGS__)) std::string_view{} };         \
		static constexpr azo_assert_params_t _azo_assert_params = {                                                                                            \
			name AZO_ASSERT_COMMA type AZO_ASSERT_COMMA expr_str AZO_ASSERT_COMMA std::source_location::current()                                              \
				AZO_ASSERT_COMMA{ azo_assert_arg_strings.data(), azo_assert_arg_strings.size() } AZO_ASSERT_COMMA                                              \
		};                                                                                                                                                     \
		const azo_assert_params_t * azo_assert_params = &_azo_assert_params;
#else
	#define AZO_ASSERT_STATIC_DATA(name, type, expr_str, ...)                                                                                                  \
		using azo_assert_params_t					  = azo::debug::detail_assert::assert_static_parameters;                                                   \
		const azo_assert_params_t * azo_assert_params = [] -> const azo_assert_params_t *                                                                      \
		{                                                                                                                                                      \
			static constexpr std::array azo_assert_arg_strings{ AZO_ASSERT_MAP(AZO_ASSERT_STRINGIFY AZO_ASSERT_VA_ARGS(__VA_ARGS__)) std::string_view{} };     \
			static constexpr azo_assert_params_t _azo_assert_params = {                                                                                        \
				name AZO_ASSERT_COMMA type AZO_ASSERT_COMMA expr_str AZO_ASSERT_COMMA std::source_location::current()                                          \
					AZO_ASSERT_COMMA{ azo_assert_arg_strings.data(), azo_assert_arg_strings.size() } AZO_ASSERT_COMMA                                          \
			};                                                                                                                                                 \
			return &_azo_assert_params;                                                                                                                        \
		}();
#endif

// Statement expressions allow _Pragma. The wrapper struct keeps lvalues that a ternary would copy.
#if AZO_ASSERT_IS_MSVC
	#define AZO_ASSERT_INVOKE_VAL_PRETTY_FUNCTION_ARG , azo::debug::detail_assert::pretty_function_name_wrapper{ azo_assert_msvc_pfunc }
#else
	#define AZO_ASSERT_INVOKE_VAL_PRETTY_FUNCTION_ARG , azo::debug::detail_assert::pretty_function_name_wrapper{ std::span{ AZO_ASSERT_PFUNC }.data() }
#endif
#define AZO_ASSERT_PRETTY_FUNCTION_ARG , azo::debug::detail_assert::pretty_function_name_wrapper{ std::span{ AZO_ASSERT_PFUNC }.data() }

#define AZO_ASSERT_BREAKPOINT_IF_DEBUGGING()                                                                                                                   \
	do                                                                                                                                                         \
		if (azo::debug::is_debugger_present())                                                                                                                 \
		{                                                                                                                                                      \
			AZO_ASSERT_BREAKPOINT();                                                                                                                           \
		}                                                                                                                                                      \
	while (0)

#ifdef AZO_ASSERT_BREAK_ON_FAIL
	#define AZO_ASSERT_BREAKPOINT_IF_DEBUGGING_ON_FAIL() AZO_ASSERT_BREAKPOINT_IF_DEBUGGING()
#else
	#define AZO_ASSERT_BREAKPOINT_IF_DEBUGGING_ON_FAIL()
#endif

#if AZOTH_CONFIG_ASSERT_HOST_HANDLER
	#define AZO_ASSERT_ASSERT_MAIN_BODY(expr, name, type, failaction, decomposer_name, condition_value, pretty_function_arg, ...)                              \
		if (azo::debug::detail_assert::strong_expect<false>(!(condition_value)))                                                                               \
		{                                                                                                                                                      \
			azo::debug::ERROR_ASSERTION_FAILURE_IN_CONSTEXPR_CONTEXT();                                                                                        \
			failaction azo::debug::detail_assert::host_assert_fail(std::source_location::current(),                                                            \
				azo::debug::assert_type::type,                                                                                                                 \
				#expr,                                                                                                                                         \
				azo::debug::detail_assert::host_assert_message(nullptr AZO_ASSERT_VA_ARGS(__VA_ARGS__)));                                                      \
		}
	#define AZO_ASSERT_PANIC_MAIN_BODY(name, type, pretty_function_arg, ...)                                                                                   \
		azo::debug::ERROR_ASSERTION_FAILURE_IN_CONSTEXPR_CONTEXT();                                                                                            \
		azo::debug::detail_assert::host_panic(std::source_location::current(),                                                                                 \
			azo::debug::assert_type::type,                                                                                                                     \
			azo::debug::detail_assert::host_assert_message(nullptr AZO_ASSERT_VA_ARGS(__VA_ARGS__)));
#endif

// A host can provide its own assertion instrumentation.
#ifndef AZO_ASSERT_ASSERT_MAIN_BODY
	#define AZO_ASSERT_ASSERT_MAIN_BODY(expr, name, type, failaction, decomposer_name, condition_value, pretty_function_arg, ...)                              \
		if (azo::debug::detail_assert::strong_expect<false>(!(condition_value)))                                                                               \
		{                                                                                                                                                      \
			azo::debug::ERROR_ASSERTION_FAILURE_IN_CONSTEXPR_CONTEXT();                                                                                        \
			AZO_ASSERT_BREAKPOINT_IF_DEBUGGING_ON_FAIL();                                                                                                      \
			failaction AZO_ASSERT_STATIC_DATA(name, azo::debug::assert_type::type, #expr, __VA_ARGS__)                                                         \
				azo::debug::detail_assert::process_assert_fail(decomposer_name, azo_assert_params AZO_ASSERT_VA_ARGS(__VA_ARGS__) pretty_function_arg);        \
		}
#endif
#ifndef AZO_ASSERT_PANIC_MAIN_BODY
	#define AZO_ASSERT_PANIC_MAIN_BODY(name, type, pretty_function_arg, ...)                                                                                   \
		azo::debug::ERROR_ASSERTION_FAILURE_IN_CONSTEXPR_CONTEXT();                                                                                            \
		AZO_ASSERT_BREAKPOINT_IF_DEBUGGING_ON_FAIL();                                                                                                          \
		AZO_ASSERT_STATIC_DATA(name, azo::debug::assert_type::type, "", __VA_ARGS__)                                                                           \
		azo::debug::detail_assert::process_panic(azo_assert_params AZO_ASSERT_VA_ARGS(__VA_ARGS__) pretty_function_arg);
#endif

#define AZO_ASSERT_INVOKE(expr, name, type, failaction, ...)                                                                                                   \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		AZO_ASSERT_WARNING_PRAGMA_PUSH                                                                                                                         \
		AZO_ASSERT_EXPRESSION_DECOMP_WARNING_PRAGMA                                                                                                            \
		auto azo_assert_decomposer = azo::debug::detail_assert::expression_decomposer(azo::debug::detail_assert::expression_decomposer{} << expr);             \
		AZO_ASSERT_WARNING_PRAGMA_POP                                                                                                                          \
		AZO_ASSERT_ASSERT_MAIN_BODY(expr,                                                                                                                      \
			name,                                                                                                                                              \
			type,                                                                                                                                              \
			failaction,                                                                                                                                        \
			azo_assert_decomposer,                                                                                                                             \
			static_cast<bool>(azo_assert_decomposer.get_value()),                                                                                              \
			AZO_ASSERT_PRETTY_FUNCTION_ARG,                                                                                                                    \
			__VA_ARGS__)                                                                                                                                       \
	} while (0)

#define AZO_ASSERT_INVOKE_PANIC(name, type, ...)                                                                                                               \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		AZO_ASSERT_PANIC_MAIN_BODY(name, type, AZO_ASSERT_PRETTY_FUNCTION_ARG, __VA_ARGS__)                                                                    \
	} while (0)

#if AZO_ASSERT_IS_CLANG || AZO_ASSERT_IS_GCC
	// Parenthesized for decltype(auto) because clang binds __extension__ low. Pragmas: https://github.com/llvm/llvm-project/issues/63897
	#define AZO_ASSERT_ASSERT_STMT_EXPR(B, R)                                                                                                                  \
		(__extension__({                                                                                                                                       \
			AZO_ASSERT_WARNING_PRAGMA_PUSH                                                                                                                     \
			AZO_ASSERT_EXPRESSION_DECOMP_WARNING_PRAGMA                                                                                                        \
			B AZO_ASSERT_WARNING_PRAGMA_POP                                                                                                                    \
			R                                                                                                                                                  \
		}))
#else
	#define AZO_ASSERT_ASSERT_STMT_EXPR(B, R)                                                                                                                  \
		[&](const char * azo_assert_msvc_pfunc)                                                                                                                \
		{                                                                                                                                                      \
			B return R                                                                                                                                         \
		}(std::span{ AZO_ASSERT_PFUNC }.data())
#endif


namespace azo::debug::detail_assert
{
	template <typename T>
	constexpr bool static_cast_to_bool(T & t)
	{
		return static_cast<bool>(t);
	}
} // namespace azo::debug::detail_assert



#define AZO_ASSERT_INVOKE_VAL(expr, check_expression, name, type, failaction, ...)                                                                             \
	AZO_ASSERT_ASSERT_STMT_EXPR(                                                                                                                               \
		auto azo_assert_decomposer		  = azo::debug::detail_assert::expression_decomposer(azo::debug::detail_assert::expression_decomposer{} << expr);      \
		decltype(auto) azo_assert_value	  = azo_assert_decomposer.get_value();                                                                                 \
		constexpr bool azo_assert_ret_lhs = azo_assert_decomposer.ret_lhs();                                                                                   \
		if constexpr (check_expression){ AZO_ASSERT_ASSERT_MAIN_BODY(expr,                                                                                     \
			name,                                                                                                                                              \
			type,                                                                                                                                              \
			failaction,                                                                                                                                        \
			azo_assert_decomposer, /* MSVC hits an ICE on static_cast<bool> of a decltype(auto) value inside a lambda. https://godbolt.org/z/Kq8Wb6q5j */      \
			azo::debug::detail_assert::static_cast_to_bool(azo_assert_value),                                                                                  \
			AZO_ASSERT_INVOKE_VAL_PRETTY_FUNCTION_ARG,                                                                                                         \
			__VA_ARGS__) }, /* Relies on inlining this call for speed */                                                                                       \
		azo::debug::detail_assert::get_expression_return_value<azo_assert_ret_lhs AZO_ASSERT_COMMA std::is_lvalue_reference_v<decltype(azo_assert_value)>>(    \
			azo_assert_value, azo_assert_decomposer);)                                                                                                         \
		.value

#ifdef NDEBUG
	#define AZO_ASSERT_ASSUME_ACTION std::unreachable();
#else
	#define AZO_ASSERT_ASSUME_ACTION
#endif
#define AZO_ASSERT_NOP_ACTION


#ifndef NDEBUG
	#define AZO_ASSERT_DEBUG_ASSERT(expr, ...) AZO_ASSERT_INVOKE(expr, "ASSERT", eDebugAssertion, AZO_ASSERT_NOP_ACTION, __VA_ARGS__)
#else
	#define AZO_ASSERT_DEBUG_ASSERT(expr, ...) AZO_DISCARD(0)
#endif

#define AZO_ASSERT_ASSERT(expr, ...) AZO_ASSERT_INVOKE(expr, "ENFORCE", eAssertion, AZO_ASSERT_NOP_ACTION, __VA_ARGS__)

#define AZO_ASSERT_ASSUME(expr, ...) AZO_ASSERT_INVOKE(expr, "ASSUME", eAssumption, AZO_ASSERT_ASSUME_ACTION, __VA_ARGS__)

#define AZO_ASSERT_PANIC(...) AZO_ASSERT_INVOKE_PANIC("PANIC", ePanic, __VA_ARGS__)

#ifndef NDEBUG
	#define AZO_ASSERT_UNREACHABLE(...) AZO_ASSERT_INVOKE_PANIC("UNREACHABLE", eUnreachable, __VA_ARGS__)
#else
	#define AZO_ASSERT_UNREACHABLE(...) std::unreachable()
#endif


#ifndef NDEBUG
	#define AZO_ASSERT_DEBUG_ASSERT_VAL(expr, ...) AZO_ASSERT_INVOKE_VAL(expr, true, "ASSERT_VAL", eDebugAssertion, AZO_ASSERT_NOP_ACTION, __VA_ARGS__)
#else
	#define AZO_ASSERT_DEBUG_ASSERT_VAL(expr, ...) AZO_ASSERT_INVOKE_VAL(expr, false, "ASSERT_VAL", eDebugAssertion, AZO_ASSERT_NOP_ACTION, __VA_ARGS__)
#endif

#define AZO_ASSERT_ASSUME_VAL(expr, ...) AZO_ASSERT_INVOKE_VAL(expr, true, "ASSUME_VAL", eAssumption, AZO_ASSERT_ASSUME_ACTION, __VA_ARGS__)

#define AZO_ASSERT_ASSERT_VAL(expr, ...) AZO_ASSERT_INVOKE_VAL(expr, true, "ENFORCE_VAL", eAssertion, AZO_ASSERT_NOP_ACTION, __VA_ARGS__)

// Public assertion names wrap the AZO_ASSERT_* implementation macros.
#define AZO_ENFORCE(...)	 AZO_ASSERT_ASSERT(__VA_ARGS__)
#define AZO_ASSERT(...)		 AZO_ASSERT_DEBUG_ASSERT(__VA_ARGS__)
#define AZO_PANIC(...)		 AZO_ASSERT_PANIC(__VA_ARGS__)
#define AZO_ENFORCE_VAL(...) AZO_ASSERT_ASSERT_VAL(__VA_ARGS__)
#define AZO_ASSERT_VAL(...)	 AZO_ASSERT_DEBUG_ASSERT_VAL(__VA_ARGS__)

#endif // AZO_ASSERT_ASSERT_MACROS_HPP

// NOLINTEND(readability-identifier-naming)
