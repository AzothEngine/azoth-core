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

#include "analysis.hpp"
#include "microfmt.hpp"

#include <azoth/core/ascii.hpp>
#include <azoth/core/debug/assert.hpp>
#include <azoth/core/debug/__assert/platform.hpp>
#include <azoth/core/debug/__assert/stringification.hpp>
#include <azoth/core/debug/__assert/utilities.hpp>

#include <array>
#include <bit>
#include <bitset>
#include <charconv>
#include <cmath>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iomanip>
#include <ios>
#include <limits>
#include <map>
#include <mutex>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

namespace azo::debug::detail_assert
{
	namespace
	{
		[[nodiscard]] constexpr std::underlying_type_t<literal_format> operator&(literal_format a, literal_format b)
		{
			return std::to_underlying(a) & std::to_underlying(b);
		}

		struct literal_format_config
		{
			// std::mutex blocks only the failing OS thread.
			std::mutex mutex;
			literal_format_mode mode	= literal_format_mode::eInfer;
			literal_format fixed_format = literal_format::eDefaultFormat;
		};

		[[nodiscard]] literal_format_config & literal_format_config_storage()
		{
			static literal_format_config s_Configuration;

			return s_Configuration;
		}

		[[nodiscard]] literal_format & thread_literal_format_storage()
		{
			static thread_local literal_format t_Format = literal_format::eDefaultFormat;

			return t_Format;
		}

		[[nodiscard]] std::pair<literal_format_mode, literal_format> get_literal_format_config()
		{
			auto & configuration = literal_format_config_storage();
			std::unique_lock lock(configuration.mutex);

			return { configuration.mode, configuration.fixed_format };
		}
	} // namespace
} // namespace azo::debug::detail_assert

namespace azo::debug
{
	AZO_CORE_API void set_literal_format_mode(literal_format_mode mode)
	{
		auto & configuration = detail_assert::literal_format_config_storage();
		std::unique_lock lock(configuration.mutex);
		configuration.mode = mode;
	}

	AZO_CORE_API void set_fixed_literal_format(literal_format format)
	{
		auto & configuration = detail_assert::literal_format_config_storage();
		std::unique_lock lock(configuration.mutex);
		configuration.fixed_format					   = format;
		detail_assert::thread_literal_format_storage() = format;
		configuration.mode							   = literal_format_mode::eFixedVariations;
	}

} // namespace azo::debug

namespace azo::debug::detail_assert
{
	[[nodiscard]] AZO_CORE_API literal_format get_thread_current_literal_format()
	{
		return thread_literal_format_storage();
	}

	AZO_CORE_API void set_thread_current_literal_format(literal_format format)
	{
		thread_literal_format_storage() = format;
	}

	recursion_flag::recursion_canary::recursion_canary(bool & flag) AZO_NOEXCEPT : m_flagPtr(std::addressof(flag)) {}

	recursion_flag::recursion_canary::~recursion_canary()
	{
		*m_flagPtr = false;
	}

	recursion_flag::recursion_canary recursion_flag::set()
	{
		m_theFlag = true;

		return recursion_canary{ m_theFlag };
	}

	bool recursion_flag::test() const AZO_NOEXCEPT
	{
		return m_theFlag;
	}

	recursion_flag & stringify_recursion_flag(std::string_view typeName)
	{
		thread_local std::map<std::string, recursion_flag, std::less<>> t_Flags;
		if (const auto found = t_Flags.find(typeName); found != t_Flags.end())
		{
			return found->second;
		}

		return t_Flags.try_emplace(std::string(typeName)).first->second;
	}

	AZO_CORE_API literal_format set_literal_format(
		std::string_view leftExpression, std::string_view rightExpression, std::string_view op, bool integerCharacter)
	{
		auto previous			 = get_thread_current_literal_format();
		auto [mode, fixedFormat] = get_literal_format_config();
		if (mode == literal_format_mode::eInfer)
		{
			auto lformat = get_literal_format(leftExpression);
			auto rformat = get_literal_format(rightExpression);
			auto format	 = lformat | rformat;
			if (integerCharacter)
			{ // if one is a character and the other is not
				format = format | literal_format::eIntegerCharacter;
			}

			if (is_bitwise(op))
			{
				format = format | literal_format::eIntegerBinary;
			}

			set_thread_current_literal_format(format);
		}
		else if (mode == literal_format_mode::eNoVariations)
		{
			set_thread_current_literal_format(literal_format::eDefaultFormat);
		}
		else if (mode == literal_format_mode::eFixedVariations)
		{
			set_thread_current_literal_format(fixedFormat);
		}
		else
		{
			AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(false);
		}

		return previous;
	}

