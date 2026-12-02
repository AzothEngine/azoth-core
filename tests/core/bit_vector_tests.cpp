#include "azoth/base/pp/discard.hpp"
#include "azoth/core/stl/vector.hpp"

#include <gtest/gtest.h>

#include <azoth/core/stl/bit_vector.hpp>

#include <cstddef>
#include <limits>
#include <random>
#include <utility>
#include <vector>

namespace
{

	void expect_bits(const azo::bit_vector & bits, const std::vector<bool> & reference)
	{
		ASSERT_EQ(bits.size(), reference.size());
		std::size_t count = 0;
		for (std::size_t index = 0; index < reference.size(); ++index)
		{
			ASSERT_EQ(bits[index], reference.at(index)) << index;
			count += static_cast<std::size_t>(reference.at(index));
		}

		EXPECT_EQ(bits.count(), count);
		EXPECT_EQ(bits.any(), count != 0);
		EXPECT_EQ(bits.none(), count == 0);
		EXPECT_EQ(bits.all(), count == reference.size());
		if (bits.size() % 64 != 0)
		{
			EXPECT_EQ(bits.words().back() >> (bits.size() % 64), 0u);
		}
	}

	TEST(BitVector, PartialWordsAndResizeDoNotResurrectBits)
	{
		azo::bit_vector bits(129, true);
		EXPECT_EQ(bits.count(), 129u);
		bits.resize(1);
		bits.resize(129);
		EXPECT_EQ(bits.count(), 1u);
		bits.resize(63, true);
		bits.resize(65, true);
		EXPECT_EQ(bits.count(), 3u);

		bits.flip();
		EXPECT_EQ(bits.count(), 62u);

		bits.set();
		EXPECT_TRUE(bits.all());

		bits.reset(64);
		EXPECT_FALSE(bits.all());

		bits.flip(64);
		EXPECT_TRUE(bits.all());

		bits.reset();
		EXPECT_TRUE(bits.none());

		bits.push_back(true);
		EXPECT_TRUE(bits[65]);
	}

	TEST(BitVector, EmptyBoundsAndSizeMismatch)
	{
		azo::bit_vector bits;
		EXPECT_TRUE(bits.empty());
		EXPECT_TRUE(bits.all());
		EXPECT_EQ(bits.find_first(), azo::bit_vector::npos);
		EXPECT_EQ(bits.find_next(0), azo::bit_vector::npos);
		bits <<= 0;
		bits >>= std::numeric_limits<std::size_t>::max();
		EXPECT_TRUE(bits.empty());
	}

	TEST(BitVectorDeathTest, EmptyBoundsAndSizeMismatchTrap)
	{
		azo::bit_vector bits;
		const azo::bit_vector one(1);
		EXPECT_DEATH(AZO_DISCARD(bits.test(0)), "bit_vector index out of range");
		EXPECT_DEATH(bits.set(0), "bit_vector index out of range");
		EXPECT_DEATH(bits.reset(0), "bit_vector index out of range");
		EXPECT_DEATH(bits.flip(0), "bit_vector index out of range");
		EXPECT_DEATH(bits &= one, "bit_vector sizes differ");
		EXPECT_DEATH(bits |= one, "bit_vector sizes differ");
		EXPECT_DEATH(bits ^= one, "bit_vector sizes differ");
		EXPECT_DEATH(bits.subtract(one), "bit_vector sizes differ");
	}

	TEST(BitVector, FindSetBitsAcrossWordBoundaries)
	{
		azo::bit_vector bits(192);
		for (std::size_t index : { 0u, 63u, 64u, 128u, 191u })
		{
			bits.set(index);
		}

		azo::vector<std::size_t> found;
		for (auto index = bits.find_first(); index != azo::bit_vector::npos; index = bits.find_next(index))
		{
			found.push_back(index);
		}

		EXPECT_EQ(found, (azo::vector<std::size_t>{ 0, 63, 64, 128, 191 }));
		EXPECT_EQ(bits.find_next(192), bits.npos);
		EXPECT_EQ(bits.find_next(bits.npos), bits.npos);
	}

