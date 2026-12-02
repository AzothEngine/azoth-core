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

#include "azoth/core/platform/user_state_dir.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/core/platform/env.hpp"
#include "azoth/core/platform/executable_path.hpp"
#include "azoth/core/profiling.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#ifndef AZOTH_DEV_BUILD
	#define AZOTH_DEV_BUILD 0
#endif

// Empty uses the executable name.
#ifndef AZOTH_CONFIG_PRODUCT_NAME
	#define AZOTH_CONFIG_PRODUCT_NAME ""
#endif

#if !AZOTH_OS_WINDOWS
	#include <pwd.h>
	#include <unistd.h>
#endif

namespace azo
{
	namespace
	{
		std::filesystem::path non_empty_env(std::string_view name)
		{
			const std::optional<std::string> value = azo::getenv(name);
			if (!value || value->empty())
			{
				return {};
			}

			return std::filesystem::path(std::u8string(value->begin(), value->end()));
		}

#if !AZOTH_OS_WINDOWS
		std::filesystem::path home_dir()
		{
			std::filesystem::path home = non_empty_env("HOME");
			if (!home.empty())
			{
				return home;
			}

			const passwd * entry = getpwuid(getuid()); // NOLINT(concurrency-mt-unsafe): fallback only when HOME is unset.
			if (entry == nullptr || entry->pw_dir == nullptr || *entry->pw_dir == '\0')
			{
				return {};
			}

			return { entry->pw_dir };
		}
#endif
	} // namespace

	std::filesystem::path user_state_dir()
	{
		AZO_PROFILE_ZONE("platform::user_state_dir");
		std::filesystem::path pinned = non_empty_env("AZOTH_STATE_DIR");

		if (pinned.is_absolute())
		{
			return pinned;
		}

#if AZOTH_OS_WINDOWS
		const std::filesystem::path base = non_empty_env("LOCALAPPDATA");
		return base.empty() ? base : base / "azoth";
#elif AZOTH_OS_APPLE
		const std::filesystem::path home = home_dir();
		return home.empty() ? home : home / "Library" / "Application Support" / "azoth";
#else
		const std::filesystem::path state = non_empty_env("XDG_STATE_HOME");
		if (state.is_absolute())
		{
			return state / "azoth";
		}

		const std::filesystem::path home = home_dir();
		return home.empty() ? home : home / ".local" / "state" / "azoth";
#endif
	}

	std::filesystem::path application_state_dir()
	{
		AZO_PROFILE_ZONE("platform::application_state_dir");

		return application_state_dir(user_state_dir(), AZOTH_CONFIG_PRODUCT_NAME, executable_path());
	}

	std::filesystem::path application_state_dir(const std::filesystem::path & stateDir, std::string_view productName, const std::filesystem::path & executable)
	{
		const std::filesystem::path name = productName.empty() ? executable.stem() : std::filesystem::path(productName);

		return stateDir.empty() || name.empty() ? std::filesystem::path() : stateDir / name;
	}

	build_layout current_build_layout() AZO_NOEXCEPT
	{
#if AZOTH_DEV_BUILD
		return build_layout::eDevelopment;
#else
		return build_layout::ePackaged;
#endif
	}

	std::filesystem::path writable_path(
		build_layout layout, const std::filesystem::path & stateDir, const std::filesystem::path & devPath, const std::filesystem::path & stateRelative)
	{
		if (layout == build_layout::eDevelopment)
		{
			return devPath;
		}

		return stateDir.empty() ? stateDir : stateDir / stateRelative;
	}

	std::filesystem::path writable_path(const std::filesystem::path & devPath, const std::filesystem::path & stateRelative)
	{
		AZO_PROFILE_ZONE("platform::writable_path");
		const build_layout layout = current_build_layout();

		return writable_path(layout, layout == build_layout::ePackaged ? application_state_dir() : std::filesystem::path(), devPath, stateRelative);
	}
} // namespace azo
