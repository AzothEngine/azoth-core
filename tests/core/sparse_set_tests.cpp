#include <gtest/gtest.h>

#include <azoth/core/stl/sparse_set.hpp>

#include <cstdint>
#include <limits>
#include <random>
#include <ranges>
#include <type_traits>
#include <unordered_set>
#include <utility>

namespace
{

	static_assert(std::ranges::contiguous_range<azo::sparse_set<>>);
	static_assert(std::is_const_v<std::remove_reference_t<std::ranges::range_reference_t<azo::sparse_set<>>>>);

	TEST(SparseSet, InsertionErasureAndClearDoNotReviveStaleIndices)
	{
		azo::sparse_set<> ids(256);
		ids.reserve(16);
		EXPECT_TRUE(ids.insert(91).second);
		EXPECT_FALSE(ids.insert(91).second);
		ids.insert(17);
		ids.insert(255);
		EXPECT_TRUE(ids.erase(17));
		EXPECT_TRUE(ids.contains(255));
		EXPECT_EQ(*ids.find(255), 255u);
		EXPECT_FALSE(ids.erase(17));
		ids.clear();
		ids.insert(0);
		EXPECT_FALSE(ids.contains(91));
		EXPECT_FALSE(ids.contains(255));
		EXPECT_TRUE(ids.contains(0));
		EXPECT_EQ(ids.values().size(), 1u);
	}

	TEST(SparseSet, BoundedUniverseAndWideIDs)
	{
		azo::sparse_set<std::uint64_t> ids(5);
		EXPECT_DEATH(ids.insert(5), "sparse_set ID outside universe");
		EXPECT_FALSE(ids.contains(std::numeric_limits<std::uint64_t>::max()));
		EXPECT_FALSE(ids.erase(std::numeric_limits<std::uint64_t>::max()));
		EXPECT_DEATH(ids.reserve(6), "sparse_set capacity exceeds universe");
		ids.insert(4);
		EXPECT_DEATH(ids.set_universe(4), "sparse_set universe excludes an element");
		EXPECT_EQ(ids.universe_size(), 5u);
		ids.set_universe(10);
		ids.insert(9);
		ids.erase(9);
		ids.set_universe(5);
		EXPECT_TRUE(ids.contains(4));
	}

	TEST(SparseSet, CopyMoveEqualityAndReusableSource)
	{
		azo::sparse_set<> ids(32);
		ids.insert(3);
		ids.insert(15);
		auto copy = ids;
		EXPECT_EQ(copy, ids);
		copy.erase(3);
		copy.insert(3);
		EXPECT_EQ(copy, ids);
		azo::sparse_set<> assigned;
		assigned = copy;
		azo::sparse_set<> moved(std::move(copy));
		EXPECT_EQ(moved, assigned);
		// NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move): Tests that moves clear the source.
		EXPECT_TRUE(copy.empty());
		EXPECT_EQ(copy.universe_size(), 0u);
		// NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
		copy.set_universe(4);
		copy.insert(2);
		moved = std::move(copy);
		// NOLINTNEXTLINE(bugprone-use-after-move): Tests that move assignment clears the source.
		EXPECT_TRUE(copy.empty());
		swap(moved, assigned);
		EXPECT_TRUE(moved.contains(15));
		EXPECT_TRUE(assigned.contains(2));
	}

	TEST(SparseSet, RandomizedMembershipMatchesUnorderedSet)
	{
		azo::sparse_set<> ids(1024);
		std::unordered_set<std::uint32_t> reference;
		// NOLINTNEXTLINE(bugprone-random-generator-seed): A fixed seed makes failures reproducible.
		std::mt19937 random(7129);
		for (int step = 0; step < 6000; ++step)
		{
			const std::uint32_t id = random() % 1024;
			switch (random() % 4)
			{
			case 0: EXPECT_EQ(ids.insert(id).second, reference.insert(id).second); break;
			case 1: EXPECT_EQ(ids.erase(id), reference.erase(id) != 0); break;
			case 2: EXPECT_EQ(ids.contains(id), reference.contains(id)); break;
			case 3:
				if (random() % 32 == 0)
				{
					ids.clear();
					reference.clear();
				}

				break;
			default: break;
			}

			ASSERT_EQ(ids.size(), reference.size());
			for (auto stored : ids)
			{
				ASSERT_TRUE(reference.contains(stored));
			}
		}
	}

} // namespace
