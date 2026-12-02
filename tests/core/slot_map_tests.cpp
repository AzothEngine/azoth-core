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
#include "azoth/core/stl/handle.hpp"
#include "azoth/core/stl/slot_map.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace
{
	struct test_tag final
	{
	};

	using int_map	 = azo::slot_map<test_tag, int>;
	using int_handle = azo::handle<test_tag>;

	TEST(SlotMap, StoreThenResolveReturnsPayload)
	{
		int_map map;
		const int_handle h = map.store(15);
		EXPECT_TRUE(h.is_valid());
		const int * const p = map.resolve(h, true);
		ASSERT_NE(p, nullptr);
		EXPECT_EQ(*p, 15);
	}

	TEST(SlotMap, ResolveOutOfRangeReturnsNull)
	{
		int_map map;
		AZO_DISCARD(map.store(1));
		EXPECT_EQ(map.resolve(
					  int_handle{
						  .index	  = 99,
						  .generation = 1,
					  },
					  true),
			nullptr);
	}

	TEST(SlotMap, RetireMakesTheHandleStale)
	{
		int_map map;
		const int_handle h = map.store(7);
		EXPECT_TRUE(map.retire(h, true));
		EXPECT_EQ(map.resolve(h, true), nullptr);
	}

	TEST(SlotMap, SlotReuseBumpsGeneration)
	{
		int_map map;
		const int_handle first = map.store(10);
		ASSERT_TRUE(map.retire(first, true));
		const int_handle second = map.store(20);

		EXPECT_EQ(second.index, first.index);
		EXPECT_NE(second.generation, first.generation);

		EXPECT_EQ(map.resolve(first, true), nullptr);
		const int * const p = map.resolve(second, true);
		ASSERT_NE(p, nullptr);
		EXPECT_EQ(*p, 20);
	}

	TEST(SlotMap, ResolveWithoutValidationSkipsGenerationCheck)
	{
		int_map map;
		const int_handle first = map.store(10);
		ASSERT_TRUE(map.retire(first, true));
		const int_handle second = map.store(20);
		ASSERT_EQ(second.index, first.index);

		// validate = false only checks bounds so the stale handle reads the current occupant.
		const int * const p = map.resolve(first, false);
		ASSERT_NE(p, nullptr);
		EXPECT_EQ(*p, 20);
	}

	TEST(SlotMap, RetireStaleHandleFailsWithoutDoubleFree)
	{
		int_map map;
		const int_handle h = map.store(3);
		ASSERT_TRUE(map.retire(h, true));
		EXPECT_FALSE(map.retire(h, true));
	}

	TEST(SlotMap, RetireOutOfRangeFails)
	{
		int_map map;
		EXPECT_FALSE(map.retire(
			int_handle{
				.index		= 5,
				.generation = 1,
			},
			true));
	}

	TEST(SlotMap, BaseGenerationTagsEveryHandle)
	{
		constexpr std::uint32_t deviceTag = 0x00040000u;
		azo::slot_map<test_tag, int> map(deviceTag);
		const int_handle h = map.store(1);
		EXPECT_EQ(h.generation, deviceTag);
	}

	TEST(SlotMap, DistinctBaseGenerationsDoNotAliasAtSameIndex)
	{
		azo::slot_map<test_tag, int> a(0x00010000u);
		azo::slot_map<test_tag, int> b(0x00020000u);
		const int_handle ha = a.store(1);
		const int_handle hb = b.store(2);
		EXPECT_EQ(ha.index, hb.index);
		EXPECT_NE(ha, hb);
	}

	TEST(SlotMap, ForEachLiveVisitsOnlyLiveSlots)
	{
		int_map map;
		AZO_DISCARD(map.store(1));
		const int_handle b = map.store(2);
		AZO_DISCARD(map.store(3));
		ASSERT_TRUE(map.retire(b, true));

		int sum	  = 0;
		int count = 0;
		map.for_each_live(
			[&](int value)
			{
				sum += value;
				++count;
			});
		EXPECT_EQ(count, 2);
		EXPECT_EQ(sum, 4);
	}

	TEST(SlotMap, LiveCountTracksStoreAndRetire)
	{
		int_map map;
		EXPECT_EQ(map.live_count(), 0u);
		const int_handle a = map.store(1);
		AZO_DISCARD(map.store(2));
		EXPECT_EQ(map.live_count(), 2u);
		ASSERT_TRUE(map.retire(a, true));
		EXPECT_EQ(map.live_count(), 1u);
	}

	TEST(SlotMap, ResetClearsEverything)
	{
		int_map map;
		const int_handle h = map.store(1);
		map.reset();
		EXPECT_EQ(map.live_count(), 0u);
		EXPECT_EQ(map.resolve(h, true), nullptr);
	}

	TEST(SlotMap, MoveOnlyPayloadRoundTrips)
	{
		azo::slot_map<test_tag, std::unique_ptr<int>> map;
		const azo::handle<test_tag> h		 = map.store(std::make_unique<int>(5));
		const std::unique_ptr<int> * const p = map.resolve(h, true);
		ASSERT_NE(p, nullptr);
		ASSERT_NE(p->get(), nullptr);
		EXPECT_EQ(**p, 5);
	}

	TEST(SlotMap, RetireReleasesThePayload)
	{
		azo::slot_map<test_tag, std::shared_ptr<int>> map;
		const auto shared			  = std::make_shared<int>(7);
		const azo::handle<test_tag> h = map.store(shared);
		ASSERT_EQ(shared.use_count(), 2);

		ASSERT_TRUE(map.retire(h, true));
		EXPECT_EQ(shared.use_count(), 1);
	}

	struct reentrant_payload;
	using reentrant_map = azo::slot_map<test_tag, reentrant_payload>;

	struct reentrant_payload final
	{
		reentrant_map * map = nullptr;

		reentrant_payload() = default;

		explicit reentrant_payload(reentrant_map * owner) : map(owner) {}

		reentrant_payload(const reentrant_payload &)			 = delete;
		reentrant_payload & operator=(const reentrant_payload &) = delete;

		reentrant_payload(reentrant_payload && other) AZO_NOEXCEPT : map(std::exchange(other.map, nullptr)) {}

		reentrant_payload & operator=(reentrant_payload && other) AZO_NOEXCEPT
		{
			reentrant_payload released(std::move(*this));
			map = std::exchange(other.map, nullptr);

			return *this;
		}

		~reentrant_payload()
		{
			if (map != nullptr)
			{
				for (int i = 0; i < 64; ++i)
				{
					AZO_DISCARD(map->store(reentrant_payload{}));
				}
			}
		}
	};

	TEST(SlotMap, RetireSurvivesAPayloadDestructorThatStores)
	{
		reentrant_map map;
		const azo::handle<test_tag> h = map.store(reentrant_payload{ &map });
		ASSERT_TRUE(map.retire(h, true));
		EXPECT_EQ(map.resolve(h, true), nullptr);
		EXPECT_EQ(map.live_count(), 64u);

		const azo::handle<test_tag> reused = map.store(reentrant_payload{});
		EXPECT_NE(reused, h);
		EXPECT_EQ(map.live_count(), 65u);
	}

	TEST(SlotMap, StoreSurvivesAPayloadDestructorThatStores)
	{
		reentrant_map map;
		const azo::handle<test_tag> h = map.store(reentrant_payload{});
		ASSERT_TRUE(map.retire(h, true));
		ASSERT_NE(map.resolve(h, false), nullptr);
		map.resolve(h, false)->map = &map;

		const azo::handle<test_tag> reused = map.store(reentrant_payload{});
		EXPECT_EQ(reused.index, h.index);
		EXPECT_NE(map.resolve(reused, true), nullptr);
		EXPECT_EQ(map.live_count(), 65u);
	}

	TEST(SlotMap, ResetSurvivesAPayloadDestructorThatStores)
	{
		reentrant_map map;
		AZO_DISCARD(map.store(reentrant_payload{ &map }));
		map.reset();
		EXPECT_EQ(map.live_count(), 64u);
	}

	TEST(SlotMap, ConstResolveReturnsConstPayload)
	{
		int_map map;
		const int_handle h	 = map.store(99);
		const int_map & cref = map;
		const int * const p	 = cref.resolve(h, true);
		ASSERT_NE(p, nullptr);
		EXPECT_EQ(*p, 99);
	}
} // namespace
