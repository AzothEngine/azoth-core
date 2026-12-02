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

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/memory/alloc.hpp"
#include "azoth/core/memory/frame_allocator.hpp"
#include "azoth/core/memory/linear_arena.hpp"
#include "azoth/core/memory/memory_pool.hpp"
#include "azoth/core/memory/mmap.hpp"
#include "azoth/core/stl/memory_resource.hpp"
#include "azoth/core/stl/vector.hpp"

#include "test_support/sync_order.hpp"
#include "test_support/temp_directory.hpp"

#include <gtest/gtest.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <ios>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#if AZOTH_OS_APPLE
	#include <fcntl.h>
	#include <malloc/malloc.h>
#endif

using namespace azo;

namespace
{

	struct widget
	{
		std::uint64_t a;
		double b;

		widget(std::uint64_t x, double y) : a(x), b(y) {}
	};

	struct linear_arena_lifetime
	{
		int * destroyed;

		explicit linear_arena_lifetime(int & count) : destroyed(&count) {}

		// The count needs each instance destroyed exactly once.
		linear_arena_lifetime(const linear_arena_lifetime &)			 = delete;
		linear_arena_lifetime(linear_arena_lifetime &&)					 = delete;
		linear_arena_lifetime & operator=(const linear_arena_lifetime &) = delete;
		linear_arena_lifetime & operator=(linear_arena_lifetime &&)		 = delete;

		~linear_arena_lifetime() AZO_NOEXCEPT
		{
			++*destroyed;
		}
	};

	TEST(MemoryPool, AllocateAlignsAndRecycles)
	{
		memory_pool pool(memory_pool::block_size{ 64 }, memory_pool::alignment{ 32 }, memory_pool::blocks_per_page{ 4 }, memory_pool::max_pages{ 0 }, "basic");

		void * a = pool.allocate();
		void * b = pool.allocate();
		ASSERT_NE(a, nullptr);
		ASSERT_NE(b, nullptr);
		EXPECT_NE(a, b);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(a) % 32, 0u);
		EXPECT_TRUE(pool.owns(a));
		EXPECT_FALSE(pool.owns(std::bit_cast<void *>(std::uintptr_t{ 0x1234 })));
		EXPECT_EQ(pool.live_blocks(), 2u);

		pool.deallocate(a);
		EXPECT_EQ(pool.allocate(), a); // the free list is LIFO
		EXPECT_EQ(pool.peak_live_blocks(), 2u);

