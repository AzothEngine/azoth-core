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

#include "azoth/core/export/api.hpp"

#include <concepts>
#include <filesystem>
#include <string>
#include <string_view>

namespace azo
{
	/**
	 * \brief Text that names a path in UTF-8. A std::filesystem::path takes the path overloads instead.
	 */
	template <class Text>
	concept utf8_path_text = std::convertible_to<const Text &, std::string_view>;

	/**
	 * \brief The path that UTF-8 text names. The text is never read in the native narrow encoding. Windows gives an empty path for ill-formed text.
	 */
	[[nodiscard]] AZO_CORE_API std::filesystem::path utf8_path(std::string_view text);

	/**
	 * \brief The path as UTF-8 text. Windows gives empty text for a path with a lone surrogate.
	 */
	[[nodiscard]] AZO_CORE_API std::string utf8_string(const std::filesystem::path & path);
} // namespace azo
