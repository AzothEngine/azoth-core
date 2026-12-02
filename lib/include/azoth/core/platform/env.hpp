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

#include "azoth/base/config/platform.hpp"
#include "azoth/core/export/api.hpp"

#include <charconv>
#include <concepts>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace azo
{
	// These calls share one lock. Code that reads or writes the environment another way can still race them.

	/**
	 * \brief An owned copy of the variable. nullopt if it is unset or the name is empty or holds '=' or '\0'. Empty means set but empty.
	 */
	[[nodiscard]] AZO_CORE_API std::optional<std::string> getenv(std::string_view name);

	/**
	 * \brief getenv in a build with AZOTH_DEV_BUILD. Otherwise nullopt without reading the environment.
	 */
	[[nodiscard]] AZO_CORE_API std::optional<std::string> getdevenv(std::string_view name);

	/**
	 * \brief fallback if the variable is unset or empty. False for 0 or false or off or no in any case. True otherwise.
	 */
	[[nodiscard]] AZO_CORE_API bool getenv_flag(std::string_view name, bool fallback = false);

	/**
	 * \brief getenv_flag in a build with AZOTH_DEV_BUILD. Otherwise fallback without reading the environment.
	 */
	[[nodiscard]] AZO_CORE_API bool getdevenv_flag(std::string_view name, bool fallback = false);

	/**
	 * \brief Sets or overwrites the variable. False if the name is invalid or value holds '\0' or the platform refuses.
	 * On Windows a set but empty variable is invisible to CRT readers such as std::getenv.
	 */
	AZO_CORE_API bool setenv(std::string_view name, std::string_view value);

	/**
	 * \brief Removes the variable. True if it is unset afterwards.
	 */
	AZO_CORE_API bool unsetenv(std::string_view name);

	/**
	 * \brief setenv in a build with AZOTH_DEV_BUILD. Otherwise false without touching the environment.
	 */
	AZO_CORE_API bool setdevenv(std::string_view name, std::string_view value);

	/**
	 * \brief unsetenv in a build with AZOTH_DEV_BUILD. Otherwise false without touching the environment.
	 */
	AZO_CORE_API bool unsetdevenv(std::string_view name);

#if AZOTH_OS_WINDOWS
	using env_string = std::wstring;
#else
	using env_string = std::string;
#endif

	/**
	 * \brief A copy of every variable as one name=value entry in the platform's own encoding. nullopt if the read failed.
	 * Windows reads the process block in UTF-16. Its entries can start with '=' (the current folder of each drive).
	 * std::vector so a program built on base alone can call it. Engine code calls azo::getenv_entries instead.
	 */
	[[nodiscard]] AZO_CORE_API std::optional<std::vector<env_string>> copy_environment();

	namespace detail_platform
	{
		template <std::integral T>
		[[nodiscard]] std::optional<T> parse_env_number(const std::optional<std::string> & text)
		{
			T value{};
			if (!text || text->empty())
			{
				return std::nullopt;
			}

			const char * const end				= text->data() + text->size();
			const std::from_chars_result parsed = std::from_chars(text->data(), end, value);
			if (parsed.ec != std::errc{} || parsed.ptr != end)
			{
				return std::nullopt;
			}

			return value;
		}
	} // namespace detail_platform

	/**
	 * \brief The whole value as a decimal T. nullopt if unset or empty or out of range or not entirely a number.
	 */
	template <std::integral T>
	[[nodiscard]] std::optional<T> getenv_number(std::string_view name)
	{
		return detail_platform::parse_env_number<T>(azo::getenv(name));
	}

	/**
	 * \brief getenv_number in a build with AZOTH_DEV_BUILD. Otherwise nullopt without reading the environment.
	 */
	template <std::integral T>
	[[nodiscard]] std::optional<T> getdevenv_number(std::string_view name)
	{
		return detail_platform::parse_env_number<T>(azo::getdevenv(name));
	}
} // namespace azo