	AZO_CORE_API void restore_literal_format(literal_format format)
	{
		set_thread_current_literal_format(format);
	}

	constexpr auto NonDefaultIntegerFormats = literal_format::eIntegerHex | literal_format::eIntegerOctal | literal_format::eIntegerBinary
		//    | literal_format::eIntegerCharacter
		;

	constexpr auto NonDefaultFloatFormats = literal_format::eFloatHex;

	AZO_CORE_API bool has_multiple_formats()
	{
		auto format = get_thread_current_literal_format();

		return (format & NonDefaultIntegerFormats) != 0 || (format & NonDefaultFloatFormats) != 0;
	}

	namespace
	{
		std::string escape_string(const std::string_view str, char quote)
		{
			std::string escaped;
			escaped += quote;
			for (const char c : str)
			{
				if (c == '\\')
				{
					escaped += "\\\\";
				}
				else if (c == '\t')
				{
					escaped += "\\t";
				}
				else if (c == '\r')
				{
					escaped += "\\r";
				}
				else if (c == '\n')
				{
					escaped += "\\n";
				}
				else if (c == quote)
				{
					escaped += std::initializer_list<char>{ '\\', quote };
				}
				else if (c >= 32 && c <= 126)
				{
					escaped += c; // printable
				}
				else
				{
					const auto byte = static_cast<unsigned char>(c);
					escaped += "\\x";
					escaped += ascii::low_hex_digit(byte >> 4);
					escaped += ascii::low_hex_digit(byte);
				}
			}

			escaped += quote;

			return escaped;
		}
	} // namespace

	namespace stringification
	{
		std::string stringify_unknown(std::string_view typeName)
		{
			return microfmt::format("<instance of {}>", prettify_type(std::string(typeName)));
		}

		std::string stringify(std::string_view value)
		{
			return escape_string(value, '"');
		}

		std::string stringify(std::nullptr_t)
		{
			return "nullptr";
		}

		std::string stringify(char value)
		{
			if ((get_thread_current_literal_format() & literal_format::eIntegerCharacter) != 0)
			{
				return stringify(static_cast<int>(value));
			}

			return escape_string({ &value, 1 }, '\'');
		}

		std::string stringify(bool value)
		{
			return value ? "true" : "false";
		}

		namespace
		{
			template <typename T>
			requires(IsIntegralAndNotBool<T>)
			[[nodiscard]] std::string stringify_integral(T value, literal_format format)
			{
				std::ostringstream oss;
				switch (format)
				{
				case literal_format::eIntegerCharacter:
					if (cmp_greater_equal(value, std::numeric_limits<char>::min()) && cmp_less_equal(value, std::numeric_limits<char>::max()))
					{
						char c = static_cast<char>(value);
						return escape_string({ &c, 1 }, '\'');
					}

					return "<no char>";
				case literal_format::eIntegerHex:	 oss << std::showbase << std::hex; break;
				case literal_format::eIntegerOctal:	 oss << std::showbase << std::oct; break;
				case literal_format::eIntegerBinary: oss << "0b" << std::bitset<sizeof(value) * 8>(value); return std::move(oss).str();
				case literal_format::eDefaultFormat: break;
				default:							 AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(false, "unexpected literal format requested for printing");
				}

				oss << value;

				return std::move(oss).str();
			}

			template <typename T>
			requires(IsIntegralAndNotBool<T>)
			[[nodiscard]] std::string stringify_integral(T value)
			{
				auto currentFormat = get_thread_current_literal_format();
				std::string result = stringify_integral(value, literal_format::eDefaultFormat);
				if ((currentFormat & literal_format::eIntegerCharacter) != 0)
				{
					result = stringify_integral(value, literal_format::eIntegerCharacter) + ' ' + std::move(result);
				}

				if ((currentFormat & NonDefaultIntegerFormats) != 0)
				{
					for (auto format : { literal_format::eIntegerHex, literal_format::eIntegerOctal, literal_format::eIntegerBinary })
					{
						if ((currentFormat & format) != 0)
						{
							result += ' ';
							result += stringify_integral(value, format);
						}
					}
				}

				return result;
			}
		} // namespace

		std::string stringify(short value)
		{
			return stringify_integral(value);
		}

		std::string stringify(int value)
		{
			return stringify_integral(value);
		}

		std::string stringify(long value)
		{
			return stringify_integral(value);
		}

		std::string stringify(long long value)
		{
			return stringify_integral(value);
		}

		std::string stringify(unsigned short value)
		{
			return stringify_integral(value);
		}

		std::string stringify(unsigned int value)
		{
			return stringify_integral(value);
		}

		std::string stringify(unsigned long value)
		{
			return stringify_integral(value);
		}

