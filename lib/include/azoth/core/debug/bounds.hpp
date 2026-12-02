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

#include "azoth/base/attr/no_inline.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/core/debug/assert.hpp"

#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <span>

namespace azo
{
	namespace detail_bounds
	{
		template <class Bound>
		[[noreturn]] AZO_ATTR_NOINLINE void fail_index_check(std::size_t index, Bound bound, const char * message)
		{
			AZO_ENFORCE(index < bound, message, index, bound);
			std::abort();
		}
	} // namespace detail_bounds

	template <class Container>
	[[nodiscard]] constexpr decltype(auto) at(Container && values, std::size_t const index)
	{
		if (index >= std::size(values)) [[unlikely]]
		{
			detail_bounds::fail_index_check<decltype(std::size(values))>(index, std::size(values), "container index out of range");
		}

		// NOLINTNEXTLINE(*-pro-bounds-avoid-unchecked-container-access,*-pro-bounds-constant-array-index): This is the checked accessor.
		return AZO_FWD(values)[index];
	}

	template <class T, std::size_t Extent>
	[[nodiscard]] constexpr T & span_at(std::span<T, Extent> values, std::size_t const index)
	{
		const auto bound = values.size();
		if (index >= bound) [[unlikely]]
		{
			detail_bounds::fail_index_check(index, bound, "span index out of range");
		}

		return values[index]; // NOLINT(*-pro-bounds-avoid-unchecked-container-access)
	}
} // namespace azo
