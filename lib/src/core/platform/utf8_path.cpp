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

#include "azoth/core/platform/utf8_path.hpp"

#include "azoth/base/config/platform.hpp"

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"

	#include <climits>
#endif

namespace azo
{
	std::filesystem::path utf8_path(std::string_view text)
	{
#if AZOTH_OS_WINDOWS
		if (text.empty() || text.size() > INT_MAX)
		{
			return {};
		}

		const int size	 = static_cast<int>(text.size());
		const int needed = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, nullptr, 0);
		if (needed <= 0)
		{
			return {};
		}

		std::wstring wide(static_cast<std::size_t>(needed), L'\0');
		if (::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, wide.data(), needed) != needed)
		{
			return {};
		}

		return wide;
#else
		return std::filesystem::path(std::u8string(text.begin(), text.end()));
#endif
	}

	std::string utf8_string(const std::filesystem::path & path)
	{
#if AZOTH_OS_WINDOWS
		const std::wstring & wide = path.native();
		if (wide.empty() || wide.size() > INT_MAX)
		{
			return {};
		}

		const int size	 = static_cast<int>(wide.size());
		const int needed = ::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), size, nullptr, 0, nullptr, nullptr);
		if (needed <= 0)
		{
			return {};
		}

		std::string text(static_cast<std::size_t>(needed), '\0');
		if (::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), size, text.data(), needed, nullptr, nullptr) != needed)
		{
			return {};
		}

		return text;
#else
		const std::u8string utf8 = path.u8string();

		return { utf8.begin(), utf8.end() };
#endif
	}
} // namespace azo
