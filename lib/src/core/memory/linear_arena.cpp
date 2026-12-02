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

#include "azoth/core/memory/linear_arena.hpp"

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/profiling.hpp"

#include <cstddef>
#include <cstdint>

namespace azo
{
	linear_arena::linear_arena(std::size_t capacityBytes, std::size_t baseAlignment, const char * profilePool)
		: m_block(capacityBytes, baseAlignment),
		  m_profilePool(profilePool)
	{
	}

	linear_arena::~linear_arena()
	{
		discardProfilePool();
	}

	void linear_arena::reset() AZO_NOEXCEPT
	{
		discardProfilePool();
		m_block.reset();
	}

	void linear_arena::release() AZO_NOEXCEPT
	{
		discardProfilePool();
		m_block.release();
	}

	std::size_t linear_arena::capacity() const AZO_NOEXCEPT
	{
		return m_block.get_capacity();
	}

	std::size_t linear_arena::used() const AZO_NOEXCEPT
	{
		return m_block.get_used();
	}

	std::size_t linear_arena::remaining() const AZO_NOEXCEPT
	{
		return m_block.get_remaining();
	}

	bool linear_arena::owns(const void * pointer) const AZO_NOEXCEPT
	{
		return m_block.owns(pointer);
	}

	// NOLINTNEXTLINE(misc-unused-parameters,readability-convert-member-functions-to-static): the plot macro compiles out without a profiler.
	void linear_arena::trace_usage(const char * name) const AZO_NOEXCEPT
	{
		AZO_PROFILE_PLOT(name, static_cast<std::int64_t>(used()));
	}

	void linear_arena::discardProfilePool() const AZO_NOEXCEPT
	{
		if (m_profilePool != nullptr)
		{
			AZO_PROFILE_MEMORY_DISCARD_S(m_profilePool, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH);
		}
	}
} // namespace azo
