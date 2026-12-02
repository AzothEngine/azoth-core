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

#include "azoth/core/diagnostics/__print/print_format.hpp"

#include <array>
#include <cerrno>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string_view>
#include <type_traits>

namespace azo::detail_print
{
	template <class Sink, class Write>
	void write_print_aligned(Sink & sink, const print_spec & spec, std::size_t size, char defaultAlign, Write write)
	{
		const auto width = static_cast<std::size_t>(spec.width);
		if (width <= size)
		{
			write();
			return;
		}

		const auto padding = width - size;
		const char align   = spec.align ? spec.align : defaultAlign;
		const auto before  = align == '<' ? 0 : align == '^' ? padding / 2 : padding;
		sink.repeat(spec.fill, before);
		write();
		sink.repeat(spec.fill, padding - before);
	}

	template <class Sink>
	void write_print_text(Sink & sink, const print_spec & spec, std::string_view text)
	{
		if (spec.precision >= 0)
		{
			text = text.substr(0, static_cast<std::size_t>(spec.precision));
		}

		write_print_aligned(sink,
			spec,
			text.size(),
			'<',
			[&]
			{
				if (text.empty())
				{
					return;
				}

				if (text.size() >= INT_MAX || text.find('\0') != std::string_view::npos)
				{
					sink.bytes(text);
				}
				else
				{
					sink.conversion("%.*s", static_cast<int>(text.size()), text.data());
				}
			});
	}

	template <class Sink, class Number>
	void write_print_native(Sink & sink, const print_spec & spec, char type, Number value)
	{
		constexpr std::string_view conversions = std::is_floating_point_v<Number> ? "aAeEfFgG" : std::is_signed_v<Number> ? "d" : "uoxX";
		const auto conversion = conversions.find(type);
		if (conversion == std::string_view::npos)
		{
			sink.fail(EINVAL);
			return;
		}

		const bool customPadding = spec.width > 0 && (spec.align == '^' || spec.fill != ' ');
		std::array<char, 12> format{};
		char * next = format.data();
		*next++		= '%';
		if (spec.align == '<' && !customPadding)
		{
			*next++ = '-';
		}

		if (spec.sign == '+' || spec.sign == ' ')
		{
			*next++ = spec.sign;
		}

		if (spec.alternate && type != 'd' && type != 'u')
		{
			*next++ = '#';
		}

		if (spec.zero && !spec.align)
		{
			*next++ = '0';
		}

		*next++ = '*';
		if constexpr (std::is_floating_point_v<Number>)
		{
			*next++ = '.';
			*next++ = '*';
			if constexpr (std::is_same_v<Number, long double>)
			{
				*next++ = 'L';
			}
		}
		else
		{
			*next++ = 'j';
		}

		*next = conversions[conversion];

		const auto convert = [&](auto... args)
		{
			if (!customPadding)
			{
				sink.conversion(format.data(), spec.width, args...);
				return;
			}

			const int size = std::snprintf(nullptr, 0, format.data(), 0, args...);
			if (size < 0)
			{
				sink.fail(errno ? errno : EIO);
				return;
			}

			write_print_aligned(sink,
				spec,
				static_cast<std::size_t>(size),
				'>',
				[&]
				{
					sink.conversion(format.data(), 0, args...);
				});
		};

		if constexpr (std::is_floating_point_v<Number>)
		{
			convert(spec.precision, value);
		}
		else
		{
			convert(value);
		}
	}

	template <std::size_t Size>
	constexpr std::string_view expand_print_octal(std::array<char, Size> & storage, std::size_t digits)
	{
		constexpr std::array<std::string_view, 8> groups{ "000", "001", "010", "011", "100", "101", "110", "111" };
		for (std::size_t i = digits; i != 0; --i)
		{
			const auto index = static_cast<std::size_t>(storage[i - 1] - '0');
			groups[index].copy(storage.data() + (i - 1) * 3, 3);
		}

		std::string_view bits(storage.data(), digits * 3);
		while (bits.size() > 1 && bits.front() == '0')
		{
			bits.remove_prefix(1);
		}

		return bits;
	}