		pool.deallocate(a);
		pool.deallocate(b);
		EXPECT_EQ(pool.live_blocks(), 0u);
	}

	TEST(MemoryPool, GrowsAndKeepsBlocksUnique)
	{
		memory_pool pool(memory_pool::block_size{ 16 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 8 }, memory_pool::max_pages{ 0 }, "grow");

		std::set<void *> seen;
		azo::vector<void *> live;
		for (int i = 0; i < 100; ++i)
		{
			void * p = pool.allocate();
			ASSERT_NE(p, nullptr);
			EXPECT_TRUE(seen.insert(p).second) << "block " << i << " aliases an earlier one";
			live.push_back(p);
		}

		EXPECT_EQ(pool.page_count(), 13u);
		EXPECT_EQ(pool.capacity_blocks(), 104u);
		EXPECT_EQ(pool.live_blocks(), 100u);

		for (void * p : live)
		{
			pool.deallocate(p);
		}

		EXPECT_EQ(pool.live_blocks(), 0u);
	}

	TEST(MemoryPool, MaxPagesCapReturnsNullInsteadOfAborting)
	{
		memory_pool pool(memory_pool::block_size{ 32 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 2 }, memory_pool::max_pages{ 1 }, "capped");

		void * a = pool.allocate();
		void * b = pool.allocate();
		ASSERT_NE(a, nullptr);
		ASSERT_NE(b, nullptr);
		EXPECT_EQ(pool.allocate(), nullptr);

		pool.deallocate(a);
		EXPECT_EQ(pool.allocate(), a);

		pool.deallocate(a);
		pool.deallocate(b);
	}

	TEST(MemoryPool, TypedNewConstructsAndDeletes)
	{
		typed_memory_pool<widget> pool(4, 0, "widgets");

		widget * w = pool.make(9u, 3.5);
		ASSERT_NE(w, nullptr);
		EXPECT_EQ(w->a, 9u);
		EXPECT_EQ(w->b, 3.5);
		EXPECT_EQ(pool.live_blocks(), 1u);

		pool.destroy(w);
		EXPECT_EQ(pool.live_blocks(), 0u);
	}

	TEST(MemoryPool, TypedWrapperHandlesTinyTypes)
	{
		// The wrapper must raise the block size and alignment of char to the minimum.
		typed_memory_pool<char> pool(8);
		char * p = pool.allocate();
		ASSERT_NE(p, nullptr);
		*p = 'x';
		pool.deallocate(p);
	}

	TEST(MemoryPool, ResetRecyclesWithoutFreeingPages)
	{
		memory_pool pool(memory_pool::block_size{ 16 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 4 }, memory_pool::max_pages{ 0 }, "reset");

		for (int i = 0; i < 10; ++i)
		{
			ASSERT_NE(pool.allocate(), nullptr);
		}

		std::size_t const pagesBefore = pool.page_count();

		pool.reset();
		EXPECT_EQ(pool.live_blocks(), 0u);
		EXPECT_EQ(pool.page_count(), pagesBefore);

		void * p = pool.allocate();
		EXPECT_NE(p, nullptr);
		pool.deallocate(p);
	}

	TEST(MemoryPool, ReleaseEmptyPagesFreesOnlyFullyFreePages)
	{
		memory_pool pool(memory_pool::block_size{ 16 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 2 }, memory_pool::max_pages{ 0 }, "shrink");

		azo::vector<void *> live;
		live.reserve(6);
		for (int i = 0; i < 6; ++i)
		{
			live.push_back(pool.allocate());
		}

		pool.deallocate(live.at(2)); // empties the middle page (blocks 2 and 3)
		pool.deallocate(live.at(3));

		EXPECT_EQ(pool.release_empty_pages(), 1u);
		EXPECT_EQ(pool.page_count(), 2u);
		EXPECT_EQ(pool.live_blocks(), 4u);

		for (int i : { 0, 1, 4, 5 })
		{
			const auto index = static_cast<std::size_t>(i);
			EXPECT_TRUE(pool.owns(live.at(index))) << "surviving block " << i << " should still be owned";
			*static_cast<std::uint64_t *>(live.at(index)) = static_cast<std::uint64_t>(i);
		}

		void * fresh = pool.allocate();
		EXPECT_NE(fresh, nullptr);

		for (int i : { 0, 1, 4, 5 })
		{
			pool.deallocate(live.at(static_cast<std::size_t>(i)));
		}

		pool.deallocate(fresh);
	}

	TEST(MemoryPool, SingleThreadedPolicyAllocatesWithoutLocking)
	{
		single_threaded_memory_pool pool(
			single_threaded_memory_pool::block_size{ 32 }, single_threaded_memory_pool::alignment{ 16 }, single_threaded_memory_pool::blocks_per_page{ 4 });
		void * a = pool.allocate();
		void * b = pool.allocate();
		ASSERT_NE(a, nullptr);
		ASSERT_NE(b, nullptr);
		EXPECT_TRUE(pool.owns(a));
		pool.deallocate(a);
		pool.deallocate(b);
		EXPECT_EQ(pool.live_blocks(), 0u);

		single_threaded_typed_memory_pool<widget> typed(4);
		widget * w = typed.make(7u, 1.5);
		ASSERT_NE(w, nullptr);
		EXPECT_EQ(w->a, 7u);
		typed.destroy(w);
	}

	TEST(MemoryPool, MovePreservesContents)
	{
		memory_pool src(memory_pool::block_size{ 16 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 4 }, memory_pool::max_pages{ 0 }, "moved");
		void * p = src.allocate();
		ASSERT_NE(p, nullptr);

		memory_pool dst(std::move(src));
		EXPECT_TRUE(dst.owns(p));
		EXPECT_EQ(dst.live_blocks(), 1u);
		dst.deallocate(p);
	}

	TEST(MemoryPool, OwnsRejectsInteriorPointers)
	{
		memory_pool pool(
			memory_pool::block_size{ 64 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 4 }, memory_pool::max_pages{ 0 }, "interior");
		void * const p = pool.allocate();
		ASSERT_NE(p, nullptr);
		EXPECT_TRUE(pool.owns(p));
		const std::span<std::uint8_t> block(static_cast<std::uint8_t *>(p), 64);
		EXPECT_FALSE(pool.owns(&azo::at(block, 1)));
		pool.deallocate(p);
	}

	TEST(MemoryPool, ReportsBlockAndCapacityBytes)
	{
		memory_pool pool(memory_pool::block_size{ 48 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 8 }, memory_pool::max_pages{ 0 }, "bytes");
		EXPECT_EQ(pool.block_size_bytes(), 48u);
		EXPECT_EQ(pool.capacity_bytes(), 0u); // no pages until the first allocation

		void * const p = pool.allocate();
		ASSERT_NE(p, nullptr);
		EXPECT_EQ(pool.capacity_blocks(), 8u);
		EXPECT_EQ(pool.capacity_bytes(), 48u * 8u); // The stride is already aligned.
		pool.deallocate(p);
	}

