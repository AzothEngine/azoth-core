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

#include "tokenizer.hpp"

#include "utils.hpp"

#include <azoth/core/ascii.hpp>
#include <azoth/core/debug/__assert/platform.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <string_view>
#include <vector>

namespace azo::debug::detail_assert
{
	namespace
	{
		// http://eel.is/c++draft/lex.name#nt:identifier
		bool is_identifier_start(char c)
		{
			return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '$' || c == '_';
		}

		bool is_identifier_continue(char c)
		{
			return std::isdigit(static_cast<unsigned char>(c)) != 0 || is_identifier_start(c);
		}

		bool is_octal_digit(char c)
		{
			// codegen is ok https://godbolt.org/z/sEnGPszao
			return std::string_view{ "01234567" }.contains(c);
		}

		bool is_simple_escape_char(char c)
		{
			// codegen is ok https://godbolt.org/z/sEnGPszao
			return std::string_view{ "'\"?\\abfnrtv" }.contains(c);
		}

		// http://eel.is/c++draft/lex.operators#nt:operator-or-punctuator

		constexpr std::array PunctuatorsAndOperators = [] constexpr
		{
			std::array arr = std::to_array<std::string_view>({
				"{",
				"}",
				"[",
				"]",
				"(",
				")",
				"<:",
				":>",
				"<%",
				"%>",
				";",
				":",
				"...",
				"?",
				"::",
				".",
				".*",
				"->",
				"->*",
				"~",
				"!",
				"+",
				"-",
				"*",
				"/",
				"%",
				"^",
				"&",
				"|",
				"=",
				"+=",
				"-=",
				"*=",
				"/=",
				"%=",
				"^=",
				"&=",
				"|=",
				"==",
				"!=",
				"<",
				">",
				"<=",
				">=",
				"<=>",
				"&&",
				"||",
				"<<",
				">>",
				"<<=",
				">>=",
				"++",
				"--",
				",",
				// "and",      "or",       "xor",      "not",      "bitand",   "bitor",    "compl",
				// "and_eq",   "or_eq",    "xor_eq",   "not_eq",
			});
			std::ranges::sort(arr, std::greater{}, &std::string_view::size);
			return arr;
		}();

		constexpr std::array AlternativeOperators = [] constexpr
		{
			std::array arr = std::to_array<std::string_view>({
				"and",
				"or",
				"xor",
				"not",
				"bitand",
				"bitor",
				"compl",
				"and_eq",
				"or_eq",
				"xor_eq",
				"not_eq",
			});
			std::ranges::sort(arr, std::greater{}, &std::string_view::size);
			return arr;
		}();

		// http://eel.is/c++draft/lex.key#nt:keyword
		constexpr std::array Keywords = []
		{
			std::array words = std::to_array<std::string_view>({
				"alignas",
				"constinit",
				// "false",
				"public",
				// "true",
				"alignof",
				"const_cast",
				"float",
				"register",
				"try",
				"asm",
				"continue",
				"for",
				"reinterpret_cast",
				"typedef",
				"auto",
				"co_await",
				"friend",
				"requires",
				"typeid",
				"bool",
				"co_return",
				"goto",
				"return",
				"typename",
				"break",
				"co_yield",
				"if",
				"short",
				"union",
				"case",
				"decltype",
				"inline",
				"signed",
				"unsigned",
				"catch",
				"default",
				"int",
				"sizeof",
				"using",
				"char",
				"delete",
				"long",
				"static",
				"virtual",
				"char8_t",
				"do",
				"mutable",
				"static_assert",
				"void",
				"char16_t",
				"double",
				"namespace",
				"static_cast",
				"volatile",
				"char32_t",
				"dynamic_cast",
				"new",
				"struct",
				"wchar_t",
				"class",
				"else",
				"noexcept",
				"switch",
				"while",
				"concept",
				"enum",
				// "nullptr",
				"template",
				"const",
				"explicit",
				"operator",
				"this",
				"consteval",
				"export",
				"private",
				"thread_local",
				"constexpr",
				"extern",
				"protected",
				"throw",
			});
			std::ranges::sort(words);
			return words;
		}();

		constexpr auto NamedLiterals   = std::to_array<std::string_view>({
			"false",
			"true",
			"nullptr",
		});
		constexpr auto LiteralPrefixes = std::to_array<std::string_view>({
			"u8",
			"u",
			"U",
			"L",
		});

		class tokenizer
		{
			std::string_view m_remaining;

		public:
			explicit tokenizer(std::string_view source) : m_remaining(source) {}

