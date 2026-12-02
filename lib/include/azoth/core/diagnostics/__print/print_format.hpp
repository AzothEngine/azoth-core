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

#include "azoth/core/ascii.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <array>
#include <climits>
#include <cstddef>
#include <cstdlib>
#include <span>
#include <string_view>
#include <type_traits>

namespace azo::detail_print
{
	enum class print_kind
	{
		eSigned,
		eUnsigned,
		eFloat,
		eChar,
		eBool,
		eString,
		ePointer,
		eUnsupported
	};

	template <typename T>
	[[nodiscard]] constexpr print_kind print_kind_of() AZO_NOEXCEPT
	{
		using type = std::remove_cvref_t<T>;
		if constexpr (std::is_same_v<type, char>)
		{
			return print_kind::eChar;
		}
		else if constexpr (std::is_same_v<type, bool>)
		{
			return print_kind::eBool;
		}
		else if constexpr (std::is_same_v<type, wchar_t> || std::is_same_v<type, char8_t> || std::is_same_v<type, char16_t> || std::is_same_v<type, char32_t>)
		{
			return print_kind::eUnsupported;
		}
		else if constexpr (std::is_integral_v<type>)
		{
			if constexpr (sizeof(type) > sizeof(unsigned long long))
			{
				return print_kind::eUnsupported;
			}

			return std::is_signed_v<type> ? print_kind::eSigned : print_kind::eUnsigned;
		}
		else if constexpr (std::is_same_v<type, float> || std::is_same_v<type, double> || std::is_same_v<type, long double>)
		{
			return print_kind::eFloat;
		}
		else if constexpr (std::is_null_pointer_v<type> || (std::is_pointer_v<type> && std::is_void_v<std::remove_pointer_t<type>>))
		{
			return print_kind::ePointer;
		}
		else if constexpr (std::is_convertible_v<std::add_lvalue_reference_t<T>, std::string_view>)
		{
			return print_kind::eString;
		}
		else
		{
			return print_kind::eUnsupported;
		}
	}

	struct print_spec
	{
		char type		  = 0;
		char sign		  = 0;
		char align		  = 0;
		char fill		  = ' ';
		bool alternate	  = false;
		bool zero		  = false;
		int width		  = 0;
		int precision	  = -1;
		int width_arg	  = -1;
		int precision_arg = -1;
	};

	[[nodiscard]] constexpr bool valid_print_spec(print_kind kind, const print_spec & spec) AZO_NOEXCEPT
	{
		const char type			= spec.type;
		const bool precision	= spec.precision >= 0 || spec.precision_arg >= 0;
		const bool numericFlags = spec.sign || spec.alternate || spec.zero;
		const bool integer		= std::string_view("dbBoxX").find(type) != std::string_view::npos;
		switch (kind)
		{
		case print_kind::eSigned:
		case print_kind::eUnsigned: return !precision && (!type || integer || (type == 'c' && !numericFlags));
		case print_kind::eChar:		return !precision && (integer || ((!type || type == 'c') && !numericFlags));
		case print_kind::eBool:		return !precision && (integer || ((!type || type == 's') && !numericFlags));
		case print_kind::eFloat:	return !type || std::string_view("aAeEfFgG").find(type) != std::string_view::npos;
		case print_kind::eString:	return (!type || type == 's') && !numericFlags;
		case print_kind::ePointer:	return (!type || type == 'p' || type == 'P') && !precision && !spec.sign && !spec.alternate;
		default:					return false;
		}
	}

	struct print_format_parser
	{
		std::string_view text;
		std::span<const print_kind> kinds;
		int next = 0;

		constexpr bool take(char value)
		{
			if (!text.starts_with(value))
			{
				return false;
			}

			text.remove_prefix(1);

			return true;
		}

		static constexpr bool alignment(char value)
		{
			return value == '<' || value == '>' || value == '^';
		}

		constexpr bool number(int & result)
		{
			if (text.empty() || !ascii::is_digit(text.front()))
			{
				return false;
			}

			result = 0;

			if (take('0'))
			{
				return true;
			}

			do
			{
				const int n = text.front() - '0';
				if (result > (INT_MAX - n) / 10)
				{
					return false;
				}

				result = result * 10 + n;
				text.remove_prefix(1);
			} while (!text.empty() && ascii::is_digit(text.front()));

			return true;
		}

