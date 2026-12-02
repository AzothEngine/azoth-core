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

#include "azoth/core/memory/arena.hpp"

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/memory/arena_block.hpp"
#include "azoth/core/profiling.hpp"

#include <cstddef>
#include <vector>

namespace azo
{
	arena::arena(std::size_t blockSize, const char * profilePool) : m_blockSize(blockSize), m_profilePool(profilePool)
	{
		AZO_ENFORCE(blockSize != 0 && blockSize <= get_max_size(), "Arena invalid block size", blockSize);
	}

	arena::~arena()
	{
		release();
	}

	void arena::reset() AZO_NOEXCEPT
	{
		destroyObjects();
		discardProfilePool();

		for (auto & block : m_blocks)
		{
			block.reset();
		}

		m_currentBlock = 0;
	}

	void arena::release() AZO_NOEXCEPT
	{
		destroyObjects();
		discardProfilePool();
		std::vector<detail_memory::arena_block>{}.swap(m_blocks);
		std::vector<destructor_entry>{}.swap(m_destructors);
		m_currentBlock = 0;
	}

	std::size_t arena::get_block_count() const AZO_NOEXCEPT
	{
		return m_blocks.size();
	}

	std::size_t arena::get_bytes_allocated() const AZO_NOEXCEPT
	{
		std::size_t bytes = 0;
		for (const auto & block : m_blocks)
		{
			bytes += block.get_capacity();
		}

		return bytes;
	}

	std::size_t arena::get_bytes_used() const AZO_NOEXCEPT
	{
		std::size_t bytes = 0;
		for (const auto & block : m_blocks)
		{
			bytes += block.get_used();
		}

		return bytes;
	}

	void arena::destroyObjects() AZO_NOEXCEPT
	{
		while (!m_destructors.empty())
		{
			const destructor_entry entry = m_destructors.back();
			m_destructors.pop_back();
			entry.destroy(entry.object);
		}
	}

	void arena::discardProfilePool() const AZO_NOEXCEPT
	{
		if (m_profilePool != nullptr)
		{
			AZO_PROFILE_MEMORY_DISCARD_S(m_profilePool, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH);
		}
	}
} // namespace azo
