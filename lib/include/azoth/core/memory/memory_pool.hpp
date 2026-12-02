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
#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/sanitizers.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/memory/alloc.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/bit_vector.hpp"
#include "azoth/core/stl/bits.hpp"
#include "azoth/core/stl/vector.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <new>
#include <span>
#include <type_traits>
#include <utility>

namespace azo
{
	namespace detail_memory
	{
		inline constexpr bool PoolFillPoison =
#if AZOTH_ASAN_ENABLED || defined(NDEBUG)
			false;
#else
			true;
#endif

		inline constexpr std::uint8_t PoolFreeByte	= 0xFEu;
		inline constexpr std::uint8_t PoolCleanByte = 0xCDu;
	} // namespace detail_memory

	struct null_lock
	{
		void lock() AZO_NOEXCEPT {}

		static bool try_lock() AZO_NOEXCEPT
		{
			return true;
		}

		void unlock() AZO_NOEXCEPT {}
	};

	template <typename LockPolicy = spin_lock>
	class basic_memory_pool
	{
	public:
		struct block_size
		{
			std::size_t value;
		};

		struct alignment
		{
			std::size_t value;
		};

		struct blocks_per_page
		{
			std::size_t value;
		};

		/**
		 * \brief Zero means no page limit.
		 */
		struct max_pages
		{
			std::size_t value;
		};

		/**
		 * \brief Pages are allocated on demand.
		 */
		explicit basic_memory_pool(block_size blockSize, basic_memory_pool::alignment alignment, blocks_per_page blocksPerPage,
			max_pages maxPages = max_pages{ 0 }, const char * debugName = nullptr)
			: m_blockSize(blockSize.value),
			  m_alignment((alignment.value != 0u) ? alignment.value : alignof(std::max_align_t)),
			  m_blocksPerPage(blocksPerPage.value),
			  m_maxPages(maxPages.value),
			  m_debugName(debugName)
		{
			AZO_ENFORCE(m_blockSize > 0, "memory_pool blockSize must be non-zero", m_blockSize);
			AZO_ENFORCE(m_blocksPerPage > 0, "memory_pool blocksPerPage must be non-zero", m_blocksPerPage);
			AZO_ENFORCE(std::has_single_bit(m_alignment), "memory_pool alignment must be a power of two", m_alignment);
			AZO_ENFORCE(m_alignment >= sizeof(void *), "memory_pool alignment must be at least sizeof(void*)", m_alignment);
			AZO_ENFORCE(m_blockSize >= sizeof(free_block), "memory_pool blockSize must be >= sizeof(free_block)", m_blockSize, sizeof(free_block));

			m_blockStride	= align_up(m_blockSize, m_alignment);
			m_pageSizeBytes = m_blockStride * m_blocksPerPage;
		}

		basic_memory_pool(basic_memory_pool const &)			 = delete;
		basic_memory_pool & operator=(basic_memory_pool const &) = delete;

		basic_memory_pool(basic_memory_pool && other) AZO_NOEXCEPT
		{
			std::scoped_lock<LockPolicy> const lock(other.m_mutex);
			moveFrom(other);
		}

		basic_memory_pool & operator=(basic_memory_pool && other) AZO_NOEXCEPT
		{
			if (this == &other)
			{
				return *this;
			}

			std::scoped_lock const lock(m_mutex, other.m_mutex);

			destroyPages();
			moveFrom(other);

			return *this;
		}