// The owner and double-free checks exist only in debug builds.
#ifndef NDEBUG
	TEST(MemoryPoolDeathTest, ForeignPointerIsRejected)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		memory_pool pool(
			memory_pool::block_size{ 64 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 4 }, memory_pool::max_pages{ 0 }, "foreign");
		int stackVar = 0;
		EXPECT_DEATH(pool.deallocate(&stackVar), "does not belong");
	}

	TEST(MemoryPoolDeathTest, DoubleFreeIsCaught)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		memory_pool pool(memory_pool::block_size{ 64 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 4 }, memory_pool::max_pages{ 0 }, "double");
		void * p = pool.allocate();
		pool.deallocate(p);
		EXPECT_DEATH(pool.deallocate(p), "double free");
	}

	TEST(MemoryPoolDeathTest, InteriorPointerIsRejected)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		memory_pool pool(
			memory_pool::block_size{ 64 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 4 }, memory_pool::max_pages{ 0 }, "interior");
		void * const p = pool.allocate();
		ASSERT_NE(p, nullptr);
		void * const interior = static_cast<std::uint8_t *>(p) + 1;
		EXPECT_DEATH(pool.deallocate(interior), "does not belong");
		pool.deallocate(p); // the destructor asserts on leaks
	}
#endif

	TEST(MemoryPoolDeathTest, MoveAssignOverLiveBlocksIsCaught)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		memory_pool destination(
			memory_pool::block_size{ 64 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 4 }, memory_pool::max_pages{ 0 }, "destination");
		void * const p = destination.allocate();
		ASSERT_NE(p, nullptr);
		EXPECT_DEATH(
			{
				memory_pool source(
					memory_pool::block_size{ 64 }, memory_pool::alignment{ 16 }, memory_pool::blocks_per_page{ 4 }, memory_pool::max_pages{ 0 }, "source");
				destination = std::move(source);
			},
			"live allocations");
		destination.deallocate(p);
	}

	TEST(LinearArena, InvalidConstructionDiesBeforeAllocating)
	{
		auto const maximumCapacity = static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max());
		EXPECT_DEATH(linear_arena{ 0 }, "invalid capacity");
		EXPECT_DEATH(linear_arena{ maximumCapacity + 1 }, "invalid capacity");
		EXPECT_DEATH((linear_arena{ 128, 0 }), "invalid alignment");
		EXPECT_DEATH((linear_arena{ 128, 3 }), "invalid alignment");
		EXPECT_DEATH((linear_arena{ 128, sizeof(void *) / 2 }), "invalid alignment");
	}

	TEST(LinearArena, AllocateAlignsAndTracksUsage)
	{
		linear_arena arena(1024, 64);
		EXPECT_EQ(arena.capacity(), 1024u);
		EXPECT_EQ(arena.used(), 0u);

		void * const p1 = arena.allocate(1, 1);
		ASSERT_NE(p1, nullptr);
		EXPECT_EQ(arena.used(), 1u);

		void * const p2 = arena.allocate(4, 16);
		ASSERT_NE(p2, nullptr);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(p2) % 16u, 0u);
		EXPECT_EQ(arena.used(), 20u);
		EXPECT_EQ(arena.remaining(), 1024u - 20u);
		EXPECT_TRUE(arena.owns(p1));
		EXPECT_TRUE(arena.owns(p2));

		arena.reset();
		EXPECT_EQ(arena.used(), 0u);
	}

	TEST(LinearArena, ZeroByteAllocationsAreDistinctAndOwned)
	{
		linear_arena arena(64);
		void * const first	= arena.allocate(0);
		void * const second = arena.allocate(0);
		ASSERT_NE(first, nullptr);
		ASSERT_NE(second, nullptr);
		EXPECT_NE(first, second);
		EXPECT_TRUE(arena.owns(first));
		EXPECT_TRUE(arena.owns(second));
	}

	TEST(LinearArena, NewConstructsAndArrayAllocates)
	{
		linear_arena arena(1024);
		int * const value = arena.make<int>(-8);
		ASSERT_NE(value, nullptr);
		EXPECT_EQ(*value, -8);

		int * const array = arena.allocate_array<int>(10);
		ASSERT_NE(array, nullptr);
		EXPECT_GE(arena.used(), (sizeof(int) * 10) + sizeof(int));
	}

	TEST(LinearArena, NewLeavesObjectDestructionToCaller)
	{
		int destroyed = 0;
		linear_arena arena(128);
		auto * object = arena.make<linear_arena_lifetime>(destroyed);
		ASSERT_NE(object, nullptr);
		EXPECT_TRUE(arena.owns(object));
		EXPECT_EQ(destroyed, 0);
		std::destroy_at(object);
		EXPECT_EQ(destroyed, 1);
		arena.reset();
		arena.release();
		EXPECT_EQ(destroyed, 1);
	}

	TEST(LinearArena, ResetRetainsCapacityAndReusesAlignedAllocations)
	{
		linear_arena arena(1024, 64);
		auto allocate = [&arena]
		{
			azo::vector<void *> allocations;
			for (std::size_t alignment : { 1u, 16u, 64u, 8u, 32u })
			{
				void * allocation = arena.allocate(37, alignment);
				EXPECT_EQ(std::bit_cast<std::uintptr_t>(allocation) % alignment, 0u);
				allocations.push_back(allocation);
			}

			return allocations;
		};
		auto const original = allocate();
		auto const used		= arena.used();
		for (int cycle = 0; cycle < 8; ++cycle)
		{
			arena.reset();
			EXPECT_EQ(arena.capacity(), 1024u);
			EXPECT_EQ(arena.used(), 0u);
			EXPECT_EQ(arena.remaining(), 1024u);
			EXPECT_EQ(allocate(), original);
			EXPECT_EQ(arena.used(), used);
		}
	}

	TEST(LinearArena, ReleaseEmptiesStorage)
	{
		linear_arena arena(256, 64);
		void * const original = arena.allocate(32, 16);
		ASSERT_NE(original, nullptr);
		arena.release();
		EXPECT_EQ(arena.capacity(), 0u);
		EXPECT_EQ(arena.used(), 0u);
		EXPECT_EQ(arena.remaining(), 0u);
		EXPECT_FALSE(arena.owns(original));
		EXPECT_FALSE(arena.owns(nullptr));
		arena.reset();
		arena.release();
		EXPECT_EQ(arena.used(), 0u);
	}

	TEST(LinearArenaDeathTest, ArraySizeOverflowTrapsUnderAssertions)
	{
		linear_arena arena(128);
		EXPECT_DEATH(AZO_DISCARD(arena.allocate_array<std::uint64_t>(std::numeric_limits<std::size_t>::max())), "");
	}

	// AZO_ENFORCE checks capacity in every build.
	TEST(LinearArenaDeathTest, OverAllocationTrapsUnderAssertions)
	{
		linear_arena arena(128);
		EXPECT_DEATH(AZO_DISCARD(arena.allocate(256, 8)), "");
	}

	TEST(FrameAllocator, BeginFrameRotatesAndResets)
	{
		frame_allocator<2> frames(2, 256);
		frames.begin_frame();
		void * const p = frames.allocate(64);
		ASSERT_NE(p, nullptr);
		EXPECT_EQ(frames.used_this_frame(), 64u);
		EXPECT_EQ(frames.bytes_per_frame(), 256u);

		frames.begin_frame();
		EXPECT_EQ(frames.used_this_frame(), 0u);

		frames.begin_frame();
		EXPECT_EQ(frames.used_this_frame(), 0u);
	}

	TEST(FrameAllocator, ConsecutiveFramesUseIndependentSlots)
	{
		frame_allocator<2> frames(2, 256);
		frames.begin_frame();
		void * const a = frames.allocate(32);
		frames.begin_frame();
		void * const b = frames.allocate(32);

		EXPECT_NE(a, b);
		EXPECT_EQ(frames.used_this_frame(), 32u);
	}

	TEST(FrameAllocator, RotatesOverRuntimeCountBelowCap)
	{
		frame_allocator<3> frames(2, 256);
		EXPECT_EQ(frames.frame_count(), 2u);

		frames.begin_frame();
		EXPECT_EQ(frames.current_frame_index(), 1u);

		frames.begin_frame();
		EXPECT_EQ(frames.current_frame_index(), 0u);
	}

	TEST(FrameAllocator, RotatesOverFullCap)
	{
		frame_allocator<3> frames(3, 256);
		EXPECT_EQ(frames.frame_count(), 3u);
		frames.begin_frame();
		frames.begin_frame();
		EXPECT_EQ(frames.current_frame_index(), 2u);

		frames.begin_frame();
		EXPECT_EQ(frames.current_frame_index(), 0u);
	}

	TEST(FrameAllocator, ZeroByteAllocationsAreDistinct)
	{
		frame_allocator<2> frames(2, 256);
		void * const first	= frames.allocate(0);
		void * const second = frames.allocate(0);
		ASSERT_NE(first, nullptr);
		ASSERT_NE(second, nullptr);
		EXPECT_NE(first, second);
	}

	TEST(FrameAllocatorDeathTest, FrameCountOutsideOneToCapTraps)
	{
		EXPECT_DEATH(frame_allocator<3>(0, 256), "");
		EXPECT_DEATH(frame_allocator<3>(4, 256), "");
	}

	TEST(MMap, BitmaskOperators)
	{
		using prot	= azo::mmap::prot;
		using flags = azo::mmap::flags;

		const prot rw = prot::eRead | prot::eWrite;
		EXPECT_TRUE(azo::mmap::prot_has(rw, prot::eRead));
		EXPECT_TRUE(azo::mmap::prot_has(rw, prot::eWrite));
		EXPECT_FALSE(azo::mmap::prot_has(rw, prot::eExec));

		EXPECT_TRUE(has(flags::ePrivate | flags::eAnonymous, flags::eAnonymous));
		EXPECT_FALSE(has(flags::ePrivate, flags::eShared));
	}

	TEST(MMap, PageSizeIsPowerOfTwo)
	{
		const std::size_t page = azo::mmap::page_size();
		EXPECT_GT(page, 0u);
		EXPECT_EQ(page & (page - 1u), 0u);
		EXPECT_GT(azo::mmap::allocation_granularity(), 0u);
	}

	TEST(MMap, AnonymousRoundTrip)
	{
		std::error_code ec;
		const std::size_t length = azo::mmap::page_size();
		std::optional<azo::mmap> m =
			azo::mmap::map_anonymous(nullptr, length, azo::mmap::prot::eRead | azo::mmap::prot::eWrite, azo::mmap::flags::ePrivate, ec);

		ASSERT_TRUE(m.has_value());
		EXPECT_FALSE(ec);
		EXPECT_TRUE(m->valid());
		EXPECT_GE(m->size(), length);
		ASSERT_NE(m->data(), nullptr);

		const std::span<std::byte> bytes(static_cast<std::byte *>(m->data()), length);
		for (std::size_t i = 0; i < length; ++i)
		{
			azo::at(bytes, i) = static_cast<std::byte>(i & 0xFFu);
		}

		for (std::size_t i = 0; i < length; ++i)
		{
			EXPECT_EQ(azo::at(bytes, i), static_cast<std::byte>(i & 0xFFu));
		}
	}

	TEST(MMap, MoveTransfersOwnership)
	{
		std::error_code ec;
		std::optional<azo::mmap> m =
			azo::mmap::map_anonymous(nullptr, azo::mmap::page_size(), azo::mmap::prot::eRead | azo::mmap::prot::eWrite, azo::mmap::flags::ePrivate, ec);
		ASSERT_TRUE(m.has_value());
		void * const addr = m->data();

		azo::mmap moved = std::move(*m);
		EXPECT_TRUE(moved.valid());
		EXPECT_EQ(moved.data(), addr);
		EXPECT_FALSE(m->valid()); // the move empties the source
	}

	TEST(MMap, AnonymousRequiresPrivateOrShared)
	{
		std::error_code ec;
		std::optional<azo::mmap> m =
			azo::mmap::map_anonymous(nullptr, azo::mmap::page_size(), azo::mmap::prot::eRead | azo::mmap::prot::eWrite, azo::mmap::flags::eNone, ec);
		EXPECT_FALSE(m.has_value());
		EXPECT_EQ(ec, std::make_error_code(std::errc::invalid_argument));
	}

	TEST(MMap, ProtectChangesAccess)
	{
		std::error_code ec;
		std::optional<azo::mmap> m =
			azo::mmap::map_anonymous(nullptr, azo::mmap::page_size(), azo::mmap::prot::eRead | azo::mmap::prot::eWrite, azo::mmap::flags::ePrivate, ec);
		ASSERT_TRUE(m.has_value());

		const std::span<std::byte> bytes(static_cast<std::byte *>(m->data()), azo::mmap::page_size());
		azo::at(bytes, 0) = std::byte{ 0x42 };

		EXPECT_TRUE(m->protect(azo::mmap::prot::eRead, ec));
		EXPECT_FALSE(ec);
		EXPECT_EQ(azo::at(bytes, 0), std::byte{ 0x42 });
	}

	TEST(MMap, FilePathMapsFileContents)
	{
		const std::filesystem::path path = std::filesystem::temp_directory_path() / "azoth_mmap_file.bin";
		const std::string content		 = "azoth mmap file-backed test payload";
		{
			std::ofstream out(path, std::ios::binary | std::ios::trunc);
			out << content;
		}

		std::error_code ec;
		// Length 0 maps the whole file.
		std::optional<azo::mmap> m = azo::mmap::map_file_path(nullptr, path.string(), 0, azo::mmap::prot::eRead, azo::mmap::flags::ePrivate, 0, ec);
		ASSERT_TRUE(m.has_value());
		EXPECT_FALSE(ec);
		ASSERT_GE(m->size(), content.size());

		const auto * const bytes = static_cast<const char *>(m->data());
		EXPECT_EQ(std::string_view(bytes, content.size()), content);

		m.reset(); // unmap before deleting the file
		std::filesystem::remove(path);
	}

	TEST(MMap, FlushRangeAcceptsAnyInBoundsOffset)
	{
		const std::filesystem::path path = std::filesystem::temp_directory_path() / "azoth_mmap_flush_range.bin";
		const std::size_t length		 = azo::mmap::page_size() * 2;
		{
			std::ofstream out(path, std::ios::binary | std::ios::trunc);
			out << std::string(length, 'a');
		}

		std::error_code ec;
		std::optional<azo::mmap> m =
			azo::mmap::map_file_path(nullptr, path.string(), 0, azo::mmap::prot::eRead | azo::mmap::prot::eWrite, azo::mmap::flags::eShared, 0, ec);
		ASSERT_TRUE(m.has_value()) << ec.message();

		const std::span<std::byte> bytes(static_cast<std::byte *>(m->data()), length);
		azo::at(bytes, 100) = std::byte{ 'z' };

		// Control: the same length at a page-aligned offset.
		EXPECT_TRUE(m->flush_range(azo::mmap::page_size(), 10, azo::mmap::sync::eSync, ec)) << "aligned control: " << ec.message();

		// An in-bounds offset that is not page aligned must still flush.
		EXPECT_TRUE(m->flush_range(100, 10, azo::mmap::sync::eSync, ec)) << ec.message();
		EXPECT_FALSE(ec) << ec.message();

		m.reset();
		std::filesystem::remove(path);
	}