	TEST(BitVector, BooleanOperationsMatchIndividualBits)
	{
		azo::bit_vector left(133);
		azo::bit_vector right(133);
		for (std::size_t index = 0; index < left.size(); ++index)
		{
			left.set(index, index % 2 == 0);
			right.set(index, index % 3 == 0);
		}

		const auto intersection = left & right;
		const auto unionBits	= left | right;
		const auto exclusive	= left ^ right;
		auto difference			= left;
		difference.subtract(right);
		for (std::size_t index = 0; index < left.size(); ++index)
		{
			EXPECT_EQ(intersection[index], left[index] && right[index]);
			EXPECT_EQ(unionBits[index], left[index] || right[index]);
			EXPECT_EQ(exclusive[index], left[index] != right[index]);
			EXPECT_EQ(difference[index], left[index] && !right[index]);
		}

		EXPECT_EQ((~left).count(), left.size() - left.count());
		left ^= left;
		EXPECT_TRUE(left.none());

		right.subtract(right);
		EXPECT_TRUE(right.none());
	}

	TEST(BitVector, ShiftsMatchReferenceAtWordAndSizeBoundaries)
	{
		for (std::size_t count : { 0u, 1u, 63u, 64u, 65u, 127u, 129u })
		{
			azo::bit_vector bits(count);
			for (std::size_t index = 0; index < count; ++index)
			{
				bits.set(index, index % 5 == 0);
			}

			for (std::size_t shift : { 0u, 1u, 63u, 64u, 65u, 128u, 256u })
			{
				const auto left	 = bits << shift;
				const auto right = bits >> shift;
				for (std::size_t index = 0; index < count; ++index)
				{
					EXPECT_EQ(left[index], index >= shift && bits[index - shift]);
					EXPECT_EQ(right[index], shift < count - index && bits[index + shift]);
				}

				if (count % 64 != 0)
				{
					EXPECT_EQ(left.words().back() >> (count % 64), 0u);
				}
			}
		}
	}

	TEST(BitVector, MoveAndSwapLeaveReusableSources)
	{
		azo::bit_vector original(65, true);
		azo::bit_vector moved(std::move(original));
		// NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move): Tests that moves clear the source.
		EXPECT_TRUE(original.empty());
		EXPECT_TRUE(original.words().empty());
		// NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
		original.push_back(true);
		azo::bit_vector assigned(1);
		assigned = std::move(moved);
		// NOLINTNEXTLINE(bugprone-use-after-move): Tests that move assignment clears the source.
		EXPECT_TRUE(moved.empty());
		EXPECT_EQ(assigned.count(), 65u);
		swap(assigned, original);
		EXPECT_EQ(assigned.size(), 1u);
		EXPECT_EQ(original.size(), 65u);
		original.clear();
		original.shrink_to_fit();
		original.reserve(256);
		EXPECT_GE(original.capacity(), 256u);
	}

	TEST(BitVector, RandomizedResizesAndMutationsMatchReference)
	{
		azo::bit_vector bits;
		std::vector<bool> reference;
		// NOLINTNEXTLINE(bugprone-random-generator-seed): A fixed seed makes failures reproducible.
		std::mt19937 random(8821);
		for (int step = 0; step < 2500; ++step)
		{
			const bool value = random() % 2 != 0;
			switch (random() % 4)
			{
			case 0:
			{
				const std::size_t count = random() % 300;
				bits.resize(count, value);
				reference.resize(count, value);
				break;
			}
			case 1:
				bits.push_back(value);
				reference.push_back(value);
				break;
			case 2:
				if (!reference.empty())
				{
					const auto index = random() % reference.size();
					bits.set(index, value);
					reference.at(index) = value;
				}

				break;
			case 3:
				bits.flip();

				for (auto && index : reference)
				{
					index = !index;
				}

				break;
			default: break;
			}

			expect_bits(bits, reference);
		}
	}

} // namespace