	template <class Sink>
	void write_print_magnitude(Sink & sink, const print_spec & spec, char type, std::uintmax_t magnitude, bool negative)
	{
		const bool binary = type == 'b' || type == 'B';
		const bool hex = type == 'x' || type == 'X';
		const bool nonzero = magnitude != 0;
		constexpr std::size_t maxOctalDigits = (sizeof(magnitude) * CHAR_BIT + 2) / 3;
		std::array<char, maxOctalDigits * 3> storage{};
		const char * format = binary || type == 'o' ? "%jo" : type == 'x' ? "%jx" : type == 'X' ? "%jX" : "%ju";
		const int written = std::snprintf(storage.data(), storage.size(), format, magnitude);
		if (written < 0)
		{
			sink.fail(errno ? errno : EIO);
			return;
		}

		const auto digits = static_cast<std::size_t>(written);
		const auto number = binary ? expand_print_octal(storage, digits) : std::string_view(storage.data(), digits);

		std::array<char, 3> prefix;
		std::size_t length = 0;
		if (negative)
		{
			prefix[length++] = '-';
		}
		else if (spec.sign == '+' || spec.sign == ' ')
		{
			prefix[length++] = spec.sign;
		}

		if (spec.alternate && (binary || hex || (type == 'o' && nonzero)))
		{
			prefix[length++] = '0';
			if (binary || hex)
			{
				prefix[length++] = type;
			}
		}

		const auto size = number.size() + length;
		if (spec.zero && !spec.align && static_cast<std::size_t>(spec.width) > size)
		{
			sink.bytes({ prefix.data(), length });
			sink.repeat('0', static_cast<std::size_t>(spec.width) - size);
			sink.bytes(number);
			return;
		}

		write_print_aligned(sink,
			spec,
			size,
			'>',
			[&]
			{
				sink.bytes({ prefix.data(), length });
				sink.bytes(number);
			});
	}

	template <class Sink, class Integer>
	void write_print_integer(Sink & sink, const print_spec & spec, Integer value)
	{
		const char type = spec.type ? spec.type : 'd';
		if (type == 'c')
		{
			if constexpr (std::is_signed_v<Integer>)
			{
				if (value < CHAR_MIN || value > CHAR_MAX)
				{
					sink.fail(EINVAL);
					return;
				}
			}
			else if (value > static_cast<unsigned>(CHAR_MAX))
			{
				sink.fail(EINVAL);
				return;
			}

			write_print_aligned(sink,
				spec,
				1,
				'>',
				[&]
				{
					sink.conversion("%c", static_cast<int>(value));
				});

			return;
		}

		if constexpr (std::is_signed_v<Integer>)
		{
			if (type == 'd')
			{
				write_print_native(sink, spec, 'd', static_cast<std::intmax_t>(value));
				return;
			}
		}

		const bool negative	   = std::is_signed_v<Integer> && value < 0;
		const auto bits		   = static_cast<std::uintmax_t>(value);
		const bool needsPrefix = (spec.sign == '+' || spec.sign == ' ') || (spec.alternate && !bits && (type == 'x' || type == 'X'));
		if (type == 'b' || type == 'B' || negative || needsPrefix)
		{
			write_print_magnitude(sink, spec, type, negative ? std::uintmax_t{ 0 } - bits : bits, negative);
		}
		else
		{
			write_print_native(sink, spec, type == 'd' ? 'u' : type, bits);
		}
	}

	template <class Sink, class T>
	void write_print_value(Sink & sink, const print_spec & spec, T && value)
	{
		constexpr auto kind = print_kind_of<T>();
		using value_type	= std::remove_cvref_t<T>;
		if constexpr (kind == print_kind::eString)
		{
			if constexpr (std::is_pointer_v<value_type>)
			{
				if (value == nullptr)
				{
					sink.fail(EINVAL);
					return;
				}
			}

			if constexpr (std::is_bounded_array_v<value_type>)
			{
				constexpr auto extent  = std::extent_v<value_type>;
				const char * const end = std::char_traits<char>::find(value, extent, '\0');
				write_print_text(sink, spec, { value, end ? static_cast<std::size_t>(end - value) : extent });
			}
			else
			{
				write_print_text(sink, spec, static_cast<std::string_view>(value));
			}
		}
		else if constexpr (kind == print_kind::eChar)
		{
			const auto character = static_cast<unsigned char>(value);
			if (spec.type == 0 || spec.type == 'c')
			{
				const auto write = [&] { sink.conversion("%c", static_cast<int>(character)); };
				write_print_aligned(sink, spec, 1, '<', write);
			}
			else
			{
				write_print_integer(sink, spec, character);
			}
		}
		else if constexpr (kind == print_kind::eBool)
		{
			if (spec.type == 0 || spec.type == 's')
			{
				write_print_text(sink, spec, value ? "true" : "false");
			}
			else
			{
				write_print_integer(sink, spec, static_cast<unsigned>(value));
			}
		}
		else if constexpr (kind == print_kind::eFloat)
		{
			write_print_native(sink, spec, spec.type ? spec.type : 'g', value);
		}
		else if constexpr (kind == print_kind::eSigned || kind == print_kind::eUnsigned)
		{
			write_print_integer(sink, spec, value);
		}
		else if constexpr (kind == print_kind::ePointer)
		{
			std::uintptr_t address = 0;
			if constexpr (!std::is_null_pointer_v<value_type>)
			{
				address = reinterpret_cast<std::uintptr_t>(value);
			}

			print_spec pointerSpec = spec;
			pointerSpec.alternate  = true;
			pointerSpec.type	   = spec.type == 'P' ? 'X' : 'x';
			write_print_integer(sink, pointerSpec, address);
		}
		else
		{
			sink.fail(EINVAL);
		}
	}
} // namespace azo::detail