#if AZOTH_OS_APPLE
	struct synced_mapping
	{
		std::filesystem::path Folder;
		std::filesystem::path File;
		std::optional<azo::mmap> Map;

		explicit synced_mapping(
			std::string_view name, azo::mmap::prot prot = azo::mmap::prot::eRead | azo::mmap::prot::eWrite, azo::mmap::flags flags = azo::mmap::flags::eShared)
		{
			Folder = test::reserve_temp_directory(std::filesystem::temp_directory_path() / name).value();
			File   = Folder / "mapped.bin";
			{
				std::ofstream out(File, std::ios::binary | std::ios::trunc);
				out << std::string(azo::mmap::page_size() * 2, 'a');
			}

			std::error_code ec;
			Map = azo::mmap::map_file_path(nullptr, File.string(), 0, prot, flags, 0, ec);
		}

		synced_mapping(const synced_mapping &)			   = delete;
		synced_mapping & operator=(const synced_mapping &) = delete;

		~synced_mapping()
		{
			Map.reset();
			std::error_code ignored;
			std::filesystem::remove_all(Folder, ignored);
		}

		[[nodiscard]] std::string recorded(std::string_view kind) const
		{
			return std::string(kind) + " " + test::sync_order::real_path(File);
		}
	};

	TEST(MMap, SyncFlushFullySyncsTheFile)
	{
		synced_mapping mapping("azoth_mmap_full_sync");
		ASSERT_TRUE(mapping.Map.has_value());
		azo::at(std::span(static_cast<std::byte *>(mapping.Map->data()), mapping.Map->size()), 100) = std::byte{ 'z' };

		std::error_code ec;
		test::sync_order::start();
		const bool flushed					  = mapping.Map->flush(ec);
		const azo::vector<std::string> events = test::sync_order::stop();
		EXPECT_TRUE(flushed) << ec.message();
		EXPECT_EQ(events, azo::vector<std::string>{ mapping.recorded("fullfsync") }) << test::sync_order::listing(events);
	}

	TEST(MMap, SyncFlushFallsBackToFsyncWhenTheFullSyncIsRefused)
	{
		synced_mapping mapping("azoth_mmap_sync_fallback");
		ASSERT_TRUE(mapping.Map.has_value());

		std::error_code ec;
		test::sync_order::fail_next_full_sync_under(mapping.Folder);
		test::sync_order::start();
		const bool flushed					  = mapping.Map->flush_range(0, 10, azo::mmap::sync::eSync, ec);
		const azo::vector<std::string> events = test::sync_order::stop();
		EXPECT_FALSE(test::sync_order::sync_failure_pending()) << "the flush never asked for a full sync";
		EXPECT_TRUE(flushed) << ec.message();
		EXPECT_EQ(events, azo::vector<std::string>{ mapping.recorded("fsync") }) << test::sync_order::listing(events);
	}

	TEST(MMap, SyncFlushFailsWhenTheFullSyncFails)
	{
		synced_mapping mapping("azoth_mmap_full_sync_failure");
		ASSERT_TRUE(mapping.Map.has_value());

		std::error_code ec;
		test::sync_order::fail_next_full_sync_under(mapping.Folder, EIO);
		test::sync_order::start();
		const bool flushed					  = mapping.Map->flush(ec);
		const azo::vector<std::string> events = test::sync_order::stop();
		EXPECT_FALSE(test::sync_order::sync_failure_pending()) << "the flush never asked for a full sync";
		EXPECT_FALSE(flushed);
		EXPECT_EQ(ec, std::errc::io_error) << ec.message();
		EXPECT_TRUE(events.empty()) << "the failed full sync fell back to fsync in\n" << test::sync_order::listing(events);
	}

	TEST(MMap, SyncFlushReportsAFailedSync)
	{
		synced_mapping mapping("azoth_mmap_sync_failure");
		ASSERT_TRUE(mapping.Map.has_value());

		std::error_code ec;
		test::sync_order::fail_next_sync_under(mapping.Folder);
		EXPECT_FALSE(mapping.Map->flush(ec));
		EXPECT_FALSE(test::sync_order::sync_failure_pending()) << "the flush never synced the file";
		EXPECT_EQ(ec, std::errc::io_error) << ec.message();
	}

	TEST(MMap, AsyncFlushesAndPrivateMappingsDoNotSync)
	{
		synced_mapping shared("azoth_mmap_async");
		synced_mapping privately("azoth_mmap_private", azo::mmap::prot::eRead, azo::mmap::flags::ePrivate);
		ASSERT_TRUE(shared.Map.has_value());
		ASSERT_TRUE(privately.Map.has_value());
		EXPECT_EQ(privately.Map->native_handle_b(), 0u) << "a private mapping kept a descriptor";

		std::error_code ec;
		test::sync_order::start();
		EXPECT_TRUE(shared.Map->flush_range(0, 10, azo::mmap::sync::eAsync, ec)) << ec.message();
		EXPECT_TRUE(privately.Map->flush(ec)) << ec.message();
		const azo::vector<std::string> events = test::sync_order::stop();
		EXPECT_TRUE(events.empty()) << test::sync_order::listing(events);
	}

	TEST(MMap, ResetClosesTheDescriptorKeptForSyncing)
	{
		synced_mapping mapping("azoth_mmap_descriptor");
		ASSERT_TRUE(mapping.Map.has_value());
		const int descriptor = static_cast<int>(mapping.Map->native_handle_b());
		ASSERT_GT(descriptor, 0) << "a shared writable mapping kept no descriptor to sync";
		EXPECT_NE(fcntl(descriptor, F_GETFD), -1);

		mapping.Map->reset();
		EXPECT_EQ(fcntl(descriptor, F_GETFD), -1) << "reset leaked the descriptor";
	}
