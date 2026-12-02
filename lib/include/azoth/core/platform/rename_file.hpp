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
#include <system_error>

namespace azo
{
	enum class rename_mode : std::uint8_t
	{
		eReplace, //!< Replaces the destination in one step even if it is read only or open with delete sharing.
		eNoReplace, //!< Reports std::errc::file_exists for an existing name. The last POSIX fallback briefly exposes an empty destination.
	};

	enum class rename_durability : std::uint8_t
	{
		eCached, //!< The rename may still be in the file system cache on return.
		eDurable, //!< Requests write-through on Windows or a best-effort sync of the destination directory on POSIX.
	};

	namespace detail_platform
	{
		// Fallback order for rename_file_from.
		enum class rename_route : std::uint8_t
		{
			eNative, //!< Exclusive rename on POSIX and rename by handle on Windows.
			eFallback, //!< POSIX links then unlinks. Windows calls MoveFileExW after clearing a read only attribute.
			eLastResort, //!< POSIX claims the name with an empty file and renames over it. Windows has none.
		};

		[[nodiscard]] AZO_CORE_API std::error_code rename_file_from(rename_route first, const std::filesystem::path & from,
			const std::filesystem::path & to, rename_mode mode, rename_durability durability) AZO_NOEXCEPT;
	} // namespace detail_platform

	/**
	 * \brief Windows retries a blocked rename for about half a second, and POSIX fallbacks attempt to undo partial renames on failure.
	 */
	[[nodiscard]] AZO_CORE_API std::error_code rename_file(const std::filesystem::path & from, const std::filesystem::path & to, rename_mode mode,
		rename_durability durability = rename_durability::eCached) AZO_NOEXCEPT;
} // namespace azo
