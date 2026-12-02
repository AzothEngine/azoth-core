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

#ifndef MICROFMT_HPP
#define MICROFMT_HPP

#include <azoth/core/ascii.hpp>
#include <azoth/core/debug/__assert/platform.hpp>
#include <azoth/core/debug/__assert/stringification.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <variant>

// https://github.com/jeremy-rifkin/microfmt
// Format: {[align][width][:[fill][base]]}  # width: number or {}

namespace azo::debug
{

	namespace microfmt
	{
		namespace detail_microfmt
		{
			enum class alignment : std::uint8_t
			{
				eLeft,
				eRight,
			};

			struct format_options
			{
				alignment align		 = alignment::eLeft;
				char fill			 = ' ';
				std::ptrdiff_t width = 0;
				char base			 = 'd';
			};

			template <typename S>
			requires std::convertible_to<const S &, std::string_view>
			[[nodiscard]] constexpr std::string_view text_view(const S & text)
			{
				if constexpr (std::is_pointer_v<S>)
				{
					if (text == nullptr)
					{
						return "(nullptr)";
					}
				}

				return azo::debug::detail_assert::stringification::string_view_from_string_like(text);
			}

			template <typename OutputIt>
			OutputIt do_write(OutputIt out, std::string_view text, const format_options & options)
			{
				std::ptrdiff_t padding = 0;
				if (std::cmp_greater(options.width, text.size()))
				{
					padding = options.width - static_cast<std::ptrdiff_t>(text.size());
				}

				const auto fill = std::views::repeat(options.fill, padding);
				if (options.align == alignment::eRight)
				{
					out = std::ranges::copy(fill, out).out;
				}

				out = std::ranges::copy(text, out).out;
				if (options.align == alignment::eLeft)
				{
					out = std::ranges::copy(fill, out).out;
				}

				return out;
			}

			[[nodiscard]] inline std::string to_string(std::uint64_t number, const format_options & options)
			{
				int radix = 10;
				switch (options.base)
				{
				case 'H':
				case 'h': radix = 16; break;
				case 'o': radix = 8; break;
				case 'b': radix = 2; break;
				default:  break;
				}

				std::array<char, std::numeric_limits<std::uint64_t>::digits> digits{};
				const std::span buffer{ digits };
				const auto conversion = std::to_chars(buffer.data(), buffer.last(0).data(), number, radix);
				std::string formatted(buffer.data(), conversion.ptr);
				if (options.base == 'H')
				{
					std::ranges::transform(formatted,
						formatted.begin(),
						[](unsigned char digit)
						{
							return static_cast<char>(std::toupper(digit));
						});
				}

				return formatted;
			}

			class format_value
			{
				using value_storage = std::variant<char, std::int64_t, std::uint64_t, std::string_view>;
				value_storage m_value;

			public:
				explicit format_value(char character) : m_value(character) {}

				template <std::integral I>
				requires(!std::same_as<I, char>)
				explicit format_value(I number)
					: m_value(
						  [number]
						  {
							  if constexpr (std::is_signed_v<I>)
							  {
								  return value_storage{ static_cast<std::int64_t>(number) };
							  }
							  else
							  {
								  return value_storage{ static_cast<std::uint64_t>(number) };
							  }
						  }())
				{
				}

				template <typename S>
				requires std::convertible_to<const S &, std::string_view>
				explicit format_value(const S & text) : m_value(text_view(text))
				{
				}

				explicit format_value(std::nullptr_t) : m_value(std::string_view{ "(nullptr)" }) {}

				[[nodiscard]] std::optional<std::ptrdiff_t> unwrap_width() const
				{
					return std::visit(
						[](const auto & argument) -> std::optional<std::ptrdiff_t>
						{
							using t = std::remove_cvref_t<decltype(argument)>;
							if constexpr (std::integral<t> && !std::same_as<t, char>)
							{
								if (std::cmp_less(argument, 0))
								{
									return 0;
								}

								if (!std::in_range<std::ptrdiff_t>(argument))
								{
									return std::nullopt;
								}

								return static_cast<std::ptrdiff_t>(argument);
							}
							else
							{
								return 0;
							}
						},
						m_value);
				}

				template <typename OutputIt>
				[[nodiscard]] OutputIt write(OutputIt out, const format_options & options) const
				{
					return std::visit(
						[out, &options](const auto & argument)
						{
							using t = std::remove_cvref_t<decltype(argument)>;
							if constexpr (std::same_as<t, char>)
							{
								return do_write(out, std::string_view{ std::addressof(argument), 1 }, options);
							}
							else if constexpr (std::same_as<t, std::string_view>)
							{
								return do_write(out, argument, options);
							}
							else
							{
								auto magnitude = static_cast<std::uint64_t>(argument);
								std::string formatted;
								if constexpr (std::signed_integral<t>)
								{
									if (argument < 0)
									{
										formatted += '-';
										magnitude = std::uint64_t{ 0 } - magnitude;
									}
								}

								formatted += to_string(magnitude, options);
								return do_write(out, formatted, options);
							}
						},
						m_value);
				}
			};

			struct replacement_field
			{
				format_options options;
				bool dynamic_width = false;
			};

			inline bool parse_width(std::string_view & specifier, replacement_field & field)
			{
				if (specifier.starts_with("{}"))
				{
					field.dynamic_width = true;
					specifier.remove_prefix(2);
					return true;
				}

				const std::string_view::const_iterator widthEnd = std::ranges::find_if_not(specifier, ascii::is_digit);
				const auto length								= static_cast<std::size_t>(std::ranges::distance(specifier.begin(), widthEnd));
				if (length == 0)
				{
					return true;
				}

				const std::span digits{ specifier.substr(0, length) };
				const auto conversion = std::from_chars(digits.data(), digits.last(0).data(), field.options.width);
				if (conversion.ec != std::errc{})
				{
					return false;
				}

				specifier.remove_prefix(length);

				return true;
			}

