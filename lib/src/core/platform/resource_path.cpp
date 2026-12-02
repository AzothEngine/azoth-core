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

#include "azoth/core/platform/resource_path.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/core/platform/executable_path.hpp"
#include "azoth/core/platform/user_state_dir.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/vector.hpp"

#include <filesystem>
#include <system_error>

namespace azo
{
	namespace
	{
		template <typename Found>
		void walk_resource(const std::filesystem::path & relative, int maxDepth, Found found)
		{
			// An empty name would match the search directory itself.
			if (relative.empty())
			{
				return;
			}

			// A rooted path would replace the search directory.
			if (relative.has_root_path())
			{
				return;
			}

			AZO_PROFILE_ZONE("platform::find_resource");
			if (AZO_PROFILE_ZONE_IS_ACTIVE)
			// ReSharper disable once CppUnreachableCode
			{
				AZO_PROFILE_ZONE_TEXT_F("%s", relative.string().c_str());
			}

			// A negative depth still searches the executable directory.
			maxDepth = maxDepth < 0 ? 0 : maxDepth;

			std::error_code ec;
			std::filesystem::path dir = executable_path().parent_path();

#if AZOTH_OS_APPLE
			// App bundles keep data in Contents/Resources. Check it first.
			if (dir.filename() == "MacOS")
			{
				const std::filesystem::path resources = dir.parent_path() / "Resources" / relative;
				if (std::filesystem::exists(resources, ec) && !found(resources))
				{
					return;
				}
			}
#endif

			// Packaged builds never search outside the install directory.
			if (current_build_layout() == build_layout::ePackaged)
			{
				maxDepth = 0;
			}

			for (int depth = 0; depth <= maxDepth; ++depth)
			{
				const std::filesystem::path candidate = dir / relative;
				if (std::filesystem::exists(candidate, ec) && !found(candidate))
				{
					return;
				}

				const std::filesystem::path parent = dir.parent_path();

				// Root directories return themselves as their parent.
				if (parent.empty() || parent == dir)
				{
					break;
				}

				dir = parent;
			}
		}
	} // namespace

	std::filesystem::path find_resource(const std::filesystem::path & relative, int maxDepth)
	{
		std::filesystem::path first;
		walk_resource(relative,
			maxDepth,
			[&first](const std::filesystem::path & match)
			{
				first = match;
				return false;
			});

		return first;
	}

	azo::vector<std::filesystem::path> find_resources(const std::filesystem::path & relative, int maxDepth)
	{
		azo::vector<std::filesystem::path> matches;
		walk_resource(relative,
			maxDepth,
			[&matches](const std::filesystem::path & match)
			{
				matches.push_back(match);
				return true;
			});

		return matches;
	}

	std::filesystem::path asset_path(const std::filesystem::path & relative)
	{
		return find_resource(std::filesystem::path("assets") / relative);
	}

} // namespace azo
