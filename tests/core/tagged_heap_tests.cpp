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

#include "azoth/base/pp/discard.hpp"
#include "azoth/core/memory/tagged_heap.hpp"

#include <gtest/gtest.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <set>

namespace azo
{
	namespace
	{
		constexpr std::size_t BlockSize = 256;

		constexpr memory_tag TagA = 0x1111;
		constexpr memory_tag TagB = 0x2222;
	} // namespace

	TEST(TaggedHeap, StartsEmpty)
	{
		tagged_heap heap(4, BlockSize);
		EXPECT_EQ(heap.block_count(), 4u);
		EXPECT_EQ(heap.block_size(), BlockSize);
		EXPECT_EQ(heap.blocks_in_use(), 0u);
		EXPECT_EQ(heap.blocks_free(), 4u);
	}

	TEST(TaggedHeap, AllocateBlockMarksTagAndCounts)
	{
		tagged_heap heap(4, BlockSize);

		tagged_heap::block const block = heap.allocate_block(TagA);
		ASSERT_TRUE(block.valid());
		EXPECT_EQ(block.size, BlockSize);
		EXPECT_NE(block.data, nullptr);
		EXPECT_EQ(heap.blocks_in_use(), 1u);
		EXPECT_EQ(heap.blocks_free(), 3u);
		EXPECT_EQ(heap.blocks_with_tag(TagA), 1u);
		EXPECT_EQ(heap.blocks_with_tag(TagB), 0u);
	}

