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

#include "azoth/core/atomic/spin_lock.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/bits.hpp"
#include "azoth/core/stl/memory_resource.hpp"
#include "azoth/core/stl/vector.hpp"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <span>
#include <type_traits>

namespace azo
{
	/**
	 * \brief Owner of a tagged-heap block. Zero marks free blocks.
	 */
	using memory_tag = std::uint64_t;

	/**
	 * \brief Reserves all blocks up front. allocate_block and free_tag scan under a spin lock and never allocate.
	 */
	class AZO_CORE_API tagged_heap
	{
	public:
		static constexpr std::size_t DefaultBlockSize = std::size_t{ 2 } * 1024 * 1024;

		static constexpr memory_tag FreeTag = 0;

		struct block
		{
			std::byte * data  = nullptr;
			std::size_t size  = 0;
			std::size_t index = 0;

			[[nodiscard]] AZO_CORE_API bool valid() const AZO_NOEXCEPT;
		};

		/**
		 * \brief blockSize must be a nonzero power of two.
		 */
		explicit tagged_heap(std::size_t blockCount, std::size_t blockSize = DefaultBlockSize);

		tagged_heap(tagged_heap const &)			 = delete;
		tagged_heap & operator=(tagged_heap const &) = delete;
		tagged_heap(tagged_heap &&)					 = delete;
		tagged_heap & operator=(tagged_heap &&)		 = delete;

		~tagged_heap();

		/**
		 * \brief Claims a block for tag (never FreeTag). Returns an invalid block if none are free.
		 */
		[[nodiscard]] block allocate_block(memory_tag tag);

		/**
		 * \brief Frees every block under tag and returns the count. Allocators holding those blocks must reset before reuse.
		 */
		std::size_t free_tag(memory_tag tag);

		[[nodiscard]] std::size_t block_size() const AZO_NOEXCEPT
		{
			return m_blockSize;
		}

		[[nodiscard]] std::size_t block_count() const AZO_NOEXCEPT;

		[[nodiscard]] std::size_t blocks_in_use() const AZO_NOEXCEPT;

		[[nodiscard]] std::size_t blocks_free() const AZO_NOEXCEPT;

		/**
		 * \brief Counts blocks under tag while holding the lock. FreeTag counts free blocks.
		 */
		[[nodiscard]] std::size_t blocks_with_tag(memory_tag tag);

	private:
		void * m_region			 = nullptr;
		std::size_t m_blockSize	 = 0;
		std::size_t m_blockCount = 0;

		AZO_PROFILE_LOCKABLE(spin_lock, m_lock, "tagged_heap blocks");
		azo::vector<memory_tag> m_blockTags;		 // guarded by m_lock
		std::atomic<std::size_t> m_blocksInUse{ 0 }; // written under m_lock and read without it
	};

	/**
	 * \brief Not thread-safe.
	 */
	class AZO_CORE_API tagged_allocator final : public memory_resource
	{
	public:
		AZO_CORE_API tagged_allocator(tagged_heap & heap, memory_tag tag);

		tagged_allocator(tagged_allocator const &)			   = delete;
		tagged_allocator & operator=(tagged_allocator const &) = delete;
		tagged_allocator(tagged_allocator &&)				   = delete;
		tagged_allocator & operator=(tagged_allocator &&)	   = delete;
		~tagged_allocator()									   = default;

		/**
		 * \brief Takes a new block when the current one is full. Asserts on exhaustion or a size above one block.
		 */
		[[nodiscard]] void * allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) AZO_NOEXCEPT override
		{
			AZO_ENFORCE(std::has_single_bit(alignment), "tagged_allocator::allocate alignment must be a power of two", alignment);
			size = (std::max)(size, std::size_t{ 1 });
			AZO_ENFORCE(alignment <= m_heap->block_size(), "tagged_allocator::allocate alignment exceeds block size", alignment, m_heap->block_size());

			if (void * const fromCurrent = bumpCurrent(size, alignment); fromCurrent != nullptr)
			{
				return fromCurrent;
			}

			AZO_ENFORCE(size <= m_heap->block_size(), "tagged_allocator::allocate request exceeds block size", size, m_heap->block_size());

			tagged_heap::block const block = m_heap->allocate_block(m_tag);
			AZO_ENFORCE(block.valid(), "tagged_allocator::allocate heap exhausted", size, m_heap->block_count());

			m_current	= block.data;
			m_blockSize = block.size;
			m_offset	= 0;
			++m_blocksOwned;

			return bumpCurrent(size, alignment);
		}

		void deallocate(void * /*pointer*/, std::size_t /*size*/, std::size_t /*alignment*/) AZO_NOEXCEPT override {}

		/**
		 * \brief Freeing the tag does not run the destructor.
		 */
		template <typename T, typename... Args>
		[[nodiscard]] T * make(Args &&... args)
		{
			static_assert(!std::is_array_v<T>, "Use allocate_array for arrays");
			void * const memory = allocate(sizeof(T), alignof(T));

			return (memory != nullptr) ? new (memory) T(AZO_FWD(args)...) : nullptr;
		}

		template <typename T>
		[[nodiscard]] T * allocate_array(std::size_t count)
		{
			AZO_ENFORCE(count != 0, "tagged_allocator::allocate_array count must be non-zero", count);
			AZO_ENFORCE(count <= (std::numeric_limits<std::size_t>::max)() / sizeof(T), "tagged_allocator::allocate_array size overflow", count, sizeof(T));
			void * const memory = allocate(sizeof(T) * count, alignof(T));

			return static_cast<T *>(memory);
		}

		/**
		 * \brief Drops the current block so the next allocation takes a new one. Call after free_tag.
		 */
		AZO_CORE_API void reset() AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API memory_tag tag() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t blocks_owned() const AZO_NOEXCEPT;

	private:
		[[nodiscard]] void * bumpCurrent(std::size_t size, std::size_t alignment) AZO_NOEXCEPT
		{
			if (m_current == nullptr)
			{
				return nullptr;
			}

			std::size_t const mask = alignment - 1;
			if (m_offset > (std::numeric_limits<std::size_t>::max)() - mask)
			{
				return nullptr;
			}

			std::size_t const aligned = align_up(m_offset, alignment);

			if (aligned > m_blockSize || size > m_blockSize - aligned)
			{
				return nullptr;
			}

			std::byte * const ptr = std::span<std::byte>{ m_current, m_blockSize }.subspan(aligned).data();
			m_offset			  = aligned + size;

			return ptr;
		}

		tagged_heap * m_heap	  = nullptr;
		memory_tag m_tag		  = tagged_heap::FreeTag;
		std::byte * m_current	  = nullptr;
		std::size_t m_blockSize	  = 0;
		std::size_t m_offset	  = 0;
		std::size_t m_blocksOwned = 0;
	};
} // namespace azo