			[[nodiscard]] std::optional<std::vector<token_t>> tokenize(bool decomposeShr)
			{
				std::vector<token_t> tokens;
				while (!end())
				{
					if (!readToken(tokens, decomposeShr))
					{
						return std::nullopt;
					}
				}

				return tokens;
			}

		private:
			[[nodiscard]] bool readToken(std::vector<token_t> & tokens, bool decomposeShr)
			{
				const auto tokenStart = m_remaining;
				if (std::isspace(static_cast<unsigned char>(peek())) != 0)
				{
					consumeWhile(
						[](char character)
						{
							return std::isspace(static_cast<unsigned char>(character)) != 0;
						});
					tokens.emplace_back(token_e::eWhitespace, consumedPrefix(tokenStart));
					return true;
				}

				if (peek("//"))
				{
					consumeWhile(
						[](char character)
						{
							return character != '\n';
						});
					return true;
				}

				if (peek("/*"))
				{
					return readMultiLineComment();
				}

				if (const auto literal = peekAny(NamedLiterals); literal && !is_identifier_continue(peek(literal->size())))
				{
					advance(literal->size());
					tokens.emplace_back(token_e::eNamedLiteral, *literal);
					return true;
				}

				const auto prefix = peekAny(LiteralPrefixes).value_or("");
				const char quote  = peek(prefix.size());
				if (quote == '\'' || quote == '"' || (quote == 'R' && peek(prefix.size() + 1) == '"'))
				{
					advance(prefix.size());

					if (!(quote == 'R' ? readRawStringLiteral() : readQuotedLiteral(quote)))
					{
						return false;
					}

					tokens.emplace_back(token_e::eString, consumedPrefix(tokenStart));
					return true;
				}

				if (std::isdigit(static_cast<unsigned char>(peek())) != 0 || (peek() == '.' && std::isdigit(static_cast<unsigned char>(peek(1))) != 0))
				{
					readNumericLiteral();
					tokens.emplace_back(token_e::eNumber, consumedPrefix(tokenStart));
					return true;
				}

				if (const auto punctuator = peekAny(PunctuatorsAndOperators))
				{
					readPunctuator(tokens, *punctuator, decomposeShr);
					return true;
				}

				if (const auto alternative = peekAny(AlternativeOperators); alternative && !is_identifier_continue(peek(alternative->size())))
				{
					advance(alternative->size());
					tokens.emplace_back(token_e::ePunctuation, *alternative);
					return true;
				}

				if (is_identifier_start(peek()))
				{
					const auto word = consumeWhile(is_identifier_continue);
					tokens.emplace_back(std::ranges::binary_search(Keywords, word) ? token_e::eKeyword : token_e::eIdentifier, word);
					return true;
				}

				tokens.emplace_back(token_e::eUnknown, m_remaining.substr(0, 1));
				advance();

				return true;
			}

			void readPunctuator(std::vector<token_t> & tokens, std::string_view punctuator, bool decomposeShr)
			{
				if (punctuator == "<:" && peek(2) == ':' && !std::string_view{ ":>" }.contains(peek(3)))
				{
					tokens.emplace_back(token_e::ePunctuation, m_remaining.substr(0, 1));
					advance();
					return;
				}

				if (decomposeShr && punctuator == ">>")
				{
					tokens.emplace_back(token_e::ePunctuation, m_remaining.substr(0, 1));
					tokens.emplace_back(token_e::ePunctuation, m_remaining.substr(1, 1));
					advance(2);
					return;
				}

				tokens.emplace_back(token_e::ePunctuation, punctuator);
				advance(punctuator.size());
			}

			[[nodiscard]] bool readMultiLineComment()
			{
				advance(2);
				const auto closing = m_remaining.find("*/");
				if (closing == std::string_view::npos)
				{
					return false;
				}

				advance(closing + 2);

				return true;
			}

			[[nodiscard]] bool readQuotedLiteral(char quote)
			{
				if (!expect(quote) || (quote == '\'' && peek() == quote))
				{
					return false;
				}

				while (!end() && peek() != quote)
				{
					if (peek() == '\\')
					{
						if (!readEscapeSequence())
						{
							return false;
						}
					}
					else
					{
						advance();
					}
				}

				if (!expect(quote))
				{
					return false;
				}

				readOptionalUdlSuffix();

				return true;
			}

