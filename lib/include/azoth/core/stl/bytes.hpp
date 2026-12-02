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

#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

namespace azo
{
	[[nodiscard]] AZO_CORE_API std::span<const char> as_chars(std::span<const std::byte> bytes) AZO_NOEXCEPT;

	[[nodiscard]] AZO_CORE_API std::span<char> as_writable_chars(std::span<std::byte> bytes) AZO_NOEXCEPT;

	[[nodiscard]] AZO_CORE_API std::span<const unsigned char> as_uchars(std::span<const std::byte> bytes) AZO_NOEXCEPT;

	static_assert(std::is_same_v<std::uint8_t, unsigned char>);

	// C crypto libraries take uint8_t pointers and the engine passes std::byte.
	[[nodiscard]] AZO_CORE_API std::uint8_t * as_u8(std::byte * bytes) AZO_NOEXCEPT;

	[[nodiscard]] AZO_CORE_API const std::uint8_t * as_u8(const std::byte * bytes) AZO_NOEXCEPT;
} // namespace azo