			inline bool parse_fill_and_base(std::string_view specifier, format_options & options)
			{
				if (specifier.empty())
				{
					return true;
				}

				if (specifier.front() != ':')
				{
					return false;
				}

				specifier.remove_prefix(1);
				switch (specifier.size())
				{
				case 0: return true;
				case 1:
					if (std::string_view{ "dhHob" }.contains(specifier.front()))
					{
						options.base = specifier.front();
					}
					else
					{
						options.fill = specifier.front();
					}

					return true;
				case 2:
					options.fill = specifier.front();
					options.base = specifier.back();
					return true;
				default: return false;
				}
			}

			[[nodiscard]] inline std::optional<replacement_field> parse_field(std::string_view specifier)
			{
				replacement_field field;
				if (specifier.starts_with('<') || specifier.starts_with('>'))
				{
					field.options.align = specifier.front() == '<' ? alignment::eLeft : alignment::eRight;
					specifier.remove_prefix(1);
				}

				if (!parse_width(specifier, field) || !parse_fill_and_base(specifier, field.options))
				{
					return std::nullopt;
				}

				return field;
			}

			[[nodiscard]] inline std::size_t field_length(std::string_view fmt)
			{
				std::size_t depth  = 0;
				std::size_t length = 0;
				bool fillAndBase   = false;
				for (const char character : fmt)
				{
					++length;

					if (character == ':')
					{
						fillAndBase = true;
					}

					if (character == '{' && !fillAndBase)
					{
						++depth;
					}
					else if (character == '}' && --depth == 0)
					{
						return length;
					}
				}

				return std::string_view::npos;
			}

			template <typename OutputIt>
			bool write_field(OutputIt & out, replacement_field field, std::span<const format_value> & arguments)
			{
				auto remaining = arguments;
				if (field.dynamic_width && !remaining.empty())
				{
					const auto width = remaining.front().unwrap_width();
					if (!width)
					{
						return false;
					}

					field.options.width = *width;
					remaining			= remaining.subspan(1);
				}

				if (!remaining.empty())
				{
					out		  = remaining.front().write(out, field.options);
					remaining = remaining.subspan(1);
				}

				arguments = remaining;

				return true;
			}

			template <typename OutputIt>
			OutputIt format(OutputIt out, std::string_view fmt, std::span<const format_value> arguments)
			{
				while (!fmt.empty())
				{
					const char character = fmt.front();
					if (fmt.size() > 1 && (character == '{' || character == '}') && fmt.substr(1).front() == character)
					{
						out = std::ranges::copy(std::string_view{ std::addressof(character), 1 }, out).out;
						fmt.remove_prefix(2);
						continue;
					}

					if (character != '{')
					{
						out = std::ranges::copy(fmt.substr(0, 1), out).out;
						fmt.remove_prefix(1);
						continue;
					}

					const auto length = field_length(fmt);
					if (length == std::string_view::npos)
					{
						return std::ranges::copy(fmt, out).out;
					}

					const auto rawField = fmt.substr(0, length);
					const auto field	= parse_field(rawField.substr(1, length - 2));
					if (!field || !write_field(out, *field, arguments))
					{
						out = std::ranges::copy(rawField, out).out;
					}

					fmt.remove_prefix(length);
				}

				return out;
			}

			template <typename OutputIt>
			OutputIt format(OutputIt out, std::string_view fmt, const std::initializer_list<format_value> & arguments)
			{
				return format(out, fmt, std::span<const format_value>{ arguments.begin(), arguments.size() });
			}
		} // namespace detail_microfmt

		template <typename S, typename... Args>
		requires std::convertible_to<const S &, std::string_view>
		[[nodiscard]] std::string format(const S & fmt, const Args &... args)
		{
			std::string formatted;
			const std::array<detail_microfmt::format_value, sizeof...(Args)> arguments{ detail_microfmt::format_value{ args }... };
			detail_microfmt::format(
				std::back_inserter(formatted), detail_microfmt::text_view(fmt), std::span<const detail_microfmt::format_value>{ arguments });

			return formatted;
		}

		template <typename S, typename... Args>
		requires std::convertible_to<const S &, std::string_view>
		void print(const S & fmt, const Args &... args)
		{
			const std::array<detail_microfmt::format_value, sizeof...(Args)> arguments{ detail_microfmt::format_value{ args }... };
			detail_microfmt::format(
				std::ostream_iterator<char>{ std::cout }, detail_microfmt::text_view(fmt), std::span<const detail_microfmt::format_value>{ arguments });
		}

		template <typename S, typename... Args>
		requires std::convertible_to<const S &, std::string_view>
		void print(std::ostream & ostream, const S & fmt, const Args &... args)
		{
			const std::array<detail_microfmt::format_value, sizeof...(Args)> arguments{ detail_microfmt::format_value{ args }... };
			detail_microfmt::format(
				std::ostream_iterator<char>{ ostream }, detail_microfmt::text_view(fmt), std::span<const detail_microfmt::format_value>{ arguments });
		}

		template <typename S, typename... Args>
		requires std::convertible_to<const S &, std::string_view>
		void print(std::FILE * stream, const S & fmt, const Args &... args)
		{
			const auto formatted = format(fmt, args...);
			std::fwrite(formatted.data(), 1, formatted.size(), stream);
		}
	} // namespace microfmt

} // namespace azo::debug

#endif
