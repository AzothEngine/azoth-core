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

#include "azoth/core/platform/tsc_clock.hpp"
#include "azoth/core/stl/spsc_ring.hpp"

#include <gtest/gtest.h>

#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <span>
#include <thread>

using namespace azo;

namespace
{

	bool push(spsc_byte_ring & ring, std::uint64_t value, std::uint32_t payloadBytes)
	{
		std::byte * slot = ring.reserve(payloadBytes);
		if (slot == nullptr)
		{
			return false;
		}

		std::memcpy(slot, &value, sizeof(value));
		ring.commit();

		return true;
	}

	bool pop(spsc_byte_ring & ring, std::uint64_t & value)
	{
		const std::span<const std::byte> record = ring.begin_read();
		if (record.empty())
		{
			return false;
		}

		std::memcpy(&value, record.data(), sizeof(value));
		ring.end_read();

		return true;
	}

} // namespace

TEST(TscClock, ReadTscIsMonotonic)
{
	const std::uint64_t first  = read_tsc();
	const std::uint64_t second = read_tsc();
	EXPECT_GE(second, first);
}

TEST(TscClock, ConvertsCloseToWallClock)
{
	tsc_clock::calibrate();
	EXPECT_GT(tsc_clock::nanos_per_tick(), 0.0);

	const std::int64_t fromTsc = tsc_clock::to_wall_nanos(read_tsc());
	const std::int64_t fromSys = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	const std::int64_t toleranceNs = 100'000'000; // 100 ms slack for a loaded machine.
	EXPECT_LT(std::abs(fromTsc - fromSys), toleranceNs);
}

TEST(SpscByteRing, RoundsCapacityToPowerOfTwo)
{
	spsc_byte_ring ring(1000);
	EXPECT_EQ(ring.capacity(), 1024u);
}

TEST(SpscByteRingDeathTest, RejectsUnrepresentableCapacity)
{
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	constexpr auto largestPowerOfTwo = std::bit_floor(std::numeric_limits<std::size_t>::max());
	EXPECT_DEATH(spsc_byte_ring{ largestPowerOfTwo + 1 }, "spsc_byte_ring capacity is not representable");
	EXPECT_DEATH(spsc_byte_ring{ std::numeric_limits<std::size_t>::max() }, "spsc_byte_ring capacity is not representable");
}

TEST(SpscByteRing, PreservesFifoOrder)
{
	spsc_byte_ring ring(4096);
	for (std::uint64_t i = 0; i < 64; ++i)
	{
		ASSERT_TRUE(push(ring, i, sizeof(std::uint64_t)));
	}

	for (std::uint64_t i = 0; i < 64; ++i)
	{
		std::uint64_t value = 0;
		ASSERT_TRUE(pop(ring, value));
		EXPECT_EQ(value, i);
	}

	std::uint64_t drained = 0;
	EXPECT_FALSE(pop(ring, drained));
}

TEST(SpscByteRing, RepeatedEndReadReleasesOnlyOneRecord)
{
	spsc_byte_ring ring(256);
	ASSERT_TRUE(push(ring, 1, sizeof(std::uint64_t)));
	ASSERT_FALSE(ring.begin_read().empty());
	ring.end_read();
	ring.end_read();

	ASSERT_TRUE(push(ring, 2, sizeof(std::uint64_t)));
	std::uint64_t value = 0;
	ASSERT_TRUE(pop(ring, value));
	EXPECT_EQ(value, 2u);
	EXPECT_FALSE(pop(ring, value));
}

TEST(SpscByteRing, ReportsFullThenAcceptsAfterDrain)
{
	spsc_byte_ring ring(64);
	std::uint64_t pushed = 0;
	while (push(ring, pushed, sizeof(std::uint64_t)))
	{
		++pushed;
	}

	EXPECT_GT(pushed, 0u);

	std::uint64_t value = 0;
	ASSERT_TRUE(pop(ring, value));
	EXPECT_EQ(value, 0u);

	EXPECT_TRUE(push(ring, pushed, sizeof(std::uint64_t)));
}

TEST(SpscByteRing, SurvivesRepeatedWrap)
{
	// Choose a record size that leaves too little room for the next record at the end of the ring.
	spsc_byte_ring ring(64);
	constexpr std::uint32_t payload = 20;
	std::uint64_t next				= 0;
	std::uint64_t expected			= 0;

	for (int cycle = 0; cycle < 50; ++cycle)
	{
		while (push(ring, next, payload))
		{
			++next;
		}

		std::uint64_t value = 0;
		ASSERT_TRUE(pop(ring, value));
		EXPECT_EQ(value, expected);
		++expected;
	}

	std::uint64_t value = 0;
	while (pop(ring, value))
	{
		EXPECT_EQ(value, expected);
		++expected;
	}

	EXPECT_EQ(expected, next);
}

TEST(SpscByteRing, ThreadedStressKeepsOrderAcrossWrap)
{
	spsc_byte_ring ring(4096);
	constexpr std::uint64_t count = 200'000;

	std::thread producer(
		[&ring]
		{
			for (std::uint64_t i = 0; i < count;)
			{
				// Vary the size so records straddle the end at irregular points.
				const std::uint32_t payload = 8 + (static_cast<std::uint32_t>(i % 13) * 8);
				if (push(ring, i, payload))
				{
					++i;
				}
				else
				{
					std::this_thread::yield();
				}
			}
		});

	std::uint64_t expected = 0;
	while (expected < count)
	{
		std::uint64_t value = 0;
		if (pop(ring, value))
		{
			ASSERT_EQ(value, expected);
			++expected;
		}
		else
		{
			std::this_thread::yield();
		}
	}

	producer.join();
	EXPECT_EQ(expected, count);
}
