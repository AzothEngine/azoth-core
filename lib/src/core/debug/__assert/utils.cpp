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

#include "utils.hpp"

#include "common.hpp"
#include "microfmt.hpp"

#include <azoth/base/pp/discard.hpp>
#include <azoth/core/debug/__assert/platform.hpp>
#include <azoth/core/debug/__assert/utilities.hpp>

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <ranges>
#include <regex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace azo::debug::detail_assert
{
	namespace
	{
		// The reporting path uses these primitives. A failure here must not reach the failure handler.
		[[noreturn]] void report_and_abort(const std::string & message)
		{
			AZO_DISCARD(std::fwrite(message.data(), 1, message.size(), stderr));
			AZO_DISCARD(std::fflush(stderr));
			std::abort();
		}
	} // namespace

	AZO_CORE_API
	void primitive_assert_impl(
		bool condition, bool normalAssert, const char * expression, const char * signature, source_location location, const char * message)
	{
		if (!condition)
		{
			const char * action = normalAssert ? "Assert" : "Debug assert";
			const char * name	= normalAssert ? "AZO_ASSERT_PRIMITIVE_ASSERT" : "AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT";
			std::string outMessage;
			if (message == nullptr)
			{
				outMessage += microfmt::format("{} failed at {}:{}: {}\n", action, location.file_name(), location.line(), signature);
			}
			else
			{
				outMessage += microfmt::format("{} failed at {}:{}: {}: {}\n", action, location.file_name(), location.line(), signature, message);
			}

			outMessage += microfmt::format("    {}({});\n", name, expression);
			report_and_abort(outMessage);
		}
	}

	[[noreturn]] AZO_CORE_API void primitive_panic_impl(const char * signature, source_location location, const char * message)
	{
		std::string outMessage = microfmt::format("PANIC failed at {}:{}: {}: {}\n", location.file_name(), location.line(), signature, message);
		outMessage += "    AZO_ASSERT_PRIMITIVE_PANIC(...);\n";
		report_and_abort(outMessage);
	}

	AZO_ASSERT_EXPORT_TESTING
	std::vector<std::string_view> split(std::string_view s, std::string_view delims)
	{
		std::vector<std::string_view> vec;
		std::size_t oldPos = 0;
		std::size_t pos	   = 0;
		while ((pos = s.find_first_of(delims, oldPos)) != std::string::npos)
		{
			vec.emplace_back(s.substr(oldPos, pos - oldPos));
			oldPos = pos + 1;
		}

		vec.emplace_back(s.substr(oldPos));

		return vec;
	}

	std::string_view trim(const std::string_view s)
	{
		const std::size_t first = s.find_first_not_of(WhitespaceChars);
		if (first == std::string_view::npos)
		{
			return "";
		}

		const std::size_t last = s.find_last_not_of(WhitespaceChars) + 1;

		return s.substr(first, last - first);
	}

	void replace_all_dynamic(std::string & str, std::string_view text, std::string_view replacement)
	{
		if (text.empty())
		{
			replace_all(str, text, replacement);
			return;
		}

		const std::string searchText{ text };
		const std::string replacementText{ replacement };
		std::string::size_type pos = 0;
		while ((pos = str.find(searchText, pos)) != std::string::npos)
		{
			str.replace(pos, searchText.length(), replacementText);
			// Advance one character to catch new matches such as > > > into >>>.
			pos++;
		}
	}

	AZO_ASSERT_EXPORT_TESTING
	void replace_all(std::string & str, const std::regex & re, std::string_view replacement)
	{
		const std::sregex_iterator first{ str.cbegin(), str.cend(), re };
		if (first == std::sregex_iterator{})
		{
			return;
		}

		std::string replaced;
		std::size_t cursor = 0;
		for (const auto & match : std::ranges::subrange{ first, std::sregex_iterator{} })
		{
			const auto matchBegin = static_cast<std::size_t>(match.position());
			replaced.append(str, cursor, matchBegin - cursor);
			replaced += replacement;
			cursor = matchBegin + static_cast<std::size_t>(match.length());
		}

		replaced += std::string_view{ str }.substr(cursor);
		str = std::move(replaced);
	}

	AZO_ASSERT_EXPORT_TESTING
	void replace_all(std::string & str, std::string_view substr, std::string_view replacement)
	{
		std::string replaced;
		if (substr.empty())
		{
			replaced += replacement;
			for (char character : str)
			{
				replaced += character;
				replaced += replacement;
			}
		}
		else
		{
			std::size_t cursor	   = 0;
			std::size_t matchBegin = str.find(substr);
			if (matchBegin == std::string::npos)
			{
				return;
			}

			do
			{
				replaced.append(str, cursor, matchBegin - cursor);
				replaced += replacement;
				cursor	   = matchBegin + substr.length();
				matchBegin = str.find(substr, cursor);
			} while (matchBegin != std::string::npos);

			replaced += std::string_view{ str }.substr(cursor);
		}

		str = std::move(replaced);
	}

	void replace_all_template(std::string & str, const std::pair<std::regex, std::string_view> & rule)
	{
		const auto & [re, replacement] = rule;
		const std::string replacementText{ replacement };
		std::match_results<std::string_view::const_iterator> match;
		std::size_t cursor = 0;
		while (cursor < str.size())
		{
			const auto remaining = std::string_view{ str }.substr(cursor);
			if (!std::regex_search(remaining.begin(), remaining.end(), match, re))
			{
				break;
			}

			const std::size_t matchBegin = cursor + static_cast<std::size_t>(match.position());
			std::size_t end				 = matchBegin + static_cast<std::size_t>(match.length());
			std::size_t nesting			 = 1;
			for (char character : std::string_view{ str }.substr(end))
			{
				if (nesting == 0)
				{
					break;
				}

				if (character == '<')
				{
					++nesting;
				}
				else if (character == '>')
				{
					--nesting;
				}

				++end;
			}

			str.replace(matchBegin, end - matchBegin, replacementText);
			cursor = matchBegin + replacementText.length();
		}
	}

	std::string indent(const std::string_view str, std::size_t depth, char c, bool ignoreFirst)
	{
		std::size_t lineBegin = 0;
		std::size_t lineEnd	  = 0;
		std::string output;
		while ((lineEnd = str.find('\n', lineBegin)) != std::string::npos)
		{
			if (lineBegin != 0 || !ignoreFirst)
			{
				output.insert(output.end(), depth, c);
			}

			output += str.substr(lineBegin, lineEnd - lineBegin + 1);
			lineBegin = lineEnd + 1;
		}

		if (lineBegin != 0 || !ignoreFirst)
		{
			output.insert(output.end(), depth, c);
		}

		output += str.substr(lineBegin);

		return output;
	}
} // namespace azo::debug::detail_assert
