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

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"

#include <cstdint>
#include <filesystem>
#include <string_view>

namespace azo
{
	enum class build_layout : std::uint8_t
	{
		eDevelopment,
		ePackaged, //!< Resource lookup skips the parent-directory search.
	};

	/**
	 * \brief The azoth state folder or an absolute AZOTH_STATE_DIR. Creates nothing and is empty if no base is available.
	 */
	[[nodiscard]] AZO_CORE_API std::filesystem::path user_state_dir();

	/**
	 * \brief user_state_dir() / AZOTH_CONFIG_PRODUCT_NAME. An empty name means the executable name.
	 */
	[[nodiscard]] AZO_CORE_API std::filesystem::path application_state_dir();

	/**
	 * \brief stateDir / productName (the stem of executable if productName is empty). Empty if either part is.
	 */
	[[nodiscard]] AZO_CORE_API std::filesystem::path application_state_dir(
		const std::filesystem::path & stateDir, std::string_view productName, const std::filesystem::path & executable);

	/**
	 * \brief eDevelopment if built with AZOTH_DEV_BUILD=1. find_resource and writable_path follow it.
	 */
	[[nodiscard]] AZO_CORE_API build_layout current_build_layout() AZO_NOEXCEPT;

	/**
	 * \brief devPath in a development layout. Otherwise stateDir / stateRelative or empty if stateDir is empty.
	 */
	[[nodiscard]] AZO_CORE_API std::filesystem::path writable_path(
		build_layout layout, const std::filesystem::path & stateDir, const std::filesystem::path & devPath, const std::filesystem::path & stateRelative);

	/**
	 * \brief Where run-time state goes (under application_state_dir() when packaged). Creates nothing.
	 */
	[[nodiscard]] AZO_CORE_API std::filesystem::path writable_path(const std::filesystem::path & devPath, const std::filesystem::path & stateRelative);
} // namespace azo
