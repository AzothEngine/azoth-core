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

#include <cstdint>
#include <limits>

namespace azo
{
	inline constexpr std::uint32_t InvalidHandleIndex = (std::numeric_limits<std::uint32_t>::max)();

	template <class>
	struct handle final
	{
		std::uint32_t index		 = InvalidHandleIndex;
		std::uint32_t generation = 0;

		/**
		 * \brief True for a non-sentinel index. Does not prove the object is alive.
		 */
		[[nodiscard]] constexpr bool is_valid() const AZO_NOEXCEPT
		{
			return index != InvalidHandleIndex;
		}

		[[nodiscard]] friend constexpr bool operator==(handle lhs, handle rhs) AZO_NOEXCEPT = default;
	};
} // namespace azo
