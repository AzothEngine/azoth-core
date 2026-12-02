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

#ifndef AZO_ASSERT_UTILITIES_HPP
#define AZO_ASSERT_UTILITIES_HPP

#include <azoth/base/pp/discard.hpp>
#include <azoth/base/pp/noexcept.hpp>
#include <azoth/core/debug/__assert/platform.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <source_location>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace azo::debug
{

	// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): Compiler source locations convert into assertion diagnostics.
	using source_location = std::source_location;

	enum class assert_type : std::uint8_t
	{
		eDebugAssertion,
		eAssertion, //!< AZO_ENFORCE reports this in both debug and release builds.
		eAssumption,
		ePanic,
		eUnreachable,
	};

	using host_assert_handler = void (*)(const char * file, std::uint32_t line, assert_type kind, const char * expression, const char * message) AZO_NOEXCEPT;

	AZO_CORE_API void report_host_assert(const char * file, std::uint32_t line, assert_type kind, const char * expression, const char * message) AZO_NOEXCEPT;

} // namespace azo::debug

namespace azo::debug
{

	namespace detail_assert
	{
		AZO_CORE_API void primitive_assert_impl(
			bool condition, bool normalAssert, const char * expression, const char * signature, source_location location, const char * message = nullptr);

		[[noreturn]] AZO_CORE_API void primitive_panic_impl(const char * signature, source_location location, const char * message);

#if AZOTH_CONFIG_ASSERT_HOST_HANDLER
		[[nodiscard]] inline host_assert_handler & image_host_assert_handler() AZO_NOEXCEPT
		{
			// NOLINTNEXTLINE(azoth-header-state): only a loaded module that links no core has this slot. Its entry point stores the host's handler.
			static constinit host_assert_handler s_Handler = nullptr;

			return s_Handler;
		}
#endif

		[[nodiscard]] constexpr const char * host_assert_message(std::nullptr_t /*unused*/) AZO_NOEXCEPT
		{
			return nullptr;
		}

		template <typename First, typename... Rest>
		[[nodiscard]] constexpr const char * host_assert_message(std::nullptr_t /*unused*/, const First & first, const Rest &... /*unused*/) AZO_NOEXCEPT
		{
			if constexpr (std::is_convertible_v<const First &, const char *>)
			{
				return first;
			}
			else
			{
				return nullptr;
			}
		}

#if AZOTH_CONFIG_ASSERT_HOST_HANDLER
		AZO_ASSERT_ATTR_COLD AZO_ASSERT_ATTR_NOINLINE inline void host_assert_fail(
			const source_location location, const assert_type kind, const char * expression, const char * message) AZO_NOEXCEPT
		{
			const host_assert_handler handler = image_host_assert_handler();
			if (handler == nullptr)
			{
				std::abort();
			}

			handler(location.file_name(), location.line(), kind, expression, message);
		}

		[[noreturn]] AZO_ASSERT_ATTR_COLD AZO_ASSERT_ATTR_NOINLINE inline void host_panic(
			const source_location location, const assert_type kind, const char * message) AZO_NOEXCEPT
		{
			host_assert_fail(location, kind, "", message);
			std::abort();
		}
#endif

		// Macros keep the caller signature and expression text. Disabled asserts skip evaluation.
#define AZO_ASSERT_PHONY_USE(E) (AZO_DISCARD(::azo::debug::detail_assert::AlwaysFalse<decltype(E)>))

#if AZOTH_CONFIG_ASSERT_HOST_HANDLER && !defined(NDEBUG)
	#define AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(c, ...)                                                                                                          \
		((c) ? AZO_DISCARD(0)                                                                                                                            \
			 : ::azo::debug::detail_assert::host_assert_fail(std::source_location::current(),                                                                  \
				   ::azo::debug::assert_type::eDebugAssertion,                                                                                                 \
				   #c,                                                                                                                                         \
				   ::azo::debug::detail_assert::host_assert_message(nullptr AZO_ASSERT_VA_ARGS(__VA_ARGS__))))
#elifndef NDEBUG
	#define AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(c, ...)                                                                                                          \
		azo::debug::detail_assert::primitive_assert_impl(                                                                                                      \
			c, false, #c, std::span{ AZO_ASSERT_PFUNC }.data(), std::source_location::current() AZO_ASSERT_VA_ARGS(__VA_ARGS__))
#else
	#define AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(c, ...) AZO_ASSERT_PHONY_USE(c)
#endif

#if AZOTH_CONFIG_ASSERT_HOST_HANDLER
	#define AZO_ASSERT_PRIMITIVE_PANIC(message)                                                                                                                \
		::azo::debug::detail_assert::host_panic(std::source_location::current(), ::azo::debug::assert_type::ePanic, message)
#else
	#define AZO_ASSERT_PRIMITIVE_PANIC(message)                                                                                                                \
		::azo::debug::detail_assert::primitive_panic_impl(std::span{ AZO_ASSERT_PFUNC }.data(), std::source_location::current(), message)
#endif
	} // namespace detail_assert

#if AZOTH_CONFIG_ASSERT_HOST_HANDLER
	inline void set_host_assert_handler(const host_assert_handler handler) AZO_NOEXCEPT
	{
		detail_assert::image_host_assert_handler() = handler;
	}
#endif

} // namespace azo::debug


namespace azo::debug
{