			[[nodiscard]] bool readRawStringLiteral()
			{
				if (!expect('R') || !expect('"'))
				{
					return false;
				}

				const auto delimiter = consumeWhile(
					[](char character)
					{
						return character != '(';
					});

				if (!expect('('))
				{
					return false;
				}

				while (!end())
				{
					if (peek() == ')' && peek(delimiter, 1) && peek(delimiter.size() + 1) == '"')
					{
						advance(delimiter.size() + 2);
						readOptionalUdlSuffix();
						return true;
					}

					advance();
				}

				return false;
			}

			[[nodiscard]] bool readEscapeSequence()
			{
				if (!expect('\\'))
				{
					return false;
				}

				if (is_simple_escape_char(peek()))
				{
					advance();
					return true;
				}

				if (is_octal_digit(peek()))
				{
					std::size_t count = 0;
					do
					{
						advance();
						++count;
					} while (count < 3 && is_octal_digit(peek()));

					return true;
				}

				switch (peek())
				{
				case 'o': advance(); return readBracedSequence();
				case 'x':
					advance();

					if (peek() == '{')
					{
						return readBracedSequence();
					}

					if (!ascii::is_hex_digit(peek()))
					{
						return false;
					}

					consumeWhile(ascii::is_hex_digit);
					return true;
				case 'u':
				case 'U':
				case 'N': return readUniversalCharacterName();
				default:
					if (peek() < ' ' || peek() > '~')
					{
						return false;
					}

					advance();
					return true;
				}
			}

			[[nodiscard]] bool readUniversalCharacterName()
			{
				switch (peek())
				{
				case 'u': advance(); return peek() == '{' ? readBracedSequence() : readHexQuad();
				case 'U': advance(); return readHexQuad() && readHexQuad();
				case 'N': advance(); return readBracedSequence();
				default:  return false;
				}
			}

			[[nodiscard]] bool readHexQuad()
			{
				for (int digit = 0; digit < 4; ++digit)
				{
					if (!ascii::is_hex_digit(peek()))
					{
						return false;
					}

					advance();
				}

				return true;
			}

			void readNumericLiteral()
			{
				while (!end() && (std::isdigit(static_cast<unsigned char>(peek())) != 0 || std::isalpha(static_cast<unsigned char>(peek())) != 0 ||
									 peek() == '\'' || peek() == '.'))
				{
					advance(std::string_view{ "eEpP" }.contains(peek()) && std::string_view{ "-+" }.contains(peek(1)) ? 2 : 1);
				}

				readOptionalUdlSuffix();
			}

			void readOptionalUdlSuffix()
			{
				if (is_identifier_start(peek()))
				{
					consumeWhile(is_identifier_continue);
				}
			}

			[[nodiscard]] bool readBracedSequence()
			{
				if (!expect('{'))
				{
					return false;
				}

				consumeWhile(
					[](char character)
					{
						return character != '}';
					});

				return expect('}');
			}

			std::string_view consumeWhile(auto predicate)
			{
				const auto length	= static_cast<std::size_t>(std::ranges::distance(m_remaining.begin(), std::ranges::find_if_not(m_remaining, predicate)));
				const auto consumed = m_remaining.substr(0, length);
				advance(length);

				return consumed;
			}

			[[nodiscard]] std::string_view consumedPrefix(std::string_view tokenStart) const
			{
				return tokenStart.substr(0, tokenStart.size() - m_remaining.size());
			}

			[[nodiscard]] char peek(std::size_t offset = 0) const
			{
				if (offset >= m_remaining.size())
				{
					return '\0';
				}

				return m_remaining.substr(offset).front();
			}

			[[nodiscard]] bool peek(std::string_view pattern, std::size_t offset = 0) const
			{
				return offset <= m_remaining.size() && m_remaining.substr(offset).starts_with(pattern);
			}

			template <std::size_t N>
			[[nodiscard]] std::optional<std::string_view> peekAny(const std::array<std::string_view, N> & candidates) const
			{
				for (const auto candidate : candidates)
				{
					if (peek(candidate))
					{
						return candidate;
					}
				}

				return std::nullopt;
			}

			void advance(std::size_t count = 1)
			{
				m_remaining.remove_prefix(count);
			}

			[[nodiscard]] bool expect(char character)
			{
				if (end() || peek() != character)
				{
					return false;
				}

				advance();

				return true;
			}

			[[nodiscard]] bool end() const
			{
				return m_remaining.empty();
			}
		};
	} // namespace

	std::optional<std::vector<token_t>> tokenize(std::string_view source, bool decomposeShr)
	{
		return tokenizer{ source }.tokenize(decomposeShr);
	}
} // namespace azo::debug::detail_assert
