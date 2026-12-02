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

#ifndef AZO_ASSERT_PLATFORM_HPP
#define AZO_ASSERT_PLATFORM_HPP

// Copyright (c) 2021-2025 Jeremy Rifkin under the MIT license
// https://github.com/jeremy-rifkin/libassert


#ifdef _MSVC_LANG
	#define AZO_ASSERT_CPLUSPLUS _MSVC_LANG
#else
	#define AZO_ASSERT_CPLUSPLUS __cplusplus
#endif

#if AZO_ASSERT_CPLUSPLUS < 202302L
	#error Azoth requires C++23.
#endif

#if defined(__clang__) && !defined(__ibmxl__)
	#define AZO_ASSERT_IS_CLANG		 1
	#define AZO_ASSERT_CLANG_VERSION (__clang_major__ * 100 + __clang_minor__)
#else
	#define AZO_ASSERT_IS_CLANG		 0
	#define AZO_ASSERT_CLANG_VERSION 0
#endif

#if (defined(__GNUC__) || defined(__GNUG__)) && !defined(__clang__) && !defined(__INTEL_COMPILER)
	#define AZO_ASSERT_IS_GCC	   1
	#define AZO_ASSERT_GCC_VERSION (__GNUC__ * 100 + __GNUC_MINOR__)
#else
	#define AZO_ASSERT_IS_GCC	   0
	#define AZO_ASSERT_GCC_VERSION 0
#endif

#if defined(_MSC_VER) && !defined(__clang__) // clang on windows defines _MSC_VER
	#define AZO_ASSERT_IS_MSVC		1
	#define AZO_ASSERT_MSVC_VERSION _MSC_VER
#else
	#define AZO_ASSERT_IS_MSVC		0
	#define AZO_ASSERT_MSVC_VERSION 0
#endif

#ifdef __INTEL_COMPILER
	#define AZO_ASSERT_IS_ICC 1
#else
	#define AZO_ASSERT_IS_ICC 0
#endif

#ifdef __INTEL_LLVM_COMPILER
	#define AZO_ASSERT_IS_ICX 1
#else
	#define AZO_ASSERT_IS_ICX 0
#endif

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"

// Consumers without a host handler use the local assertion path.
#ifndef AZOTH_CONFIG_ASSERT_HOST_HANDLER
	#define AZOTH_CONFIG_ASSERT_HOST_HANDLER 0
#endif

#if AZOTH_CONFIG_ASSERT_HOST_HANDLER && defined(AZOTH_MODULE_NAME)
	#error "An engine module asserts through core. Only a loaded module that links no core sets AZOTH_CONFIG_ASSERT_HOST_HANDLER."
#endif

#if AZO_ASSERT_IS_CLANG || AZO_ASSERT_IS_GCC
	#define AZO_ASSERT_PFUNC		 __extension__ __PRETTY_FUNCTION__
	#define AZO_ASSERT_ATTR_COLD	 [[gnu::cold]]
	#define AZO_ASSERT_ATTR_NOINLINE [[gnu::noinline]]
#else
	#define AZO_ASSERT_PFUNC __FUNCSIG__
	#define AZO_ASSERT_ATTR_COLD
	#define AZO_ASSERT_ATTR_NOINLINE __declspec(noinline)
#endif

namespace azo::debug
{

	namespace detail_assert
	{
		template <bool Expected>
		[[nodiscard]] constexpr bool strong_expect(bool condition) AZO_NOEXCEPT
		{
			if consteval
			{
				return condition;
			}

#if AZO_ASSERT_IS_MSVC
			return condition;
#elif (defined(__clang__) && __clang_major__ >= 11) || __GNUC__ >= 9
			return static_cast<bool>(__builtin_expect_with_probability(condition, Expected, 1));
#else
			return static_cast<bool>(__builtin_expect(condition, Expected));
#endif
		}
	} // namespace detail_assert

} // namespace azo::debug

// __VA_OPT__ needed for GCC, https://gcc.gnu.org/bugzilla/show_bug.cgi?id=44317
#define AZO_ASSERT_VA_ARGS(...) __VA_OPT__(, ) __VA_ARGS__

#include <version>
#if !defined(AZO_ASSERT_NO_STD_FORMAT) && __has_include(<format>) && defined(__cpp_lib_format)
	#define AZO_ASSERT_USE_STD_FORMAT
#endif

#if AZO_ASSERT_IS_CLANG || AZO_ASSERT_IS_GCC
	#define AZO_ASSERT_WARNING_PRAGMA_PUSH _Pragma("GCC diagnostic push")
	#define AZO_ASSERT_WARNING_PRAGMA_POP  _Pragma("GCC diagnostic pop")
#elif AZO_ASSERT_IS_MSVC
	#define AZO_ASSERT_WARNING_PRAGMA_PUSH _Pragma("warning(push)")
	#define AZO_ASSERT_WARNING_PRAGMA_POP  _Pragma("warning(pop)")
#endif

// Debug traps expand at the assertion site so the debugger stops on the caller.
#if AZO_ASSERT_IS_CLANG || AZO_ASSERT_IS_ICX
	#define AZO_ASSERT_BREAKPOINT() __builtin_debugtrap()
#elif AZO_ASSERT_IS_MSVC || AZO_ASSERT_IS_ICC
	#define AZO_ASSERT_BREAKPOINT() __debugbreak()
#elif AZO_ASSERT_IS_GCC
	#if AZO_ASSERT_GCC_VERSION >= 1200
		#define AZO_ASSERT_IGNORE_CPP20_EXTENSION_WARNING _Pragma("GCC diagnostic ignored \"-Wc++20-extensions\"")
	#else
		#define AZO_ASSERT_IGNORE_CPP20_EXTENSION_WARNING
	#endif
	#define AZO_ASSERT_ASM_BREAKPOINT(instruction)                                                                                                             \
		do                                                                                                                                                     \
		{                                                                                                                                                      \
			AZO_ASSERT_WARNING_PRAGMA_PUSH                                                                                                                     \
			AZO_ASSERT_IGNORE_CPP20_EXTENSION_WARNING                                                                                                          \
			__asm__ __volatile__(instruction);                                                                                                                 \
			AZO_ASSERT_WARNING_PRAGMA_POP                                                                                                                      \
		} while (0)
	// Trap encodings follow LLVM's debugtrap lowering at llvm-project e9954ec087d6.
	#if defined(__i386__) || defined(__x86_64__)
		#define AZO_ASSERT_BREAKPOINT() AZO_ASSERT_ASM_BREAKPOINT("int3")
	#elif defined(__arm__) || defined(__thumb__)
		#if __ARM_ARCH >= 5
			#define AZO_ASSERT_BREAKPOINT() AZO_ASSERT_ASM_BREAKPOINT("bkpt #0")
		#else
			#define AZO_ASSERT_BREAKPOINT() AZO_ASSERT_ASM_BREAKPOINT("udf #0xfe")
		#endif
	#elif defined(__aarch64__) || defined(_M_ARM64)
		#define AZO_ASSERT_BREAKPOINT() AZO_ASSERT_ASM_BREAKPOINT("brk #0xf000")
	#else
		#define AZO_ASSERT_BREAKPOINT()
	#endif
#else
	#define AZO_ASSERT_BREAKPOINT()
#endif

#endif