	namespace detail_assert
	{
		[[nodiscard]] constexpr std::string_view substring_bounded_by(std::string_view signature, std::string_view left, std::string_view right) AZO_NOEXCEPT
		{
			const auto opening = signature.find(left);
			const auto closing = signature.rfind(right);
			if (opening == std::string_view::npos || closing == std::string_view::npos)
			{
				return signature;
			}

			const auto first = opening + left.size();
			if (closing < first)
			{
				return signature;
			}

			return signature.substr(first, closing - first);
		}

		template <typename T>
		[[nodiscard]] std::string_view type_name() AZO_NOEXCEPT
		{
			constexpr std::span function{ AZO_ASSERT_PFUNC };
			const std::string_view signature{ function.data(), function.size() - 1 };
			// Cases to handle:
			// gcc:   constexpr std::string_view ns::type_name() [with T = int; std::string_view = std::basic_string_view<char>]
			// clang: std::string_view ns::type_name() [T = int]
			// msvc:  class std::basic_string_view<char,struct std::char_traits<char> > __cdecl ns::type_name<int>(void)
#if AZO_ASSERT_IS_CLANG
			return substring_bounded_by(signature, "[T = ", "]");
#elif AZO_ASSERT_IS_GCC
			return substring_bounded_by(signature, "[with T = ", "; std::string_view = ");
#elif AZO_ASSERT_IS_MSVC
			return substring_bounded_by(signature, "type_name<", ">(void)");
#else
			return signature;
#endif
		}

		[[nodiscard]] AZO_CORE_API std::string prettify_type(std::string type);
	} // namespace detail_assert

} // namespace azo::debug


namespace azo::debug
{

	namespace detail_assert
	{
		struct nothing
		{
		};

		template <typename T>
		inline constexpr bool IsNothing = std::is_same_v<T, nothing>;

		// Dependent false fails a static_assert only on instantiation. PHONY_USE uses it too.
		template <typename T>
		inline constexpr bool AlwaysFalse = false;

		template <typename T>
		using strip = std::remove_cvref_t<T>;

		// intentionally not stripping B
		template <typename A, typename B>
		inline constexpr bool Isa = std::is_same_v<strip<A>, B>;

		template <typename T>
		inline constexpr bool IsIntegralAndNotBool = std::is_integral_v<strip<T>> && !Isa<T, bool>;

		template <typename T>
		inline constexpr bool IsArithNotBoolChar = std::is_arithmetic_v<strip<T>> && !Isa<T, bool> && !Isa<T, char>;

		template <typename T>
		inline constexpr bool IsStringType = std::is_convertible_v<T, std::string_view> && !std::is_same_v<T, std::nullptr_t>;

		// char(&)[20], const char(&)[20], const char(&)[]
		template <typename T>
		inline constexpr bool IsStringLiteral =
			std::is_lvalue_reference_v<T> && std::is_array_v<std::remove_reference_t<T>> && Isa<std::remove_extent_t<std::remove_reference_t<T>>, char>;
	} // namespace detail_assert

} // namespace azo::debug


namespace azo::debug
{

	namespace detail_assert
	{
		template <typename T, typename U>
		[[nodiscard]] constexpr bool cmp_equal(T t, U u) AZO_NOEXCEPT_EXPR(std::cmp_equal(+t, +u))
		{
			return std::cmp_equal(+t, +u);
		}

		template <typename T, typename U>
		[[nodiscard]] constexpr bool cmp_not_equal(T t, U u) AZO_NOEXCEPT_EXPR(std::cmp_not_equal(+t, +u))
		{
			return std::cmp_not_equal(+t, +u);
		}

		template <typename T, typename U>
		[[nodiscard]] constexpr bool cmp_less(T t, U u) AZO_NOEXCEPT_EXPR(std::cmp_less(+t, +u))
		{
			return std::cmp_less(+t, +u);
		}

		template <typename T, typename U>
		[[nodiscard]] constexpr bool cmp_greater(T t, U u) AZO_NOEXCEPT_EXPR(std::cmp_greater(+t, +u))
		{
			return std::cmp_greater(+t, +u);
		}

		template <typename T, typename U>
		[[nodiscard]] constexpr bool cmp_less_equal(T t, U u) AZO_NOEXCEPT_EXPR(std::cmp_less_equal(+t, +u))
		{
			return std::cmp_less_equal(+t, +u);
		}

		template <typename T, typename U>
		[[nodiscard]] constexpr bool cmp_greater_equal(T t, U u) AZO_NOEXCEPT_EXPR(std::cmp_greater_equal(+t, +u))
		{
			return std::cmp_greater_equal(+t, +u);
		}
	} // namespace detail_assert

} // namespace azo::debug

#endif
