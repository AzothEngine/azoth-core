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
#include "azoth/core/platform/rename_file.hpp"
#include "azoth/core/platform/utf8_path.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>
#include <system_error>

namespace azo
{
	/**
	 * \brief Streams to a sibling .tmp that commit syncs and renames. Without commit the target is untouched.
	 */
	class AZO_CORE_API atomic_file_writer
	{
	public:
		atomic_file_writer()									   = default;
		atomic_file_writer(const atomic_file_writer &)			   = delete;
		atomic_file_writer & operator=(const atomic_file_writer &) = delete;
		atomic_file_writer(atomic_file_writer &&)				   = delete;
		atomic_file_writer & operator=(atomic_file_writer &&)	   = delete;
		~atomic_file_writer();

		/**
		 * \brief POSIX masks the requested permissions with the umask, and Windows ignores them.
		 */
		[[nodiscard]] std::error_code open(
			const std::filesystem::path & path, std::filesystem::perms permissions = std::filesystem::perms::owner_read | std::filesystem::perms::owner_write |
																					 std::filesystem::perms::group_read | std::filesystem::perms::others_read);

		[[nodiscard]] std::error_code write(std::span<const std::byte> bytes);

		/**
		 * \brief eNoReplace reports std::errc::file_exists for an existing target, and eCached skips explicit storage syncs.
		 */
		[[nodiscard]] std::error_code commit(rename_mode mode = rename_mode::eReplace, rename_durability durability = rename_durability::eDurable);

		void discard() AZO_NOEXCEPT;

	private:
		std::filesystem::path m_target;
		std::filesystem::path m_temporary;
		// POSIX descriptor or Windows HANDLE. -1 means closed.
		std::intptr_t m_native = -1;
	};

	/**
	 * \brief Replaces path by renaming a synced sibling .tmp. A failure leaves the target unchanged. A string path is UTF-8.
	 */
	[[nodiscard]] AZO_CORE_API bool write_file_atomic(const std::filesystem::path & path, std::span<const std::byte> bytes);
	[[nodiscard]] AZO_CORE_API bool write_file_atomic(const std::filesystem::path & path, std::span<const std::byte> bytes, std::error_code & error);

	template <utf8_path_text Text>
	[[nodiscard]] bool write_file_atomic(const Text & path, std::span<const std::byte> bytes)
	{
		return write_file_atomic(utf8_path(path), bytes);
	}
} // namespace azo
