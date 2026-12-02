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
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/vector.hpp"

#include <gtest/gtest.h>

#include <azoth/core/debug/bounds.hpp>
#include <azoth/core/memory/arena.hpp>
#include <azoth/core/memory/frame_allocator.hpp>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace
{

	struct destruction_order
	{
		azo::array<int, 8> values{};
		std::size_t count = 0;

		// Runs from a destructor the arena calls. Must not allocate.
		void record(int value) AZO_NOEXCEPT
		{
			if (count < values.size())
			{
				azo::at(values, count) = value;
				++count;
			}
		}

		[[nodiscard]] azo::vector<int> recorded() const
		{
			return { values.begin(), std::next(values.begin(), static_cast<std::ptrdiff_t>(count)) };
		}
	};

	struct arena_lifetime
	{
		static inline int s_Live = 0;
		int value;
		destruction_order * destroyed;

		arena_lifetime(int number, destruction_order & order) : value(number), destroyed(&order)
		{
			++s_Live;
		}

		arena_lifetime(arena_lifetime const &)			   = delete;
		arena_lifetime(arena_lifetime &&)				   = delete;
		arena_lifetime & operator=(arena_lifetime const &) = delete;
		arena_lifetime & operator=(arena_lifetime &&)	   = delete;

		~arena_lifetime() AZO_NOEXCEPT
		{
			destroyed->record(value);
			--s_Live;
		}
	};

	struct arena_construction_failure
	{
		static inline int s_Destroyed = 0;

		arena_construction_failure()
		{
			throw std::runtime_error("arena construction failed");
		}

		arena_construction_failure(arena_construction_failure const &)			   = delete;
		arena_construction_failure(arena_construction_failure &&)				   = delete;
		arena_construction_failure & operator=(arena_construction_failure const &) = delete;
		arena_construction_failure & operator=(arena_construction_failure &&)	   = delete;

		~arena_construction_failure() AZO_NOEXCEPT
		{
			++s_Destroyed;
		}
	};

	struct arena_destruction_count
	{
		int * destroyed;

		explicit arena_destruction_count(int & count) : destroyed(&count) {}

		arena_destruction_count(arena_destruction_count const &)			 = delete;
		arena_destruction_count(arena_destruction_count &&)					 = delete;
		arena_destruction_count & operator=(arena_destruction_count const &) = delete;
		arena_destruction_count & operator=(arena_destruction_count &&)		 = delete;

		~arena_destruction_count() AZO_NOEXCEPT
		{
			++*destroyed;
		}
	};

	struct alignas(256) AlignedArenaObject
	{
		std::uint64_t value;
	};

	static_assert(!std::is_copy_constructible_v<azo::arena>);
	static_assert(!std::is_move_constructible_v<azo::arena>);
	static_assert(!std::is_move_assignable_v<azo::arena>);

	TEST(Arena, ReusesBlocksAndKeepsAllocationsStable)
	{
		azo::arena arena(128);
		int * first = arena.make<int>(17);

		for (int number = 0; number < 10; ++number)
		{
			AZO_DISCARD(arena.make<int>(number));
		}

		EXPECT_EQ(arena.get_block_count(), 1u);
		EXPECT_EQ(arena.get_bytes_used(), 11 * sizeof(int));
		constexpr std::size_t characterCount = 1000;
		std::span const characters(arena.allocate<char>(characterCount), characterCount);
		azo::at(characters, 0)					= 'a';
		azo::at(characters, characterCount - 1) = 'z';

		for (int number = 0; number < 100; ++number)
		{
			AZO_DISCARD(arena.make<std::uint64_t>(static_cast<std::uint64_t>(number)));
		}

		EXPECT_EQ(*first, 17);
		EXPECT_EQ(azo::at(characters, 0), 'a');
		EXPECT_EQ(azo::at(characters, characterCount - 1), 'z');
		EXPECT_GE(arena.get_bytes_allocated(), arena.get_bytes_used());
	}

	TEST(Arena, HonorsAlignmentAndZeroByteRequests)
	{
		azo::arena arena(64);
		auto * unaligned = arena.allocate<char>();
		*unaligned		 = 'k';
		auto * object	 = arena.make<AlignedArenaObject>(8);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(object) % alignof(AlignedArenaObject), 0u);
		EXPECT_EQ(object->value, 8u);
		for (std::size_t alignment : { 1u, 8u, 32u, 128u, 512u })
		{
			auto const used	  = arena.get_bytes_used();
			void * allocation = arena.allocate(0, alignment);
			EXPECT_NE(allocation, nullptr);
			EXPECT_EQ(std::bit_cast<std::uintptr_t>(allocation) % alignment, 0u);
			EXPECT_GT(arena.get_bytes_used(), used);
		}

		EXPECT_EQ(*unaligned, 'k');
	}

	TEST(Arena, ResetRetainsBackingBlocksForRepeatedMixedAlignmentAllocations)
	{
		azo::arena arena(64);
		auto allocate = [&arena]
		{
			azo::vector<void *> allocations;
			for (int repetition = 0; repetition < 5; ++repetition)
			{
				for (std::size_t alignment : { 1u, 16u, 128u, 8u, 256u })
				{
					void * allocation = arena.allocate(37, alignment);
					EXPECT_EQ(std::bit_cast<std::uintptr_t>(allocation) % alignment, 0u);
					allocations.push_back(allocation);
				}
			}

			return allocations;
		};
		auto const original = allocate();
		auto const blocks	= arena.get_block_count();
		auto const capacity = arena.get_bytes_allocated();
		auto const used		= arena.get_bytes_used();
		ASSERT_GT(blocks, 1u);
		for (int cycle = 0; cycle < 8; ++cycle)
		{
			arena.reset();
			ASSERT_EQ(arena.get_block_count(), blocks);
			ASSERT_EQ(arena.get_bytes_allocated(), capacity);
			EXPECT_EQ(arena.get_bytes_used(), 0u);
			EXPECT_EQ(allocate(), original);
			EXPECT_EQ(arena.get_block_count(), blocks);
			EXPECT_EQ(arena.get_bytes_allocated(), capacity);
			EXPECT_EQ(arena.get_bytes_used(), used);
		}
	}

	TEST(Arena, TrackedObjectsAreDestroyedInReverseOrder)
	{
		destruction_order destroyed;
		{
			azo::arena arena;
			AZO_DISCARD(arena.make<arena_lifetime>(1, destroyed));
			AZO_DISCARD(arena.make<arena_lifetime>(2, destroyed));
			AZO_DISCARD(arena.make<arena_lifetime>(3, destroyed));
			EXPECT_EQ(arena_lifetime::s_Live, 3);
			AZO_DISCARD(arena.make<std::string>("compute kernel"));
			auto const blocks	= arena.get_block_count();
			auto const capacity = arena.get_bytes_allocated();
			arena.reset();
			EXPECT_EQ(destroyed.recorded(), (azo::vector<int>{ 3, 2, 1 }));
			EXPECT_EQ(arena_lifetime::s_Live, 0);
			EXPECT_EQ(arena.get_block_count(), blocks);
			EXPECT_EQ(arena.get_bytes_allocated(), capacity);
			EXPECT_EQ(arena.get_bytes_used(), 0u);
			EXPECT_EQ(*arena.make<int>(19), 19);
		}

		EXPECT_EQ(arena_lifetime::s_Live, 0);
	}

	TEST(Arena, RejectedAllocationsAndThrowingConstructionLeaveArenaUsable)
	{
		arena_construction_failure::s_Destroyed = 0;
		EXPECT_DEATH(azo::arena{ 0 }, "invalid block size");
		EXPECT_DEATH(azo::arena{ azo::arena::get_max_size() + 1 }, "invalid block size");
		azo::arena arena;
		EXPECT_DEATH(AZO_DISCARD(arena.allocate(1, 0)), "power of two");
		EXPECT_DEATH(AZO_DISCARD(arena.allocate(1, 3)), "power of two");
		EXPECT_DEATH(AZO_DISCARD(arena.allocate(arena.get_max_size() + 1)), "too large");
		EXPECT_DEATH(AZO_DISCARD(arena.allocate(1, std::size_t{ 1 } << std::size_t{ std::numeric_limits<std::size_t>::digits - 1 })), "too large");
		EXPECT_DEATH(AZO_DISCARD(arena.allocate<std::uint64_t>(std::numeric_limits<std::size_t>::max())), "element count too large");
		EXPECT_THROW(AZO_DISCARD(arena.make<arena_construction_failure>()), std::runtime_error);
		EXPECT_EQ(*arena.make<int>(23), 23);

		arena.reset();
		EXPECT_EQ(arena_construction_failure::s_Destroyed, 0);
		EXPECT_EQ(arena.get_bytes_used(), 0u);

		arena.release();
		EXPECT_EQ(arena.get_block_count(), 0u);
		EXPECT_EQ(arena_construction_failure::s_Destroyed, 0);
	}

	TEST(Arena, ReleaseDestroysObjectsFreesBackingAndAllowsReuse)
	{
		destruction_order destroyed;
		azo::arena arena(64);
		AZO_DISCARD(arena.make<arena_lifetime>(1, destroyed));
		AZO_DISCARD(arena.allocate<char>(1000));
		AZO_DISCARD(arena.make<arena_lifetime>(2, destroyed));
		ASSERT_GT(arena.get_block_count(), 1u);
		arena.release();
		EXPECT_EQ(destroyed.recorded(), (azo::vector<int>{ 2, 1 }));
		EXPECT_EQ(arena_lifetime::s_Live, 0);
		EXPECT_EQ(arena.get_block_count(), 0u);
		EXPECT_EQ(arena.get_bytes_allocated(), 0u);
		EXPECT_EQ(arena.get_bytes_used(), 0u);
		arena.reset();
		arena.release();
		EXPECT_EQ(destroyed.recorded().size(), 2u);
		EXPECT_EQ(arena.make<arena_lifetime>(3, destroyed)->value, 3);

		arena.release();
		EXPECT_EQ(destroyed.recorded(), (azo::vector<int>{ 2, 1, 3 }));
		EXPECT_EQ(arena_lifetime::s_Live, 0);
	}

	TEST(Arena, OnlyMakeRegistersObjectDestructors)
	{
		int rawDestroyed	 = 0;
		int trackedDestroyed = 0;
		azo::arena arena;
		AZO_DISCARD(std::construct_at(arena.allocate<arena_destruction_count>(), rawDestroyed));
		AZO_DISCARD(arena.make<arena_destruction_count>(trackedDestroyed));
		arena.reset();
		EXPECT_EQ(rawDestroyed, 0);
		EXPECT_EQ(trackedDestroyed, 1);
		AZO_DISCARD(std::construct_at(arena.allocate<arena_destruction_count>(), rawDestroyed));
		AZO_DISCARD(arena.make<arena_destruction_count>(trackedDestroyed));
		arena.release();
		EXPECT_EQ(rawDestroyed, 0);
		EXPECT_EQ(trackedDestroyed, 2);
	}

	TEST(FrameAllocator, MakeConstructsObjectsWithoutTrackingDestruction)
	{
		int destroyed = 0;
		{
			azo::frame_allocator<1> frames(1, 128);
			auto * object = frames.make<arena_destruction_count>(destroyed);
			ASSERT_NE(object, nullptr);
			EXPECT_EQ(object->destroyed, &destroyed);
			std::destroy_at(object);
			EXPECT_EQ(destroyed, 1);

			auto * untracked = frames.make<arena_destruction_count>(destroyed);
			ASSERT_NE(untracked, nullptr);
			EXPECT_EQ(untracked->destroyed, &destroyed);

			frames.begin_frame();
			EXPECT_EQ(destroyed, 1);
			EXPECT_EQ(frames.used_this_frame(), 0u);
			EXPECT_EQ(frames.remaining_this_frame(), frames.bytes_per_frame());
		}

		EXPECT_EQ(destroyed, 1);
	}

	TEST(FrameAllocator, ArrayAllocationHonorsAlignmentAndAccountsForPadding)
	{
		constexpr std::size_t count	   = 3;
		constexpr std::size_t capacity = (count + 1) * sizeof(AlignedArenaObject);
		azo::frame_allocator<1> frames(1, capacity, alignof(AlignedArenaObject));
		AZO_DISCARD(frames.allocate(1, 1));
		ASSERT_EQ(frames.used_this_frame(), 1u);

		std::span objects(frames.allocate_array<AlignedArenaObject>(count), count);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(objects.data()) % alignof(AlignedArenaObject), 0u);
		for (std::size_t index = 0; index < objects.size(); ++index)
		{
			azo::at(objects, index).value = index + 7;
		}

		EXPECT_EQ(azo::at(objects, 0).value, 7u);
		EXPECT_EQ(azo::at(objects, count - 1).value, count + 6);
		EXPECT_EQ(frames.used_this_frame(), capacity);
		const auto & current = frames;
		EXPECT_EQ(current.remaining_this_frame(), 0u);
	}

	TEST(FrameAllocator, RotatesConfiguredFramesAndRestoresTheirFullCapacity)
	{
		constexpr std::size_t count	   = 32;
		constexpr std::size_t capacity = count * sizeof(std::uint32_t);
		azo::frame_allocator<3> frames(2, capacity);
		EXPECT_EQ(frames.frame_count(), 2u);
		EXPECT_EQ(frames.current_frame_index(), 0u);
		auto * first = frames.allocate_array<std::uint32_t>(count);
		*first		 = 17;
		EXPECT_EQ(frames.used_this_frame(), capacity);
		EXPECT_EQ(frames.remaining_this_frame(), 0u);

		frames.begin_frame();
		EXPECT_EQ(frames.current_frame_index(), 1u);
		EXPECT_EQ(frames.remaining_this_frame(), capacity);

		auto * second = frames.allocate_array<std::uint32_t>(count);
		EXPECT_NE(first, second);
		*second = 23;
		EXPECT_EQ(*first, 17u);

		const azo::array slots{ first, second };
		for (unsigned cycle = 0; cycle < 6; ++cycle)
		{
			frames.begin_frame();
			EXPECT_EQ(frames.current_frame_index(), cycle % frames.frame_count());
			EXPECT_EQ(frames.used_this_frame(), 0u);
			EXPECT_EQ(frames.remaining_this_frame(), capacity);
			EXPECT_EQ(frames.allocate_array<std::uint32_t>(count), azo::at(slots, frames.current_frame_index()));
			EXPECT_EQ(frames.used_this_frame(), capacity);
			EXPECT_EQ(frames.remaining_this_frame(), 0u);
		}
	}

} // namespace