		constexpr bool argument(int & index)
		{
			if (!text.empty() && ascii::is_digit(text.front()))
			{
				if (next > 0 || !number(index))
				{
					return false;
				}

				next = -1;
			}
			else
			{
				if (next < 0 || next == INT_MAX)
				{
					return false;
				}

				index = next++;
			}

			return static_cast<std::size_t>(index) < kinds.size();
		}

		constexpr bool dimension(int & value, int & index)
		{
			if (!take('{'))
			{
				return number(value);
			}

			if (!argument(index) || !take('}'))
			{
				return false;
			}

			const print_kind kind = kinds[static_cast<std::size_t>(index)];

			return kind == print_kind::eSigned || kind == print_kind::eUnsigned;
		}

		constexpr bool specifier(print_spec & spec)
		{
			if (text.size() >= 2 && text.front() != '{' && text.front() != '}' && alignment(text[1]))
			{
				spec.fill = text.front();
				text.remove_prefix(1);
			}

			if (!text.empty() && alignment(text.front()))
			{
				spec.align = text.front();
				text.remove_prefix(1);
			}

			if (!text.empty() && (text.front() == '+' || text.front() == '-' || text.front() == ' '))
			{
				spec.sign = text.front();
				text.remove_prefix(1);
			}

			spec.alternate = take('#');
			spec.zero	   = take('0');
			if (!text.empty() && (ascii::is_digit(text.front()) || text.front() == '{'))
			{
				if (text.front() == '0' || !dimension(spec.width, spec.width_arg))
				{
					return false;
				}
			}

			if (take('.') && !dimension(spec.precision, spec.precision_arg))
			{
				return false;
			}

			if (!text.empty() && text.front() != '}')
			{
				spec.type = text.front();
				text.remove_prefix(1);

				if (spec.type == '\0')
				{
					return false;
				}
			}

			return true;
		}
	};

	constexpr bool walk_print_format(std::string_view format, std::span<const print_kind> kinds, auto && literal, auto && field)
	{
		print_format_parser parser{ format, kinds };
		auto & text = parser.text;
		while (!text.empty())
		{
			const auto end = text.find_first_of("{}");
			if (end == std::string_view::npos)
			{
				literal(text);
				break;
			}

			const char brace = text[end];
			if (end + 1 < text.size() && text[end + 1] == brace)
			{
				literal(text.substr(0, end + 1));
				text.remove_prefix(end + 2);
				continue;
			}

			if (brace == '}')
			{
				return false;
			}

			if (end != 0)
			{
				literal(text.substr(0, end));
			}

			text.remove_prefix(end + 1);
			int index;
			print_spec spec;
			if (!parser.argument(index) || (parser.take(':') && !parser.specifier(spec)) || !parser.take('}'))
			{
				return false;
			}

			const auto position = static_cast<std::size_t>(index);
			if (!valid_print_spec(kinds[position], spec))
			{
				return false;
			}

			field(position, spec);
		}

		return true;
	}

	template <typename... Args>
	class basic_print_format_string
	{
		std::string_view m_format;

	public:
		template <typename S>
		requires (!std::is_array_v<S> && std::is_convertible_v<const S &, std::string_view>)
		consteval basic_print_format_string(const S & format) : m_format(format)
		{
			constexpr std::array<print_kind, sizeof...(Args)> kinds{ print_kind_of<Args>()... };
			static_assert(((print_kind_of<Args>() != print_kind::eUnsupported) && ...), "unsupported print argument type");
			if (!walk_print_format(m_format, kinds, [](std::string_view) {}, [](std::size_t, print_spec) {}))
			{
				std::abort();
			}
		}

		template <std::size_t Size>
		consteval basic_print_format_string(const char (&format)[Size])
			: basic_print_format_string(std::string_view(format, Size - (format[Size - 1] == '\0' ? 1 : 0)))
		{
		}

		[[nodiscard]] constexpr std::string_view get() const AZO_NOEXCEPT
		{
			return m_format;
		}
	};
} // namespace azo::detail

namespace azo
{
	template <typename... Args>
	using print_format_string = detail_print::basic_print_format_string<std::type_identity_t<Args>...>;
} // namespace azo
