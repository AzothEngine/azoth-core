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

#include <cstddef>

namespace azo
{
	/**
	 * \brief Makes a memory range inaccessible.
	 */
	AZO_CORE_API void memory_guard(void * memory, std::size_t bytes);

	/**
	 * \brief Makes the range read/write whatever its earlier protection. Asserts on failure.
	 */
	AZO_CORE_API void memory_guard_release(void * memory, std::size_t bytes);

	AZO_CORE_API std::size_t system_page_size();

	/**
	 * \brief Allocates a nonzero size at a power-of-two alignment. Asserts on failure. Free with aligned_free.
	 */
	AZO_CORE_API void * AlignedAlloc(std::size_t size, std::size_t alignment);

	/**
	 * \brief Releases memory from AlignedAlloc. Accepts nullptr.
	 */
	AZO_CORE_API void aligned_free(void * block);
} // namespace azo
