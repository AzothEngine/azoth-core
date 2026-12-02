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

#include "azoth/core/memory/tagged_heap.hpp"

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/memory/alloc.hpp"
#include "azoth/core/profiling.hpp"

#include <atomic>
#include <bit>
#include <cstddef>
#include <limits>
#include <mutex>
#include <span>

namespace azo
{
	namespace
	{
		// Block zero shares the region's address. Blocks need their own pool.
		[[maybe_unused]] constexpr const char * BlockPoolName	   = "tagged_heap blocks";
		[[maybe_unused]] constexpr const char * BytesInUsePlotName = "tagged_heap bytes in use";

		void configure_bytes_in_use_plot() AZO_NOEXCEPT
		{
			[[maybe_unused]] static const bool s_Configured = []
			{
				AZO_PROFILE_PLOT_CONFIG(BytesInUsePlotName, AZO_PROFILE_PLOT_FORMAT_MEMORY, true, true, 0xD9C04Au);

				return true;
			}();
		}
	} // namespace

	tagged_heap::tagged_heap(std::size_t blockCount, std::size_t blockSize) : m_blockSize(blockSize), m_blockCount(blockCount)
	{
		AZO_ENFORCE(blockCount != 0, "tagged_heap requires at least one block", blockCount);
		AZO_ENFORCE(blockSize != 0, "tagged_heap block size must be non-zero", blockSize);
		AZO_ENFORCE(std::has_single_bit(blockSize), "tagged_heap block size must be a power of two", blockSize);
		AZO_ENFORCE(blockCount <= (std::numeric_limits<std::size_t>::max)() / blockSize, "tagged_heap region size overflow", blockCount, blockSize);
		AZO_PROFILE_ZONE("tagged_heap create");
		AZO_PROFILE_ZONE_VALUE(blockCount * blockSize);

		// Aligning the region to the block size aligns every block.
		std::size_t const regionBytes	  = blockCount * blockSize;
		std::size_t const regionAlignment = blockSize;
		m_region						  = AlignedAlloc(regionBytes, regionAlignment);
		AZO_ENFORCE(m_region != nullptr, "tagged_heap region allocation failed", blockCount, blockSize);
		AZO_PROFILE_ALLOC_S(m_region, regionBytes, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, "tagged_heap");

		m_blockTags.assign(blockCount, FreeTag);
	}

	tagged_heap::~tagged_heap()
	{
		if (m_region != nullptr)
		{
			AZO_PROFILE_ZONE("tagged_heap destroy");
			[[maybe_unused]] std::span const region{ static_cast<std::byte *>(m_region), m_blockCount * m_blockSize };
			[[maybe_unused]] std::size_t index = 0;
			for (memory_tag const blockTag : m_blockTags)
			{
				if (blockTag != FreeTag)
				{
					AZO_PROFILE_FREE_S(region.subspan(index * m_blockSize, m_blockSize).data(), AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, BlockPoolName);
				}

				++index;
			}

			AZO_PROFILE_FREE_S(m_region, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, "tagged_heap");
			aligned_free(m_region);
			m_region = nullptr;
		}
	}

	tagged_heap::block tagged_heap::allocate_block(memory_tag tag)
	{
		AZO_ENFORCE(tag != FreeTag, "tagged_heap::allocate_block tag must not be the reserved free tag", tag);

		AZO_PROFILE_ZONE("tagged_heap allocate block");
		AZO_PROFILE_ZONE_VALUE(tag);

		std::scoped_lock const guard(m_lock);
		AZO_PROFILE_LOCK_MARK(m_lock);
		std::span const region{ static_cast<std::byte *>(m_region), m_blockCount * m_blockSize };
		std::size_t index = 0;
		for (memory_tag & blockTag : m_blockTags)
		{
			if (blockTag == FreeTag)
			{
				blockTag								 = tag;
				[[maybe_unused]] std::size_t const inUse = m_blocksInUse.fetch_add(1, std::memory_order_relaxed) + 1;

				tagged_heap::block block{};
				block.data	= region.subspan(index * m_blockSize, m_blockSize).data();
				block.size	= m_blockSize;
				block.index = index;

				AZO_PROFILE_ALLOC_S(block.data, m_blockSize, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, BlockPoolName);
				configure_bytes_in_use_plot();
				AZO_PROFILE_PLOT(BytesInUsePlotName, static_cast<std::int64_t>(inUse * m_blockSize));

				return block;
			}

			++index;
		}

		return {};
	}

	std::size_t tagged_heap::free_tag(memory_tag tag)
	{
		AZO_ENFORCE(tag != FreeTag, "tagged_heap::free_tag tag must not be the reserved free tag", tag);

		AZO_PROFILE_ZONE("tagged_heap free tag");
		AZO_PROFILE_ZONE_VALUE(tag);

		std::scoped_lock const guard(m_lock);
		AZO_PROFILE_LOCK_MARK(m_lock);
		[[maybe_unused]] std::span const region{ static_cast<std::byte *>(m_region), m_blockCount * m_blockSize };
		[[maybe_unused]] std::size_t index = 0;
		std::size_t freed				   = 0;
		for (memory_tag & blockTag : m_blockTags)
		{
			if (blockTag == tag)
			{
				blockTag = FreeTag;
				++freed;
				AZO_PROFILE_FREE_S(region.subspan(index * m_blockSize, m_blockSize).data(), AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, BlockPoolName);
			}

			++index;
		}

		[[maybe_unused]] std::size_t const inUse = m_blocksInUse.fetch_sub(freed, std::memory_order_relaxed) - freed;
		configure_bytes_in_use_plot();
		AZO_PROFILE_PLOT(BytesInUsePlotName, static_cast<std::int64_t>(inUse * m_blockSize));

		return freed;
	}

	std::size_t tagged_heap::blocks_with_tag(memory_tag tag)
	{
		AZO_PROFILE_ZONE("tagged_heap blocks with tag");
		AZO_PROFILE_ZONE_VALUE(tag);
		std::scoped_lock const guard(m_lock);
		AZO_PROFILE_LOCK_MARK(m_lock);
		std::size_t count = 0;
		for (memory_tag const owner : m_blockTags)
		{
			if (owner == tag)
			{
				++count;
			}
		}

		return count;
	}

	bool tagged_heap::block::valid() const AZO_NOEXCEPT
	{
		return data != nullptr;
	}

	std::size_t tagged_heap::block_count() const AZO_NOEXCEPT
	{
		return m_blockCount;
	}

	std::size_t tagged_heap::blocks_in_use() const AZO_NOEXCEPT
	{
		return m_blocksInUse.load(std::memory_order_relaxed);
	}

	std::size_t tagged_heap::blocks_free() const AZO_NOEXCEPT
	{
		return m_blockCount - blocks_in_use();
	}

	tagged_allocator::tagged_allocator(tagged_heap & heap, memory_tag tag) : m_heap(&heap), m_tag(tag)
	{
		AZO_ENFORCE(tag != tagged_heap::FreeTag, "tagged_allocator tag must not be the reserved free tag", tag);
	}

	void tagged_allocator::reset() AZO_NOEXCEPT
	{
		m_current	  = nullptr;
		m_blockSize	  = 0;
		m_offset	  = 0;
		m_blocksOwned = 0;
	}

	memory_tag tagged_allocator::tag() const AZO_NOEXCEPT
	{
		return m_tag;
	}

	std::size_t tagged_allocator::blocks_owned() const AZO_NOEXCEPT
	{
		return m_blocksOwned;
	}
} // namespace azo
