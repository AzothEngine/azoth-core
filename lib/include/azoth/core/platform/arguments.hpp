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

#include "azoth/base/config/platform.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <compare>
#include <filesystem>
#include <format>
#include <memory>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace azo
{
	class argument;

	namespace detail_platform
	{
		struct argument_builder;

		// Initializes the argument list once from argv on POSIX or GetCommandLineW on Windows.
		AZO_CORE_API void store_arguments(int argc, char ** argv);
	} // namespace detail_platform

	/**
	 * \brief Stores native argument bytes on POSIX or UTF-16 code units on Windows.
	 */
	class AZO_CORE_API argument
	{
	public:
#if AZOTH_OS_WINDOWS
		using value_type = wchar_t;
#else
		using value_type = char;
#endif
		using string_type	   = std::basic_string<value_type>;
		using string_view_type = std::basic_string_view<value_type>;

		argument() = default;

		[[nodiscard]] string_view_type native() const AZO_NOEXCEPT;

		[[nodiscard]] string_type native_string() const;

		[[nodiscard]] const value_type * c_str() const AZO_NOEXCEPT;

		[[nodiscard]] explicit operator string_view_type() const AZO_NOEXCEPT;

		[[nodiscard]] explicit operator string_type() const;

		/**
		 * \brief Transcodes to the requested encoding.
		 */
		template <class EcharT, class Traits = std::char_traits<EcharT>, class Allocator = std::allocator<EcharT>>
		[[nodiscard]] std::basic_string<EcharT, Traits, Allocator> string(const Allocator & allocator = Allocator()) const;

		[[nodiscard]] std::string string() const;
		[[nodiscard]] std::wstring wstring() const;
		[[nodiscard]] std::u8string u8string() const;
		[[nodiscard]] std::u16string u16string() const;
		[[nodiscard]] std::u32string u32string() const;

		[[nodiscard]] std::filesystem::path path() const;

		template <class charT, class CharTraits>
		friend std::basic_ostream<charT, CharTraits> & operator<<(std::basic_ostream<charT, CharTraits> & os, const argument & a)
		{
			return os << a.string<charT, CharTraits>();
		}

	private:
		explicit argument(string_type value) AZO_NOEXCEPT;

		friend struct detail_platform::argument_builder;

		string_type m_value;
	};

	[[nodiscard]] AZO_CORE_API bool operator==(const argument & lhs, const argument & rhs) AZO_NOEXCEPT;

	[[nodiscard]] AZO_CORE_API std::strong_ordering operator<=>(const argument & lhs, const argument & rhs) AZO_NOEXCEPT;

	/**
	 * \brief Initialize this possibly empty, process-lifetime view before crash handlers run because lazy initialization can allocate and terminate on failure.
	 */
	[[nodiscard]] AZO_CORE_API std::span<const argument> arguments() AZO_NOEXCEPT; // Index zero is the program name when present.

	template <class EcharT, class Traits, class Allocator>
	std::basic_string<EcharT, Traits, Allocator> argument::string(const Allocator & allocator) const
	{
		if constexpr (std::is_same_v<EcharT, char>)
		{
			const std::string s = string();
			return { s.begin(), s.end(), allocator };
		}
		else if constexpr (std::is_same_v<EcharT, wchar_t>)
		{
			const std::wstring s = wstring();
			return { s.begin(), s.end(), allocator };
		}
		else if constexpr (std::is_same_v<EcharT, char8_t>)
		{
			const std::u8string s = u8string();
			return { s.begin(), s.end(), allocator };
		}
		else if constexpr (std::is_same_v<EcharT, char16_t>)
		{
			const std::u16string s = u16string();
			return { s.begin(), s.end(), allocator };
		}
		else if constexpr (std::is_same_v<EcharT, char32_t>)
		{
			const std::u32string s = u32string();
			return { s.begin(), s.end(), allocator };
		}
		else
		{
			static_assert(sizeof(EcharT) == 0, "Argument::string: unsupported character type");
		}

		std::unreachable();
	}
} // namespace azo

template <class charT>
struct std::formatter<azo::argument, charT> : std::formatter<std::basic_string_view<charT>, charT>
{
	template <class FormatContext>
	FormatContext::iterator format(const azo::argument & arg, FormatContext & ctx) const
	{
		const std::basic_string<charT> text = arg.string<charT>();

		return std::formatter<std::basic_string_view<charT>, charT>::format(text, ctx);
	}
};