		std::string stringify(unsigned long long value)
		{
			return stringify_integral(value);
		}

		namespace
		{
			template <std::floating_point T>
			[[nodiscard]] std::string stringify_floating_point(T value, literal_format format)
			{
				std::string s;
				if (format == literal_format::eFloatHex && std::isfinite(value))
				{
					// MSVC pads std::hexfloat to full precision. to_chars gives the shortest digits everywhere.
					std::array<char, 64> digits{};
					char * const end	   = std::to_chars(digits.data(), digits.data() + digits.size(), std::abs(value), std::chars_format::hex).ptr;
					s					   = std::string(std::signbit(value) ? "-0x" : "0x") + std::string(digits.data(), end);
				}
				else
				{
					std::ostringstream oss;
					oss << std::setprecision(std::numeric_limits<T>::max_digits10) << value;
					s = std::move(oss).str();
				}

				if (std::isfinite(value) && !s.contains('.'))
				{
					const auto exponent = s.find_first_of(format == literal_format::eFloatHex ? "pP" : "eE");
					s.insert(exponent == std::string::npos ? s.size() : exponent, ".0");
				}

				return s;
			}

			template <std::floating_point T>
			[[nodiscard]] std::string stringify_floating_point(T value)
			{
				auto currentFormat = get_thread_current_literal_format();
				std::string result = stringify_floating_point(value, literal_format::eDefaultFormat);
				if ((currentFormat & NonDefaultFloatFormats) != 0)
				{
					for (auto format : { literal_format::eFloatHex })
					{
						if ((currentFormat & format) != 0)
						{
							if (!result.empty())
							{
								result += ' ';
							}

							result += stringify_floating_point(value, format);
						}
					}
				}

				return result;
			}
		} // namespace

		std::string stringify(float value)
		{
			return stringify_floating_point(value);
		}

		std::string stringify(double value)
		{
			return stringify_floating_point(value);
		}

		std::string stringify(long double value)
		{
			return stringify_floating_point(value);
		}

		std::string stringify(std::byte value)
		{
			return stringify_integral(static_cast<unsigned>(std::to_underlying(value)));
		}

		std::string stringify(std::error_code ec)
		{
			return ec.category().name() + (':' + std::to_string(ec.value())) + ' ' + ec.message();
		}

		std::string stringify(std::error_condition ec)
		{
			return ec.category().name() + (':' + std::to_string(ec.value())) + ' ' + ec.message();
		}

		std::string stringify(std::strong_ordering value)
		{
			if (value == std::strong_ordering::less)
			{
				return "std::strong_ordering::less";
			}

			if (value == std::strong_ordering::equivalent)
			{
				return "std::strong_ordering::equivalent";
			}

			if (value == std::strong_ordering::equal)
			{
				return "std::strong_ordering::equal";
			}

			if (value == std::strong_ordering::greater)
			{
				return "std::strong_ordering::greater";
			}

			return "Unknown std::strong_ordering value";
		}

		std::string stringify(std::weak_ordering value)
		{
			if (value == std::weak_ordering::less)
			{
				return "std::weak_ordering::less";
			}

			if (value == std::weak_ordering::equivalent)
			{
				return "std::weak_ordering::equivalent";
			}

			if (value == std::weak_ordering::greater)
			{
				return "std::weak_ordering::greater";
			}

			return "Unknown std::weak_ordering value";
		}

		std::string stringify(std::partial_ordering value)
		{
			if (value == std::partial_ordering::less)
			{
				return "std::partial_ordering::less";
			}

			if (value == std::partial_ordering::equivalent)
			{
				return "std::partial_ordering::equivalent";
			}

			if (value == std::partial_ordering::greater)
			{
				return "std::partial_ordering::greater";
			}

			if (value == std::partial_ordering::unordered)
			{
				return "std::partial_ordering::unordered";
			}

			return "Unknown std::partial_ordering value";
		}

		std::string stringify_pointer_value(const void * value)
		{
			if (value == nullptr)
			{
				return "nullptr";
			}

			std::ostringstream oss;
			// MSVC omits the leading 0x in pointer output. The highlighter needs it.
			oss << std::showbase << std::hex << std::bit_cast<std::uintptr_t>(value);

			return std::move(oss).str();
		}

		std::string stringify_by_ostream(const void * ptr, void (*outputter)(std::ostream &, const void *))
		{
			std::ostringstream oss;
			outputter(oss, ptr);

			return std::move(oss).str();
		}

		std::string stringify_enum(std::string_view typeName, std::string_view underlyingValue)
		{
			return microfmt::format("enum {}: {}", prettify_type(std::string(typeName)), underlyingValue);
		}
	} // namespace stringification
} // namespace azo::debug::detail_assert
