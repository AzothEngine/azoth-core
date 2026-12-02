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

#include "azoth/core/platform/command_line.hpp"

#include <cstddef>
#include <string_view>
#include <utility>

namespace azo
{
	namespace
	{
		void append_argument(std::string & line, std::string_view arg)
		{
			if (!arg.empty() && arg.find_first_of(" \t\n\v\"") == std::string_view::npos)
			{
				line += arg;
				return;
			}

			line += '"';
			std::size_t backslashes = 0;
			for (const char c : arg)
			{
				if (c == '\\')
				{
					++backslashes;
					continue;
				}

				line.append(c == '"' ? backslashes * 2 + 1 : backslashes, '\\');
				line += c;
				backslashes = 0;
			}

			line.append(backslashes * 2, '\\');
			line += '"';
		}
	} // namespace

	std::string windows_command_line(std::span<const std::string> argv)
	{
		std::string line;
		for (std::size_t i = 0; i < argv.size(); ++i)
		{
			if (i == 0)
			{
				line += '"';
				line += argv[i];
				line += '"';
				continue;
			}

			line += ' ';
			append_argument(line, argv[i]);
		}

		return line;
	}

	std::vector<std::wstring> split_windows_command_line(std::wstring_view line)
	{
		std::vector<std::wstring> out;
		std::size_t i = 0;

		// argv[0] drops quotes and ends at unquoted whitespace. Escapes apply only to later arguments.
		// https://learn.microsoft.com/en-us/cpp/c-language/parsing-c-command-line-arguments
		std::wstring program;
		bool programQuoted = false;
		for (; i < line.size() && (programQuoted || (line[i] != L' ' && line[i] != L'\t')); ++i)
		{
			if (line[i] == L'"')
			{
				programQuoted = !programQuoted;
			}
			else
			{
				program.push_back(line[i]);
			}
		}

		out.push_back(std::move(program));
		while (true)
		{
			while (i < line.size() && (line[i] == L' ' || line[i] == L'\t'))
			{
				++i;
			}

			if (i == line.size())
			{
				return out;
			}

			std::wstring arg;
			bool inQuotes = false;
			while (i < line.size())
			{
				if (!inQuotes && (line[i] == L' ' || line[i] == L'\t'))
				{
					break;
				}

				if (line[i] == L'\\')
				{
					std::size_t backslashes = 0;
					while (i < line.size() && line[i] == L'\\')
					{
						++backslashes;
						++i;
					}

					if (i < line.size() && line[i] == L'"')
					{
						arg.append(backslashes / 2, L'\\');
						if (backslashes % 2 == 0)
						{
							inQuotes = !inQuotes;
						}
						else
						{
							arg.push_back(L'"');
						}

						++i;
					}
					else
					{
						arg.append(backslashes, L'\\');
					}

					continue;
				}

				if (line[i] == L'"')
				{
					if (inQuotes && i + 1 < line.size() && line[i + 1] == L'"')
					{
						arg.push_back(L'"');
						i += 2;
					}
					else
					{
						inQuotes = !inQuotes;
						++i;
					}

					continue;
				}

				arg.push_back(line[i++]);
			}

			out.push_back(std::move(arg));
		}
	}
} // namespace azo