	TEST(TaggedHeap, AcceptsBlockSizesBelowPointerSize)
	{
		tagged_heap heap(4, 4);

		tagged_heap::block const block = heap.allocate_block(TagA);
		ASSERT_TRUE(block.valid());
		EXPECT_EQ(block.size, 4u);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(block.data) % 4u, 0u);
	}

	TEST(TaggedHeap, DistinctBlocksDoNotOverlap)
	{
		tagged_heap heap(4, BlockSize);

		std::set<std::byte *> bases;
		for (std::size_t i = 0; i < 4; ++i)
		{
			tagged_heap::block const block = heap.allocate_block(TagA);
			ASSERT_TRUE(block.valid());
			// Writing a whole block must not touch another.
			std::memset(block.data, static_cast<int>(i + 1), block.size);
			EXPECT_TRUE(bases.insert(block.data).second);
		}

		EXPECT_EQ(bases.size(), 4u);
	}

	TEST(TaggedHeap, ExhaustionReturnsInvalidBlock)
	{
		tagged_heap heap(2, BlockSize);

		EXPECT_TRUE(heap.allocate_block(TagA).valid());
		EXPECT_TRUE(heap.allocate_block(TagA).valid());

		tagged_heap::block const overflow = heap.allocate_block(TagA);
		EXPECT_FALSE(overflow.valid());
		EXPECT_EQ(heap.blocks_in_use(), 2u);
	}

	TEST(TaggedHeap, FreeTagReleasesOnlyThatTag)
	{
		tagged_heap heap(4, BlockSize);

		AZO_DISCARD(heap.allocate_block(TagA));
		AZO_DISCARD(heap.allocate_block(TagB));
		AZO_DISCARD(heap.allocate_block(TagA));
		EXPECT_EQ(heap.blocks_in_use(), 3u);

		std::size_t const freed = heap.free_tag(TagA);
		EXPECT_EQ(freed, 2u);
		EXPECT_EQ(heap.blocks_with_tag(TagA), 0u);
		EXPECT_EQ(heap.blocks_with_tag(TagB), 1u);
		EXPECT_EQ(heap.blocks_in_use(), 1u);
	}

	TEST(TaggedHeap, FreedBlocksAreReusable)
	{
		tagged_heap heap(2, BlockSize);

		AZO_DISCARD(heap.allocate_block(TagA));
		AZO_DISCARD(heap.allocate_block(TagA));
		EXPECT_FALSE(heap.allocate_block(TagA).valid());

		EXPECT_EQ(heap.free_tag(TagA), 2u);
		EXPECT_EQ(heap.blocks_in_use(), 0u);

		EXPECT_TRUE(heap.allocate_block(TagB).valid());
		EXPECT_TRUE(heap.allocate_block(TagB).valid());
		EXPECT_EQ(heap.blocks_in_use(), 2u);
	}

	TEST(TaggedAllocatorTest, BumpsWithinOneBlock)
	{
		tagged_heap heap(4, BlockSize);
		tagged_allocator alloc(heap, TagA);

		void * const a = alloc.allocate(32, 8);
		void * const b = alloc.allocate(32, 8);
		ASSERT_NE(a, nullptr);
		ASSERT_NE(b, nullptr);
		EXPECT_NE(a, b);
		EXPECT_EQ(alloc.blocks_owned(), 1u);
		EXPECT_EQ(heap.blocks_with_tag(TagA), 1u);

		auto const first  = std::bit_cast<std::uintptr_t>(a);
		auto const second = std::bit_cast<std::uintptr_t>(b);
		EXPECT_GE(second, first + 32);
	}

	TEST(TaggedAllocatorTest, RespectsAlignment)
	{
		tagged_heap heap(4, BlockSize);
		tagged_allocator alloc(heap, TagA);

		AZO_DISCARD(alloc.allocate(1, 1)); // knock the cursor off an aligned boundary
		void * const aligned = alloc.allocate(8, 64);
		ASSERT_NE(aligned, nullptr);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(aligned) % 64, 0u);
	}

	TEST(TaggedAllocatorTest, ZeroByteAllocationsAreDistinct)
	{
		tagged_heap heap(4, BlockSize);
		tagged_allocator alloc(heap, TagA);

		void * const first	= alloc.allocate(0, 1);
		void * const second = alloc.allocate(0, 1);
		ASSERT_NE(first, nullptr);
		ASSERT_NE(second, nullptr);
		EXPECT_NE(first, second);
	}

	TEST(TaggedAllocatorTest, PullsNewBlockWhenFull)
	{
		tagged_heap heap(4, BlockSize);
		tagged_allocator alloc(heap, TagA);

		void * const a = alloc.allocate(200, 8);
		void * const b = alloc.allocate(100, 8);
		ASSERT_NE(a, nullptr);
		ASSERT_NE(b, nullptr);
		EXPECT_EQ(alloc.blocks_owned(), 2u);
		EXPECT_EQ(heap.blocks_with_tag(TagA), 2u);
	}

	TEST(TaggedAllocatorDeathTest, AssertsWhenHeapExhausted)
	{
		tagged_heap heap(1, BlockSize);
		tagged_allocator alloc(heap, TagA);

		EXPECT_NE(alloc.allocate(200, 8), nullptr);
		EXPECT_DEATH(AZO_DISCARD(alloc.allocate(200, 8)), "heap exhausted");
	}

	TEST(TaggedAllocatorDeathTest, AssertsWhenRequestExceedsBlockSize)
	{
		tagged_heap heap(2, BlockSize);
		tagged_allocator alloc(heap, TagA);

		EXPECT_DEATH(AZO_DISCARD(alloc.allocate(BlockSize + 1, 8)), "exceeds block size");
	}

	TEST(TaggedAllocatorDeathTest, AssertsWhenAlignmentExceedsBlockSize)
	{
		tagged_heap heap(4, BlockSize);
		tagged_allocator alloc(heap, TagA);

		EXPECT_DEATH(AZO_DISCARD(alloc.allocate(64, BlockSize * 2)), "alignment exceeds block size");
	}

	TEST(TaggedAllocatorTest, ResetReusesFreedBlocks)
	{
		tagged_heap heap(2, BlockSize);
		tagged_allocator alloc(heap, TagA);

		ASSERT_NE(alloc.allocate(200, 8), nullptr);
		ASSERT_NE(alloc.allocate(200, 8), nullptr);
		EXPECT_EQ(alloc.blocks_owned(), 2u);

		EXPECT_EQ(heap.free_tag(TagA), 2u);
		alloc.reset(); // required after the tag was freed
		EXPECT_EQ(alloc.blocks_owned(), 0u);

		EXPECT_NE(alloc.allocate(200, 8), nullptr);
		EXPECT_EQ(alloc.blocks_owned(), 1u);
	}

	TEST(TaggedAllocatorTest, NewConstructsInTaggedStorage)
	{
		struct widget
		{
			int a;
			int b;
		};

		tagged_heap heap(4, BlockSize);
		tagged_allocator alloc(heap, TagA);

		auto * const widget = alloc.make<struct widget>(7, 9);
		ASSERT_NE(widget, nullptr);
		EXPECT_EQ(widget->a, 7);
		EXPECT_EQ(widget->b, 9);
	}
} // namespace azo
