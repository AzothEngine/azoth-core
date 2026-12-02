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

#ifndef COMMON_HPP
#define COMMON_HPP

#include <azoth/core/debug/__assert/platform.hpp>

#include <string_view>

namespace azo::debug
{

	inline constexpr std::string_view Reset = "\033[0m";
	// Slightly modified one dark pro colors
	// Original: https://coolors.co/e06b74-d19a66-e5c07a-98c379-62aeef-55b6c2-c678dd
	// Modified: https://coolors.co/e06b74-d19a66-e5c07a-90cc66-62aeef-56c2c0-c678dd
	inline constexpr std::string_view RgbRed	= "\033[38;2;224;107;116m";
	inline constexpr std::string_view RgbOrange = "\033[38;2;209;154;102m";
	inline constexpr std::string_view RgbYellow = "\033[38;2;229;192;122m";
	inline constexpr std::string_view RgbGreen	= "\033[38;2;150;205;112m"; // modified
	inline constexpr std::string_view RgbBlue	= "\033[38;2;98;174;239m";
	inline constexpr std::string_view RgbCyan	= "\033[38;2;86;194;192m"; // modified
	inline constexpr std::string_view RgbPurpl	= "\033[38;2;198;120;221m";

	inline constexpr std::string_view BasicRed	  = "\033[31m";
	inline constexpr std::string_view BasicOrange = "\033[33m"; // using yellow as orange
	inline constexpr std::string_view BasicYellow = "\033[33m";
	inline constexpr std::string_view BasicGreen  = "\033[32m";
	inline constexpr std::string_view BasicBlue	  = "\033[34m";
	inline constexpr std::string_view BasicCyan	  = "\033[36m";
	inline constexpr std::string_view BasicPurpl  = "\033[35m";

	inline constexpr std::string_view BasicHighlightRed	   = "\033[101m";
	inline constexpr std::string_view BasicHighlightGreen  = "\033[102m";
	inline constexpr std::string_view BasicHighlightYellow = "\033[103m";

} // namespace azo::debug

#ifdef AZO_ASSERT_BUILD_TESTING
	#define AZO_ASSERT_EXPORT_TESTING AZO_CORE_API
#else
	#define AZO_ASSERT_EXPORT_TESTING
#endif

// Selects OS headers and declarations before C++ parsing.
#define IS_WINDOWS 0
#define IS_LINUX   0
#define IS_APPLE   0

#ifdef _WIN32
	#undef IS_WINDOWS
	#define IS_WINDOWS 1
#elifdef __linux
	#undef IS_LINUX
	#define IS_LINUX 1
#elifdef __APPLE__
	#undef IS_APPLE
	#define IS_APPLE 1
#else
	#error "Azoth Debug does not recognize this system"
#endif

#endif
