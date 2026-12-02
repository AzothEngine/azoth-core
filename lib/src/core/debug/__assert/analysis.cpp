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

#include "azoth/core/debug/__assert/platform.hpp"
#include "azoth/core/debug/__assert/utilities.hpp"

#include "microfmt.hpp"
#include "tokenizer.hpp"
#include "utils.hpp"

#include <azoth/base/config/platform.hpp>
#include <azoth/base/pp/discard.hpp>
#include <azoth/core/debug/assert.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <optional>
#include <regex>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace azo::debug::detail_assert
{
	std::string prettify_type(std::string type)
	{
		// Type prettification is shared with the stringifier.
		replace_all_dynamic(type, "> >", ">>");
		static const std::regex commaRe(R"(\s*,\s*)");
		replace_all(type, commaRe, ", ");

		// class/struct/enum C -> C for msvc
		static const std::regex classRe(R"(\b(class|struct|enum)\s+)");
		replace_all(type, classRe, "");

		// Normalize MSVC's anonymous namespace spelling for tokenization and highlighting.
		static const std::regex msvcAnonymousNamespace("`anonymous namespace'");
		replace_all(type, msvcAnonymousNamespace, "(anonymous namespace)");
		static const std::pair<std::regex, std::string_view> basicString = { std::regex(R"(std(::[a-zA-Z0-9_]+)?::basic_string<char)"), "std::string" };
		replace_all_template(type, basicString);
		static const std::pair<std::regex, std::string_view> basicStringView = { std::regex(R"(std(::[a-zA-Z0-9_]+)?::basic_string_view<char)"),
			"std::string_view" };
		replace_all_template(type, basicStringView);
		static const std::pair<std::regex, std::string_view> allocator = { std::regex(R"(,\s*std(::[a-zA-Z0-9_]+)?::allocator<)"), "" };
		replace_all_template(type, allocator);
		static const std::pair<std::regex, std::string_view> defaultDelete = { std::regex(R"(,\s*std(::[a-zA-Z0-9_]+)?::default_delete<)"), "" };
		replace_all_template(type, defaultDelete);

		// replace std::__cxx11 -> std:: for gcc dual abi
		// https://gcc.gnu.org/onlinedocs/libstdc++/manual/using_dual_abi.html
		replace_all_dynamic(type, "std::__cxx11::", "std::");

		return type;
	}

	namespace
	{
		class analysis
		{
		public:
			static std::unique_ptr<analysis> s_AnalysisSingleton;

			static analysis & get()
			{
				static analysis & s_Instance = [] -> analysis &
				{
					s_AnalysisSingleton = std::unique_ptr<analysis>(new analysis);
					return *s_AnalysisSingleton;
				}();

				return s_Instance;
			}

			std::regex escapes_re;
			std::unordered_map<std::string_view, int> precedence;
			std::unordered_map<std::string_view, std::string_view> braces = {
				// template angle brackets excluded from this analysis
				{ "(", ")" },
				{ "{", "}" },
				{ "[", "]" },
				{ "<:", ":>" },
				{ "<%", "%>" },
			};
			std::unordered_map<std::string_view, std::string_view> digraph_map = { { "<:", "[" }, { "<%", "{" }, { ":>", "]" }, { "%>", "}" } };
			std::unordered_set<std::string_view> highlight_ops = {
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
			};
			std::unordered_set<std::string_view> operators = {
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
			};
			std::unordered_map<std::string_view, std::string_view> alternative_operators_map = {
				{ "and", "&&" },
				{ "or", "||" },
				{ "xor", "^" },
				{ "not", "!" },
				{ "bitand", "&" },
				{ "bitor", "|" },
				{ "compl", "~" },
				{ "and_eq", "&=" },
				{ "or_eq", "|=" },
				{ "xor_eq", "^=" },
				{ "not_eq", "!=" },
			};
			std::unordered_set<std::string_view> bitwise_operators = {
				"^",
				"&",
				"|",
				"^=",
				"&=",
				"|=",
				"xor",
				"bitand",
				"bitor",
				"and_eq",
				"or_eq",
				"xor_eq",
			};
			std::vector<std::pair<std::regex, literal_format>> literal_formats;

		private:
			analysis()
			{
				// https://eel.is/c++draft/gram.lex
				const std::string optionalIntegerSuffix = "(?:[Uu](?:LL?|ll?|Z|z)?|(?:LL?|ll?|Z|z)[Uu]?)?";
				const std::string intBinary				= "0[Bb][01](?:'?[01])*" + optionalIntegerSuffix;

				// Modified from the grammar so 0 lexes as decimal instead of octal.
				const std::string intOctal			 = "0(?:'?[0-7])+" + optionalIntegerSuffix;
				const std::string intDecimal		 = "(?:0|[1-9](?:'?\\d)*)" + optionalIntegerSuffix;
				const std::string intHex			 = "0[Xx](?!')(?:'?[\\da-fA-F])+" + optionalIntegerSuffix;
				const std::string digitSequence		 = "\\d(?:'?\\d)*";
				const std::string fractionalConstant = microfmt::format("(?:(?:{})?\\.{}|{}\\.)", digitSequence, digitSequence, digitSequence);
				const std::string exponentPart		 = "(?:[Ee][\\+-]?" + digitSequence + ")";
				const std::string suffix			 = "[FfLl]";
				const std::string floatDecimal = microfmt::format("(?:{}{}?|{}{}){}?", fractionalConstant, exponentPart, digitSequence, exponentPart, suffix);
				const std::string hexDigitSequence = "[\\da-fA-F](?:'?[\\da-fA-F])*";
				const std::string hexFracConst	   = microfmt::format("(?:(?:{})?\\.{}|{}\\.)", hexDigitSequence, hexDigitSequence, hexDigitSequence);
				const std::string binaryExp		   = "[Pp][\\+-]?" + digitSequence;
				const std::string floatHex		   = microfmt::format("0[Xx](?:{}|{}){}{}?", hexFracConst, hexDigitSequence, binaryExp, suffix);
				const std::string escapes	  = R"(\\[0-7]{1,3}|\\x[\da-fA-F]+|\\.)";
				const std::string charLiteral = R"((?:u8|[UuL])?'(?:)" + escapes + R"(|[^\n'])*')";
				escapes_re					  = std::regex(escapes);
				literal_formats = {
					{ std::regex(intBinary), literal_format::eIntegerBinary },
					{ std::regex(intOctal), literal_format::eIntegerOctal },
					{ std::regex(intDecimal), literal_format::eDefaultFormat },
					{ std::regex(intHex), literal_format::eIntegerHex },
					{ std::regex(floatDecimal), literal_format::eDefaultFormat },
					{ std::regex(floatHex), literal_format::eFloatHex },
					{ std::regex(charLiteral), literal_format::eDefaultFormat },
				};

				// Only the lower-precedence operators need entries.
				const std::unordered_map<int, std::vector<std::string_view>> precedences = {
					{ -1, { "<<", ">>" } },
					{ -2, { "<=>" } },
					{ -3, { "<", "<=", ">=", ">" } },
					{ -4, { "==", "!=" } },
					{ -5, { "&" } },
					{ -6, { "^" } },
					{ -7, { "|" } },
					{ -8, { "&&" } },
					{ -9, { "||" } },

					// Associativity logic relies on these having precedence -10.
					{ -10, { "?", ":", "=", "+=", "-=", "*=", "/=", "%=", "<<=", ">>=", "&=", "^=", "|=" } },
					{ -11, { "," } },
				};
				std::unordered_map<std::string_view, int> table;
				for (const auto & [prec, ops] : precedences)
				{
					for (const auto & op : ops)
					{
						table.insert({ op, prec });
					}
				}

				precedence = std::move(table);
			}

		public:
			std::string_view normalize_op(const std::string_view op)
			{
				// Normalize alternative spellings to the canonical operator.
				if (auto it = alternative_operators_map.find(op); it != alternative_operators_map.end())
				{
					return it->second;
				}

				return op;
			}

			std::string_view normalize_brace(const std::string_view brace)
			{
				// Normalize digraphs to their bracket or brace spellings.
				if (auto it = digraph_map.find(brace); it != digraph_map.end())
				{
					return it->second;
				}

				return brace;
			}

			[[nodiscard]] std::vector<highlight_block> highlight_string(std::string_view str, const color_scheme & scheme) const
			{
				std::vector<highlight_block> output;
				std::match_results<std::string_view::const_iterator> match;
				std::size_t i = 0;
				for (std::string_view tail = str; std::regex_search(tail.begin(), tail.end(), match, escapes_re); tail = str.substr(i))
				{
					const auto position = static_cast<std::size_t>(match.position());
					const auto length	= static_cast<std::size_t>(match.length());

					if (position > 0)
					{
						output.emplace_back(scheme.string, str.substr(i, position));
					}

					output.emplace_back(scheme.escape, str.substr(i + position, length));
					i += position + length;
				}

				if (i < str.length())
				{
					output.emplace_back(scheme.string, str.substr(i));
				}

				return output;
			}

			// A highlighter bug degrades the report instead of ending the process.
			static void note_degraded(const char * reason)
			{
#ifndef NDEBUG
				AZO_DISCARD(std::fputs(reason, stderr));
#else
				AZO_DISCARD(reason);
#endif
			}

			[[nodiscard]] std::vector<highlight_block> highlight(std::string_view expression, const color_scheme & scheme) const
#if AZOTH_COMPILER_EXCEPTIONS
			try
#endif
			{
				const auto res = tokenize(expression);
				if (!res)
				{
					return { { "", expression } };
				}

				const auto & tokens = *res;
				std::vector<highlight_block> output;
				for (auto it = tokens.begin(); it != tokens.end(); ++it)
				{
					const auto & token = *it;

					// Peeks the next non-whitespace token. Returns an empty whitespace token at the end.
					const auto peek = [it, &tokens](std::size_t j = 1)
					{
						for (auto probe = std::next(it); j > 0 && probe != tokens.end(); ++probe)
						{
							if ((probe->type != token_e::eWhitespace) && (--j == 0))
							{
								return *probe;
							}
						}

						return token_t{ token_e::eWhitespace, "" };
					};

					switch (token.type)
					{
					case token_e::eKeyword: output.emplace_back(scheme.keyword, token.str); break;
					case token_e::ePunctuation:
						if (static_cast<unsigned int>(highlight_ops.contains(token.str)) != 0u)
						{
							output.emplace_back(scheme.operator_token, token.str);
						}
						else
						{
							output.emplace_back(scheme.punctuation, token.str);
						}

						break;
					case token_e::eNamedLiteral: output.emplace_back(scheme.named_literal, token.str); break;
					case token_e::eNumber:		 output.emplace_back(scheme.number, token.str); break;
					case token_e::eString:
					{
						auto stringTokens = highlight_string(token.str, scheme);
						output.insert(output.end(), stringTokens.begin(), stringTokens.end());
					}

					break;
					case token_e::eIdentifier:
						if (peek().str == "(")
						{
							output.emplace_back(scheme.call_identifier, token.str);
						}
						else if (peek().str == "::")
						{
							output.emplace_back(scheme.scope_resolution_identifier, token.str);
						}
						else
						{
							output.emplace_back(scheme.identifier, token.str);
						}

						break;
					case token_e::eWhitespace: output.emplace_back("", token.str); break;
					case token_e::eUnknown:	   output.emplace_back(scheme.unknown, token.str); break;
					}
				}

				return output;
			}
#if AZOTH_COMPILER_EXCEPTIONS
			// std::regex can throw while a failure is being reported. Fall back to plain text.
			catch (...)
			{
				note_degraded("azoth assert: expression highlighting failed, falling back to plain text\n");
				return { { "", expression } };
			}
#endif

			literal_format get_literal_format(std::string_view expression)
			{
				for (auto & [re, type] : literal_formats)
				{
					if (std::regex_match(expression.begin(), expression.end(), re))
					{
						return type;
					}
				}

				return literal_format::eDefaultFormat;
			}

			static token_t find_last_non_ws(const std::vector<token_t> & tokens, std::size_t i)
			{
				// returns empty token_e::eWhitespace on failure
				const auto head	 = std::span(tokens).first(i);
				const auto found = std::ranges::find_if(head.rbegin(),
					head.rend(),
					[](const token_t & token)
					{
						return token.type != token_e::eWhitespace;
					});

				return found != head.rend() ? *found : token_t{ token_e::eWhitespace, "" };
			}

			static std::string_view get_real_op(const std::vector<token_t> & tokens, const std::size_t i)
			{
				const auto tail			  = std::span(tokens).subspan(i);
				const std::string_view op = tail.front().str;

				// re-coalesce >> if necessary
				const bool isShr = op == ">" && tail.size() > 1 && std::next(tail.begin())->str == ">";

				return isShr ? std::string_view(">>") : op;
			}

			// Explores ambiguous template parses. Returns false if MaxDepth is exceeded.
			static constexpr int MaxDepth = 10;

			// Each ambiguous '<' forks a parse tree. MaxDepth bounds the recursion.
			// NOLINTNEXTLINE(readability-function-cognitive-complexity,misc-no-recursion)
			bool pseudoparse(const std::vector<token_t> & tokens, const std::string_view targetOp, std::size_t i, int currentLowestPrecedence,
				int templateDepth,
				int middleIndex, // current split (its operator is tokens[middleIndex])
				int depth, std::set<int> & output)
			{
				if (depth > MaxDepth)
				{
					AZO_DISCARD(fprintf(stderr, "Max depth exceeded\n"));
					return false;
				}

				// The precedence table covers binary operators. Unary operators bind tighter.
				enum class parse_state : std::uint8_t
				{
					eExpectingOperator,
					eExpectingTerm,
				};

				parse_state state = parse_state::eExpectingTerm;

				for (; i < tokens.size(); i++)
				{
					// at() avoids azo::at because its assertion failure would re-enter this printer.
					const token_t & token = tokens.at(i);

					// The input expression has balanced braces.
					const auto scanForward = [this, &i, &tokens](const std::string_view open, const std::string_view close)
					{
						bool empty = true;
						int count  = 0;
						while (++i < tokens.size())
						{
							const token_t & scanned = tokens.at(i);
							if (normalize_brace(scanned.str) == normalize_brace(open))
							{
								count++;
							}
							else if (normalize_brace(scanned.str) == normalize_brace(close))
							{
								if (count-- == 0)
								{
									break;
								}
							}
							else if (scanned.type != token_e::eWhitespace)
							{
								empty = false;
							}
						}

						if (i == tokens.size() && count != -1)
						{
							AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(false, "ill-formed expression input");
						}

						return empty;
					};

					switch (token.type)
					{
					case token_e::ePunctuation:
						if (static_cast<unsigned int>(operators.contains(token.str)) != 0u)
						{
							if (state == parse_state::eExpectingTerm)
							{
								// A unary operator still expects an operand.
							}
							else
							{
								// A possible template opening is a single < token after an identifier.
								if (token.str == "<" && find_last_non_ws(tokens, i).type == token_e::eIdentifier)
								{
									// branch 1: this is a template opening
									const bool success =
										pseudoparse(tokens, targetOp, i + 1, currentLowestPrecedence, templateDepth + 1, middleIndex, depth + 1, output);

									if (!success)
									{
										return false;
									}
									// branch 2: this is a binary operator // fallthrough
								}
								else if (token.str == "<" && normalize_brace(find_last_non_ws(tokens, i).str) == "]")
								{
									// This must be the template parameter list of a generic lambda.
									[[maybe_unused]] const bool empty = scanForward("<", ">");
									AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(!empty);
									state = parse_state::eExpectingOperator;
									continue;
								}

								if (templateDepth > 0 && token.str == ">")
								{
									// This must be a close. Tokenization already split >> as the standard does (>= and >>= stay whole).
									templateDepth--;
									state = parse_state::eExpectingOperator;
									continue;
								}

								if (templateDepth == 0)
								{ // ignore precedence in template parameter list
									// re-coalesce >> if necessary
									const std::string_view op = normalize_op(get_real_op(tokens, i));
									if ((static_cast<unsigned int>(precedence.contains(op)) != 0u) &&
										(precedence.at(op) < currentLowestPrecedence ||
											(precedence.at(op) == currentLowestPrecedence && precedence.at(op) != -10)))
									{
										middleIndex				= static_cast<int>(i);
										currentLowestPrecedence = precedence.at(op);
									}

									if (op == ">>")
									{
										i++;
									}
								}

								state = parse_state::eExpectingTerm;
							}
						}
						else if (static_cast<unsigned int>(braces.contains(token.str)) != 0u)
						{
							// The expression is valid so delimiters balance. Other delimiter types can be skipped.
							const std::string_view open	 = token.str;
							const std::string_view close = braces.at(token.str);
							const bool empty			 = scanForward(open, close);

							// Rejects an empty () or {} that is not a call or initializer. A lambda may start with [].
							if (state == parse_state::eExpectingTerm && empty && normalize_brace(open) != "[")
							{
								return true; // this is a failed parse tree
							}

							state = parse_state::eExpectingOperator;
						}
						else
						{
							AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(false, "unhandled punctuation?");
						}

						break;
					case token_e::eKeyword:
					case token_e::eNamedLiteral:
					case token_e::eNumber:
					case token_e::eString:
					case token_e::eIdentifier:
					case token_e::eUnknown:		 state = parse_state::eExpectingOperator;
					case token_e::eWhitespace:	 break;
					}
				}

				if (middleIndex != -1 && normalize_op(get_real_op(tokens, middleIndex)) == targetOp && templateDepth == 0 &&
					state == parse_state::eExpectingOperator)
				{
					output.insert(middleIndex);
				}
				else
				{
					// Discard this parse.
				}

				return true;
			}

			std::pair<std::string, std::string> decompose_expression(std::string_view expression, std::string_view targetOp)
			{
				// Template parses can be ambiguous. Only a single candidate split is trusted.
				const auto res = tokenize(expression, true);
				if (!res)
				{
					return { "left", "right" };
				}

				const auto & tokens = *res;

				// Only split indices are needed to distinguish candidate decompositions.
				std::set<int> candidates;
				const bool success = pseudoparse(tokens, targetOp, 0, 0, 0, -1, 0, candidates);
				if (success && candidates.size() == 1)
				{
					std::vector<std::string> leftStrings;
					std::vector<std::string> rightStrings;
					const std::size_t m = *candidates.begin();
					leftStrings.reserve(m);
					for (const token_t & token : std::span(tokens).first(m))
					{
						leftStrings.emplace_back(token.str);
					}

					// >> is split into two tokens (m is the index of the first >).
					const std::size_t rightStart = std::min(m + 1 + (targetOp == ">>" ? 1 : 0), tokens.size());
					for (const token_t & token : std::span(tokens).subspan(rightStart))
					{
						rightStrings.emplace_back(token.str);
					}

					return { std::string(trim(join(leftStrings, ""))), std::string(trim(join(rightStrings, ""))) };
				}

				return { "left", "right" };
			}
		};

		std::unique_ptr<analysis> analysis::s_AnalysisSingleton;
	} // namespace

	std::string highlight(std::string_view expression, const color_scheme & scheme)
	{
		if (scheme == azo::debug::color_scheme::Blank)
		{
			return std::string(expression);
		}

		auto blocks = analysis::get().highlight(expression, scheme);

		return combine_blocks(blocks, scheme);
	}

	std::string combine_blocks(const std::vector<highlight_block> & blocks, const color_scheme & scheme)
	{
		std::string str;
		for (const auto & block : blocks)
		{
			str += block.color;
			str += block.content;
			if (!block.color.empty())
			{
				str += scheme.reset;
			}
		}

		return str;
	}

	std::size_t length(const std::vector<highlight_block> & blocks)
	{
		std::size_t length = 0;
		for (const auto & block : blocks)
		{
			length += block.content.size();
		}

		return length;
	}

	constexpr double DiffMaxDistance = 0.2;
	constexpr double DiffMinLimit	 = 5;

	namespace
	{
		struct formatted_character
		{
			std::string_view format;
			char c;
		};

		std::vector<formatted_character> to_chars(const std::vector<highlight_block> & blocks)
		{
			std::vector<formatted_character> chars;
			for (const auto & block : blocks)
			{
				for (char c : block.content)
				{
					chars.push_back({
						.format = block.color,
						.c		= c,
					});
				}
			}

			return chars;
		}

		struct operation
		{
			enum class type : std::uint8_t
			{
				eKeep,
				eInsert,
				eDelete,
				eReplace,
			};

			type action;
			formatted_character ch;
		};

		struct diff_result
		{
			std::vector<operation> operations;
			int distance;
		};

		// Levenshtein diff
		diff_result diff(const std::vector<formatted_character> & a, const std::vector<formatted_character> & b)
		{
			std::size_t m = a.size();
			std::size_t n = b.size();
			std::vector dp(m + 1, std::vector(n + 1, 0));
			const auto cell = [&dp](std::size_t row, std::size_t col) -> int &
			{
				// at() avoids azo::at because its assertion failure would re-enter this printer.
				return dp.at(row).at(col);
			};

			for (std::size_t i = 0; i <= m; i++)
			{
				cell(i, 0) = static_cast<int>(i);
			}

			for (std::size_t j = 0; j <= n; j++)
			{
				cell(0, j) = static_cast<int>(j);
			}

			for (std::size_t i = 1; i <= m; i++)
			{
				for (std::size_t j = 1; j <= n; j++)
				{
					int cost   = a.at(i - 1).c == b.at(j - 1).c ? 0 : 1;
					cell(i, j) = std::ranges::min({
						cell(i - 1, j) + 1,		   // delete
						cell(i, j - 1) + 1,		   // insert
						cell(i - 1, j - 1) + cost, // replace / keep
					});
				}
			}

			std::vector<operation> ops;
			std::size_t i = m;
			std::size_t j = n;
			while (i > 0 || j > 0)
			{
				if (i > 0 && cell(i, j) == cell(i - 1, j) + 1)
				{
					ops.push_back({
						.action = operation::type::eDelete,
						.ch		= a.at(i - 1),
					});
					i--;
				}
				else if (j > 0 && cell(i, j) == cell(i, j - 1) + 1)
				{
					ops.push_back({
						.action = operation::type::eInsert,
						.ch		= b.at(j - 1),
					});
					j--;
				}
				else
				{
					operation::type k	  = a.at(i - 1).c == b.at(j - 1).c ? operation::type::eKeep : operation::type::eReplace;
					formatted_character c = k == operation::type::eKeep ? a.at(i - 1) : b.at(j - 1);
					ops.push_back({
						.action = k,
						.ch		= c,
					});
					i--;
					j--;
				}
			}

			std::ranges::reverse(ops);

			return {
				.operations = ops,
				.distance	= cell(m, n),
			};
		}

		bool should_show_diff(std::size_t a, std::size_t b, std::size_t distance)
		{
			const auto maxLen = std::ranges::max(a, b);
			const auto limit  = std::ranges::max(DiffMinLimit, static_cast<double>(maxLen) * DiffMaxDistance);

			return static_cast<double>(distance) <= std::ceil(limit);
		}
	} // namespace

	std::optional<std::vector<highlight_block>> diff(
		const std::vector<highlight_block> & a, const std::vector<highlight_block> & b, const color_scheme & scheme)
	{
		auto && [ops, distance] = diff(to_chars(a), to_chars(b));
		if (!should_show_diff(length(a), length(b), distance))
		{
			return std::nullopt;
		}

		std::vector<highlight_block> out;
		for (const operation & op : ops)
		{
			switch (op.action)
			{
			case operation::type::eKeep: out.emplace_back(op.ch.format, std::string{ op.ch.c }); break;
			case operation::type::eDelete:
				// The other side prints deleted characters.
				break;
			case operation::type::eInsert:	out.emplace_back(op.ch.format, scheme.highlight_insert, std::string{ op.ch.c }); break;
			case operation::type::eReplace: out.emplace_back(op.ch.format, scheme.highlight_replace, std::string{ op.ch.c }); break;
			default:						AZO_ASSERT_PRIMITIVE_PANIC("Unhandled diff operation");
			}
		}

		return out;
	}

	std::vector<highlight_block> highlight_blocks(std::string_view expression, const color_scheme & scheme)
	{
		return analysis::get().highlight(expression, scheme);
	}

	literal_format get_literal_format(std::string_view expression)
	{
		return analysis::get().get_literal_format(expression);
	}

	std::string_view trim_suffix(std::string_view expression)
	{
		return expression.substr(0, expression.find_last_not_of("FfUuLlZz") + 1);
	}

	bool is_bitwise(std::string_view op)
	{
		return static_cast<unsigned int>(analysis::get().bitwise_operators.contains(op)) != 0u;
	}

	std::pair<std::string, std::string> decompose_expression(std::string_view expression, std::string_view targetOp)
	{
		return analysis::get().decompose_expression(expression, targetOp);
	}
} // namespace azo::debug::detail_assert