		/**
		 * \brief Releases every page without destroying objects. Asserts if allocations remain.
		 */
		~basic_memory_pool() AZO_NOEXCEPT
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);
			destroyPages();
		}

		/**
		 * \brief Returns nullptr if the pool cannot grow.
		 */
		[[nodiscard]] void * allocate()
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);

			if (m_freeList == nullptr)
			{
				if (!growLocked())
				{
					return nullptr;
				}
			}

			free_block * block = m_freeList;
			m_freeList		   = block->next;

			auto * const userPtr = reinterpret_cast<std::uint8_t *>(block); // NOLINT(*-pro-type-reinterpret-cast)
			handOut(blockSpan(userPtr, m_blockSize));

			++m_liveBlocks;
			m_peakLiveBlocks = (std::max)(m_liveBlocks, m_peakLiveBlocks);

			AZO_PROFILE_ALLOC_S(userPtr, m_blockSize, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, poolName());

			return userPtr;
		}

		/**
		 * \brief Frees a block by its start address. Debug builds reject foreign or interior pointers and double frees.
		 */
		void deallocate(void * ptr)
		{
			if (ptr == nullptr)
			{
				return;
			}

			std::scoped_lock<LockPolicy> const lock(m_mutex);

#ifndef NDEBUG
			AZO_ENFORCE(ownsLocked(ptr), "pointer does not belong to this memory_pool", ptr, m_blockSize, m_pageSizeBytes);
			AZO_ENFORCE(!isOnFreeListLocked(ptr), "memory_pool double free", ptr, m_blockSize, poolName());
#endif

			AZO_PROFILE_FREE_S(ptr, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, poolName());

			auto * const blockBytes = static_cast<std::uint8_t *>(ptr);
			reclaim(blockSpan(blockBytes, m_blockSize));

			auto * block = reinterpret_cast<free_block *>(blockBytes); // NOLINT(*-pro-type-reinterpret-cast)
			block->next	 = m_freeList;
			m_freeList	 = block;

			AZO_ENFORCE(m_liveBlocks > 0, "memory_pool live block underflow", m_liveBlocks);
			--m_liveBlocks;
		}

		/**
		 * \brief T must fit the pool's block size and alignment.
		 */
		template <typename T, typename... Args>
		[[nodiscard]] T * make(Args &&... args)
		{
			static_assert(!std::is_array_v<T>, "memory_pool::make does not support arrays");
			AZO_ENFORCE(sizeof(T) <= m_blockSize, "memory_pool::make sizeof(T) must be <= blockSize", sizeof(T), m_blockSize);
			AZO_ENFORCE(alignof(T) <= m_alignment, "memory_pool::make alignof(T) must be <= pool alignment", alignof(T), m_alignment);

			void * const memory = allocate();

			return (memory != nullptr) ? new (memory) T(AZO_FWD(args)...) : nullptr;
		}

		template <typename T>
		void destroy(T * object)
		{
			if (object == nullptr)
			{
				return;
			}

			object->~T();
			deallocate(static_cast<void *>(object));
		}

		/**
		 * \brief Frees every block without calling destructors. Outstanding pointers become invalid.
		 */
		void reset() AZO_NOEXCEPT
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);
			traceLiveBlocksFreedLocked();
			rebuildFreeListLocked();
			m_liveBlocks = 0;
		}

		/**
		 * \brief Releases pages with no live blocks and returns how many.
		 */
		std::size_t release_empty_pages()
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);

			if (m_pages.empty())
			{
				return 0;
			}

			bit_vector isFree(m_pages.size() * m_blocksPerPage);
			for (free_block * node = m_freeList; node != nullptr; node = node->next)
			{
				std::size_t const global = globalBlockIndexLocked(node);
				if (global != npos)
				{
					isFree.set(global);
				}
			}

			azo::vector<std::uint8_t *> kept;
			kept.reserve(m_pages.size());
			m_freeList				  = nullptr;
			std::size_t releasedPages = 0;

			std::size_t pageIndex = 0;
			for (std::uint8_t * page : m_pages)
			{
				std::size_t const base = pageIndex * m_blocksPerPage;
				++pageIndex;

				std::size_t freeInPage = 0;
				for (std::size_t i = 0; i < m_blocksPerPage; ++i)
				{
					freeInPage += isFree.test(base + i) ? 1u : 0u;
				}

				if (freeInPage == m_blocksPerPage)
				{
					AZO_PROFILE_FREE_S(page, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, PagePoolName);
					sanitizer::unpoison_memory(page, m_pageSizeBytes);
					aligned_free(static_cast<void *>(page));
					++releasedPages;
					continue;
				}

				kept.push_back(page);
				byte_span const pageSpan{ page, m_pageSizeBytes };
				for (std::size_t i = 0; i < m_blocksPerPage; ++i)
				{
					if (!isFree.test(base + i))
					{
						continue;
					}

					pushBlockLocked(pageSpan.subspan(i * m_blockStride, m_blockSize));
				}
			}

			m_pages = std::move(kept);

			return releasedPages;
		}

		[[nodiscard]] std::size_t block_size_bytes() const AZO_NOEXCEPT
		{
			return m_blockSize;
		}

		[[nodiscard]] std::size_t live_blocks() const AZO_NOEXCEPT
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);

			return m_liveBlocks;
		}

		[[nodiscard]] std::size_t peak_live_blocks() const AZO_NOEXCEPT
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);

			return m_peakLiveBlocks;
		}

		[[nodiscard]] std::size_t page_count() const AZO_NOEXCEPT
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);

			return m_pages.size();
		}

		[[nodiscard]] std::size_t capacity_blocks() const AZO_NOEXCEPT
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);

			return m_pages.size() * m_blocksPerPage;
		}

		[[nodiscard]] std::size_t capacity_bytes() const AZO_NOEXCEPT
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);

			return m_pages.size() * m_pageSizeBytes;
		}

		void trace_usage([[maybe_unused]] const char * name) const AZO_NOEXCEPT
		{
			std::scoped_lock<LockPolicy> const lock(m_mutex);
			AZO_PROFILE_PLOT((name != nullptr) ? name : poolName(), static_cast<std::int64_t>(m_liveBlocks));
		}

		/**
		 * \brief Returns true if ptr is the start of a block here. The block may be free.
		 */
		[[nodiscard]] bool owns(void * ptr) const AZO_NOEXCEPT
		{
			if (ptr == nullptr)
			{
				return false;
			}

			std::scoped_lock<LockPolicy> const lock(m_mutex);

			return ownsLocked(ptr);
		}

	private:
		struct free_block
		{
			free_block * next;
		};

		static_assert(sizeof(free_block) == sizeof(void *));
		static_assert(alignof(free_block) == alignof(void *));

		static constexpr std::size_t npos = static_cast<std::size_t>(-1); // NOLINT(readability-identifier-naming): mirrors std::string::npos

		// Page allocations are profiled separately from per-block allocations.
		static constexpr const char * PagePoolName = "memory_pool pages";

		using byte_span		  = std::span<std::uint8_t>;
		using const_byte_span = std::span<const std::uint8_t>;

		static byte_span blockSpan(std::uint8_t * ptr, std::size_t size) AZO_NOEXCEPT
		{
			return { ptr, size };
		}

		static std::size_t headerSize(std::size_t blockSize) AZO_NOEXCEPT
		{
			return (blockSize < sizeof(free_block)) ? blockSize : sizeof(free_block);
		}

		[[nodiscard]] const char * poolName() const AZO_NOEXCEPT
		{
			return (m_debugName != nullptr) ? m_debugName : "memory_pool";
		}

		// Poison the free payload but keep free_block::next accessible.
		static void reclaim(byte_span block) AZO_NOEXCEPT
		{
			std::size_t const header = headerSize(block.size());
			sanitizer::unpoison_memory(block.data(), header);

			if (block.size() <= header)
			{
				return;
			}

			auto payload = block.subspan(header);
			if constexpr (detail_memory::PoolFillPoison)
			{
				std::memset(payload.data(), detail_memory::PoolFreeByte, payload.size());
			}

			sanitizer::poison_memory(payload.data(), payload.size());
		}

		// Fill-pattern builds check freed storage for writes before reuse.
		static void handOut(byte_span block) AZO_NOEXCEPT
		{
			sanitizer::unpoison_memory(block.data(), block.size());

			if constexpr (detail_memory::PoolFillPoison)
			{
				std::size_t const header = headerSize(block.size());
				if (block.size() > header)
				{
					auto payload	  = block.subspan(header);
					bool const intact = std::all_of(payload.begin(),
						payload.end(),
						[](std::uint8_t byte)
						{
							return byte == detail_memory::PoolFreeByte;
						});
					AZO_ENFORCE(intact, "memory_pool use-after-free: a freed block was written before reuse", static_cast<void *>(block.data()));
					std::memset(payload.data(), detail_memory::PoolCleanByte, payload.size());
				}
			}
		}

		// Helpers with the Locked suffix require the caller to hold the pool lock.
		void pushBlockLocked(byte_span blockSpan) AZO_NOEXCEPT
		{
			auto * block = reinterpret_cast<free_block *>(blockSpan.data()); // NOLINT(*-pro-type-reinterpret-cast)
			block->next	 = m_freeList;
			m_freeList	 = block;
			reclaim(blockSpan);
		}

		void threadPageLocked(std::uint8_t * page) AZO_NOEXCEPT
		{
			byte_span const pageSpan{ page, m_pageSizeBytes };
			for (std::size_t i = 0; i < m_blocksPerPage; ++i)
			{
				std::size_t const offset = i * m_blockStride;
				AZO_ENFORCE(offset + m_blockSize <= m_pageSizeBytes, "memory_pool block out of bounds", offset, m_blockSize, m_pageSizeBytes);
				pushBlockLocked(pageSpan.subspan(offset, m_blockSize));
			}
		}

		void rebuildFreeListLocked() AZO_NOEXCEPT
		{
			m_freeList = nullptr;

			for (std::uint8_t * page : m_pages)
			{
				threadPageLocked(page);
			}
		}

		bool growLocked()
		{
			if (m_maxPages != 0 && m_pages.size() >= m_maxPages)
			{
				return false;
			}

			auto * page = static_cast<std::uint8_t *>(AlignedAlloc(m_pageSizeBytes, m_alignment));
			if (page == nullptr)
			{
				return false;
			}

			m_pages.push_back(page);
			AZO_PROFILE_ALLOC_S(page, m_pageSizeBytes, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, PagePoolName);
			threadPageLocked(page);

			return true;
		}

		// NOLINTNEXTLINE(readability-convert-member-functions-to-static): the body compiles out without a profiler.
		void traceLiveBlocksFreedLocked() const AZO_NOEXCEPT
		{
#if defined(AZOTH_CONFIG_ENABLE_TRACY) || defined(AZOTH_CONFIG_ENABLE_APPLE_SIGNPOSTS)
			if (m_liveBlocks == 0)
			{
				return;
			}

			std::size_t const blockCount = m_pages.size() * m_blocksPerPage;
			// If this allocation fails each block walks the free list instead.
			std::unique_ptr<bool[]> const freeMarks(new (std::nothrow) bool[blockCount]());
			std::span<bool> const isFree{ freeMarks.get(), freeMarks != nullptr ? blockCount : 0 };
			if (freeMarks != nullptr)
			{
				for (free_block * node = m_freeList; node != nullptr; node = node->next)
				{
					std::size_t const global = globalBlockIndexLocked(node);
					if (global != npos)
					{
						at(isFree, global) = true;
					}
				}
			}

			std::size_t pageIndex = 0;
			for (std::uint8_t * page : m_pages)
			{
				std::size_t const base = pageIndex * m_blocksPerPage;
				++pageIndex;

				byte_span const pageSpan{ page, m_pageSizeBytes };
				for (std::size_t i = 0; i < m_blocksPerPage; ++i)
				{
					std::uint8_t * const block = pageSpan.subspan(i * m_blockStride, m_blockSize).data();
					bool const free			   = freeMarks != nullptr ? at(isFree, base + i) : isOnFreeListLocked(block);
					if (!free)
					{
						AZO_PROFILE_FREE_S(block, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, poolName());
					}
				}
			}
#endif
		}

		// Caller must hold the pool lock.
		void destroyPages() AZO_NOEXCEPT
		{
			AZO_ENFORCE(m_liveBlocks == 0, "memory_pool destroyed with live allocations (leak)", m_liveBlocks, m_blockSize, poolName());
			traceLiveBlocksFreedLocked();
			for (std::uint8_t * page : m_pages)
			{
				if (page == nullptr)
				{
					continue;
				}

				AZO_PROFILE_FREE_S(page, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, PagePoolName);
				sanitizer::unpoison_memory(page, m_pageSizeBytes);
				aligned_free(static_cast<void *>(page));
			}

			m_pages.clear();
			m_freeList		 = nullptr;
			m_liveBlocks	 = 0;
			m_peakLiveBlocks = 0;
		}

		// Construction locks the source and assignment locks both pools, leaving the source empty.
		void moveFrom(basic_memory_pool & other) AZO_NOEXCEPT
		{
			m_pages			 = std::move(other.m_pages);
			m_freeList		 = other.m_freeList;
			m_blockSize		 = other.m_blockSize;
			m_blockStride	 = other.m_blockStride;
			m_alignment		 = other.m_alignment;
			m_blocksPerPage	 = other.m_blocksPerPage;
			m_pageSizeBytes	 = other.m_pageSizeBytes;
			m_maxPages		 = other.m_maxPages;
			m_liveBlocks	 = other.m_liveBlocks;
			m_peakLiveBlocks = other.m_peakLiveBlocks;
			m_debugName		 = other.m_debugName;

			other.m_freeList	   = nullptr;
			other.m_liveBlocks	   = 0;
			other.m_peakLiveBlocks = 0;
		}

		bool ownsLocked(void * ptr) const AZO_NOEXCEPT
		{
			auto const target = std::bit_cast<std::uintptr_t>(ptr);

			return std::ranges::any_of(m_pages,
				[&](const std::uint8_t * page) AZO_NOEXCEPT
				{
					auto const begin		 = std::bit_cast<std::uintptr_t>(page);
					std::uintptr_t const end = begin + m_pageSizeBytes;
					if (target < begin || target >= end)
					{
						return false;
					}

					std::size_t const offset = target - begin;
					return (offset % m_blockStride == 0) && (offset + m_blockSize <= m_pageSizeBytes);
				});
		}

		[[maybe_unused]] bool isOnFreeListLocked(void * ptr) const AZO_NOEXCEPT
		{
			for (free_block * node = m_freeList; node != nullptr; node = node->next)
			{
				if (static_cast<void *>(node) == ptr)
				{
					return true;
				}
			}

			return false;
		}

		std::size_t globalBlockIndexLocked(const void * ptr) const AZO_NOEXCEPT
		{
			auto const target = std::bit_cast<std::uintptr_t>(ptr);

			std::size_t pageIndex = 0;
			for (std::uint8_t * const page : m_pages)
			{
				auto const begin		 = std::bit_cast<std::uintptr_t>(page);
				std::uintptr_t const end = begin + m_pageSizeBytes;
				std::size_t const base	 = pageIndex * m_blocksPerPage;
				++pageIndex;

				if (target < begin || target >= end)
				{
					continue;
				}

				std::size_t const offset = target - begin;
				return base + (offset / m_blockStride);
			}

			return npos;
		}

		azo::vector<std::uint8_t *> m_pages;
		free_block * m_freeList{ nullptr };

		std::size_t m_blockSize{ 0 };
		std::size_t m_blockStride{ 0 };
		std::size_t m_alignment{ alignof(std::max_align_t) };
		std::size_t m_blocksPerPage{ 0 };
		std::size_t m_pageSizeBytes{ 0 };
		std::size_t m_maxPages{ 0 };

		std::size_t m_liveBlocks{ 0 };
		std::size_t m_peakLiveBlocks{ 0 };

		const char * m_debugName{ nullptr };

		mutable LockPolicy m_mutex;
	};

	using memory_pool				  = basic_memory_pool<spin_lock>;
	using single_threaded_memory_pool = basic_memory_pool<null_lock>;

	template <typename T, typename LockPolicy = spin_lock>
	class typed_memory_pool
	{
		using pool = basic_memory_pool<LockPolicy>;

	public:
		explicit typed_memory_pool(std::size_t blocksPerPage, std::size_t maxPages = 0, const char * debugName = nullptr)
			: m_pool(typename pool::block_size{ (std::max)(sizeof(T), sizeof(void *)) }, typename pool::alignment{ (std::max)(alignof(T), alignof(void *)) },
				  typename pool::blocks_per_page{ blocksPerPage }, typename pool::max_pages{ maxPages }, debugName)
		{
		}

		typed_memory_pool(typed_memory_pool const &)			 = delete;
		typed_memory_pool & operator=(typed_memory_pool const &) = delete;

		typed_memory_pool(typed_memory_pool &&) AZO_NOEXCEPT			 = default;
		typed_memory_pool & operator=(typed_memory_pool &&) AZO_NOEXCEPT = default;

		~typed_memory_pool() = default;

		[[nodiscard]] T * allocate()
		{
			return static_cast<T *>(m_pool.allocate());
		}

		void deallocate(T * ptr)
		{
			m_pool.deallocate(static_cast<void *>(ptr));
		}

		template <typename... Args>
		[[nodiscard]] T * make(Args &&... args)
		{
			return m_pool.template make<T>(AZO_FWD(args)...);
		}

		void destroy(T * ptr)
		{
			m_pool.destroy(ptr);
		}

		void reset() AZO_NOEXCEPT
		{
			m_pool.reset();
		}

		std::size_t release_empty_pages()
		{
			return m_pool.release_empty_pages();
		}

		[[nodiscard]] std::size_t block_size_bytes() const AZO_NOEXCEPT
		{
			return m_pool.block_size_bytes();
		}

		[[nodiscard]] std::size_t live_blocks() const AZO_NOEXCEPT
		{
			return m_pool.live_blocks();
		}

		[[nodiscard]] std::size_t peak_live_blocks() const AZO_NOEXCEPT
		{
			return m_pool.peak_live_blocks();
		}

		[[nodiscard]] std::size_t page_count() const AZO_NOEXCEPT
		{
			return m_pool.page_count();
		}

		[[nodiscard]] std::size_t capacity_blocks() const AZO_NOEXCEPT
		{
			return m_pool.capacity_blocks();
		}

		[[nodiscard]] std::size_t capacity_bytes() const AZO_NOEXCEPT
		{
			return m_pool.capacity_bytes();
		}

		void trace_usage(const char * name) const AZO_NOEXCEPT
		{
			m_pool.trace_usage(name);
		}

		[[nodiscard]] bool owns(T * ptr) const AZO_NOEXCEPT
		{
			return m_pool.owns(static_cast<void *>(ptr));
		}

	private:
		pool m_pool;
	};

	template <typename T>
	using single_threaded_typed_memory_pool = typed_memory_pool<T, null_lock>;
} // namespace azo