#endif

	struct typed_pool_probe_item
	{
		std::uint64_t a;
		std::uint64_t b;
	};

	TEST(TypedMemoryPool, EveryForwardingMemberCompilesAndMatchesTheUntypedPool)
	{
		typed_memory_pool<typed_pool_probe_item> pool(4, 0, "items");
		typed_pool_probe_item * item = pool.allocate();
		ASSERT_NE(item, nullptr);

		EXPECT_EQ(pool.block_size_bytes(), sizeof(typed_pool_probe_item));
		EXPECT_EQ(pool.peak_live_blocks(), 1u);
		EXPECT_EQ(pool.page_count(), 1u);
		EXPECT_EQ(pool.capacity_blocks(), 4u);
		EXPECT_EQ(pool.capacity_bytes(), 4u * sizeof(typed_pool_probe_item));
		EXPECT_TRUE(pool.owns(item));
		pool.trace_usage("items");

		pool.reset();
		EXPECT_EQ(pool.live_blocks(), 0u);
		EXPECT_EQ(pool.release_empty_pages(), 1u);
	}

	TEST(AlignedAlloc, ReturnsAlignedWritableMemory)
	{
		for (const std::size_t alignment : { std::size_t{ 16 }, std::size_t{ 64 }, std::size_t{ 256 } })
		{
			void * const p = AlignedAlloc(1024, alignment);
			ASSERT_NE(p, nullptr);
			EXPECT_EQ(std::bit_cast<std::uintptr_t>(p) % alignment, 0u);
			std::memset(p, 0xAB, 1024);
			aligned_free(p);
		}

		aligned_free(nullptr);
	}

	TEST(AlignedAlloc, AcceptsAlignmentsBelowPointerSize)
	{
		for (const std::size_t alignment : { std::size_t{ 1 }, std::size_t{ 2 }, std::size_t{ 4 } })
		{
			void * const p = AlignedAlloc(64, alignment);
			ASSERT_NE(p, nullptr);
			EXPECT_EQ(std::bit_cast<std::uintptr_t>(p) % alignment, 0u);
			std::memset(p, 0xAB, 64);
			aligned_free(p);
		}
	}

	TEST(AlignedAllocDeathTest, RejectsAlignmentsThatAreNotPowersOfTwo)
	{
		for (const std::size_t alignment : { std::size_t{ 0 }, std::size_t{ 3 }, std::size_t{ 5 }, std::size_t{ 7 }, std::size_t{ 24 } })
		{
			EXPECT_DEATH(aligned_free(AlignedAlloc(64, alignment)), "power of two") << alignment;
		}
	}

	TEST(AlignedAlloc, SystemPageSizeIsPowerOfTwo)
	{
		const std::size_t page = system_page_size();
		EXPECT_GT(page, 0u);
		EXPECT_EQ(page & (page - 1u), 0u);
	}

	TEST(HeapPreferredSize, MatchesTheSystemAllocatorSizeClasses)
	{
		for (std::size_t size = 1; size <= std::size_t{ 1 } << 17; ++size)
		{
			const std::size_t preferred = heap_preferred_size(size, alignof(std::max_align_t));
			ASSERT_GE(preferred, size);
#if AZOTH_OS_APPLE
			ASSERT_EQ(preferred, malloc_good_size(size)) << "size " << size;
#endif
		}
	}

} // namespace
