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

#include <type_traits>

#include "azoth/base/pp/noexcept.hpp"

namespace azo
{
	template <typename E>
	concept Enum = std::is_enum_v<E> && requires { typename std::underlying_type_t<E>; };

	template <typename E>
	concept scoped_enum = Enum<E> && (!std::is_convertible_v<E, std::underlying_type_t<E>>);

	template <Enum E>
	using enum_underlying = std::underlying_type_t<E>;

	template <Enum E>
	using enum_bits = std::make_unsigned_t<enum_underlying<E>>;

	template <Enum E>
	[[nodiscard]] constexpr enum_underlying<E> ToUnderlying(E value) AZO_NOEXCEPT
	{
		return static_cast<enum_underlying<E>>(value);
	}

	template <Enum E>
	[[nodiscard]] constexpr enum_bits<E> to_bits(E value) AZO_NOEXCEPT
	{
		return static_cast<enum_bits<E>>(static_cast<enum_underlying<E>>(value));
	}

	template <Enum E>
	[[nodiscard]] constexpr E from_bits(enum_bits<E> bits) AZO_NOEXCEPT
	{
		return static_cast<E>(static_cast<enum_underlying<E>>(bits));
	}
} // namespace azo

/**
 * \brief Invoke at namespace scope beside the scoped enum so ADL finds its operators and has_any/has_all.
 */
// NOLINTBEGIN(bugprone-macro-parentheses): EnumType is a type and cannot be parenthesized.
#define AZO_ENABLE_ENUM_BITWISE(EnumType)                                                                                                                      \
	static_assert(::azo::scoped_enum<EnumType>, "AZO_ENABLE_ENUM_BITWISE requires an enum class type");                                                        \
	static_assert(std::is_unsigned_v<::azo::enum_underlying<EnumType>>, "AZO_ENABLE_ENUM_BITWISE requires an unsigned enum underlying type");                  \
	[[nodiscard]] constexpr EnumType operator|(EnumType lhs, EnumType rhs) AZO_NOEXCEPT                                                                            \
	{                                                                                                                                                          \
		return ::azo::from_bits<EnumType>(::azo::to_bits(lhs) | ::azo::to_bits(rhs));                                                                          \
	}                                                                                                                                                          \
	[[nodiscard]] constexpr EnumType operator&(EnumType lhs, EnumType rhs) AZO_NOEXCEPT                                                                            \
	{                                                                                                                                                          \
		return ::azo::from_bits<EnumType>(::azo::to_bits(lhs) & ::azo::to_bits(rhs));                                                                          \
	}                                                                                                                                                          \
	[[nodiscard]] constexpr EnumType operator^(EnumType lhs, EnumType rhs) AZO_NOEXCEPT                                                                            \
	{                                                                                                                                                          \
		return ::azo::from_bits<EnumType>(::azo::to_bits(lhs) ^ ::azo::to_bits(rhs));                                                                          \
	}                                                                                                                                                          \
	[[nodiscard]] constexpr EnumType operator~(EnumType value) AZO_NOEXCEPT                                                                                        \
	{                                                                                                                                                          \
		return ::azo::from_bits<EnumType>(~::azo::to_bits(value));                                                                                             \
	}                                                                                                                                                          \
	constexpr EnumType & operator|=(EnumType & lhs, EnumType rhs) AZO_NOEXCEPT                                                                                     \
	{                                                                                                                                                          \
		lhs = lhs | rhs;                                                                                                                                       \
                                                                                                                                                               \
		return lhs;                                                                                                                                            \
	}                                                                                                                                                          \
	constexpr EnumType & operator&=(EnumType & lhs, EnumType rhs) AZO_NOEXCEPT                                                                                     \
	{                                                                                                                                                          \
		lhs = lhs & rhs;                                                                                                                                       \
                                                                                                                                                               \
		return lhs;                                                                                                                                            \
	}                                                                                                                                                          \
	constexpr EnumType & operator^=(EnumType & lhs, EnumType rhs) AZO_NOEXCEPT                                                                                     \
	{                                                                                                                                                          \
		lhs = lhs ^ rhs;                                                                                                                                       \
                                                                                                                                                               \
		return lhs;                                                                                                                                            \
	}                                                                                                                                                          \
	[[nodiscard]] constexpr bool has_any(EnumType value, EnumType bits) AZO_NOEXCEPT                                                                               \
	{                                                                                                                                                          \
		return (::azo::to_bits(value) & ::azo::to_bits(bits)) != ::azo::enum_bits<EnumType>{ 0 };                                                              \
	}                                                                                                                                                          \
	[[nodiscard]] constexpr bool has_all(EnumType value, EnumType bits) AZO_NOEXCEPT                                                                               \
	{                                                                                                                                                          \
		return (::azo::to_bits(value) & ::azo::to_bits(bits)) == ::azo::to_bits(bits);                                                                         \
	}
// NOLINTEND(bugprone-macro-parentheses)
