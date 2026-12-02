#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/array.hpp"

#include <gtest/gtest.h>

#include <azoth/core/stl/small_vector.hpp>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <random>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{

	static_assert(std::ranges::contiguous_range<azo::small_vector<int, 0>>);
	static_assert(std::ranges::contiguous_range<const azo::small_vector<int, 4>>);
	static_assert(!std::is_copy_constructible_v<azo::small_vector<std::unique_ptr<int>>>);

	struct copy_only_element
	{
		int value;

		explicit copy_only_element(int number) : value(number) {}

		copy_only_element(const copy_only_element &)			 = default;
		copy_only_element & operator=(const copy_only_element &) = default;
		copy_only_element(copy_only_element &&)					 = delete;
		copy_only_element & operator=(copy_only_element &&)		 = delete;
		~copy_only_element()									 = default;
	};

	struct vector_lifetime
	{
		static inline int s_Live	   = 0;
		static inline int s_CopiesLeft = -1;
		int value;

		explicit vector_lifetime(int number = 0) : value(number)
		{
			++s_Live;
		}

		vector_lifetime(const vector_lifetime & other) : value(other.value)
		{
			if (s_CopiesLeft == 0)
			{
				throw std::runtime_error("vector copy failed");
			}

			if (s_CopiesLeft > 0)
			{
				--s_CopiesLeft;
			}

			++s_Live;
		}

		// NOLINTNEXTLINE(bugprone-unsafe-to-allow-exceptions): A potentially throwing move exercises the copy relocation path.
		vector_lifetime(vector_lifetime && other) AZO_NOEXCEPT_COND(false) : value(other.value)
		{
			++s_Live;
			other.value = -1;
		}

		vector_lifetime & operator=(const vector_lifetime &) = default;
		vector_lifetime & operator=(vector_lifetime &&)		 = default;

		~vector_lifetime()
		{
			--s_Live;
		}
	};

	struct throwing_vector_move
	{
		static inline int s_Live	  = 0;
		static inline int s_MovesLeft = -1;
		int value;

		explicit throwing_vector_move(int number) : value(number)
		{
			++s_Live;
		}

		throwing_vector_move(const throwing_vector_move &)			   = delete;
		throwing_vector_move & operator=(const throwing_vector_move &) = delete;
		throwing_vector_move & operator=(throwing_vector_move &&)	   = delete;

		// NOLINTNEXTLINE(bugprone-exception-escape,performance-noexcept-move-constructor): Tests require a throwing element move.
		throwing_vector_move(throwing_vector_move && other) : value(other.value)
		{
			if (s_MovesLeft == 0)
			{
				throw std::runtime_error("vector move failed");
			}

			if (s_MovesLeft > 0)
			{
				--s_MovesLeft;
			}

			other.value = -1;
			++s_Live;
		}

		~throwing_vector_move()
		{
			--s_Live;
		}
	};

	struct alignas(128) AlignedVectorElement
	{
		int value;
	};

	static_assert(sizeof(azo::small_vector<AlignedVectorElement, 0>) == sizeof(azo::small_vector<int, 0>));
	static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_constructible_v<azo::small_vector<throwing_vector_move, 0>>);
	static_assert(!std::is_nothrow_move_constructible_v<azo::small_vector<throwing_vector_move, 2>>);
	static_assert(!std::is_nothrow_move_assignable_v<azo::small_vector<throwing_vector_move, 2>>);
	static_assert(!std::is_nothrow_swappable_v<azo::small_vector<throwing_vector_move, 2>>);

	TEST(SmallVector, InlineSpillAndReturnToInline)
	{
		azo::small_vector<int, 3> values;
		int * inlineStorage = values.data();
		EXPECT_TRUE(values.is_inline());
		EXPECT_EQ(values.capacity(), 3u);
		for (int number = 1; number <= 3; ++number)
		{
			values.push_back(number);
		}

		EXPECT_EQ(values.data(), inlineStorage);

		values.push_back(values.front());
		EXPECT_FALSE(values.is_inline());
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 2, 3, 1 }));
		int * heapStorage = values.data();
		values.reserve(values.capacity());
		EXPECT_EQ(values.data(), heapStorage);
		values.resize(2);
		values.shrink_to_fit();
		EXPECT_TRUE(values.is_inline());
		EXPECT_EQ(values.data(), inlineStorage);
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 2 }));
	}

	TEST(SmallVector, ZeroInlineCapacityAndEmptyOperations)
	{
		azo::small_vector<int, 0> values;
		EXPECT_EQ(values.begin(), values.end());
		EXPECT_EQ(values.erase(values.begin(), values.end()), values.end());
		EXPECT_EQ(values.insert(values.begin(), 0, 3), values.end());
		values.push_back(8);
		values.clear();
		values.shrink_to_fit();
		EXPECT_TRUE(values.is_inline());
		EXPECT_EQ(values.capacity(), 0u);

		values.push_back(9);
		EXPECT_EQ(values.front(), 9);

		azo::small_vector<AlignedVectorElement, 0> aligned;
		aligned.emplace_back(17);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(aligned.data()) % alignof(AlignedVectorElement), 0u);
	}

	TEST(SmallVector, ConstructorsAssignmentAndRanges)
	{
		azo::small_vector<int, 2> values(3, 7);
		const azo::array initial{ 7, 7, 7 };
		EXPECT_TRUE(std::ranges::equal(values, initial));
		azo::small_vector<int, 2> copied(values);
		EXPECT_EQ(copied, values);
		values = { 1, 2 };
		copied = values;
		EXPECT_EQ(copied, values);
		values.assign_range(azo::array{ 3, 4, 5 });
		values.assign(2, values.back());
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 5, 5 }));

		values.assign(values.begin(), values.end());
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 5, 5 }));

		values.append_range(values);
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 5, 5, 5, 5 }));
		std::istringstream numbers("8 9 10");
		values.assign(std::istream_iterator<int>(numbers), std::istream_iterator<int>());
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 8, 9, 10 }));
		EXPECT_EQ(*values.rbegin(), 10);
		EXPECT_EQ(*values.crend().base(), 8);
#if defined(__cpp_lib_containers_ranges) && __cpp_lib_containers_ranges >= 202202L
		const azo::small_vector<int, 2> fromRange(std::from_range, initial);
		EXPECT_TRUE(std::ranges::equal(fromRange, initial));
#endif
	}

	TEST(SmallVector, AliasedEmplacementInsertionAndResize)
	{
		azo::small_vector<std::string, 2> words{ "vertex", "fragment" };
		words.emplace_back(words.front().data(), words.front().size());
		EXPECT_EQ(words.back(), "vertex");
		words.shrink_to_fit();
		words.insert(std::ranges::next(words.begin()), words.back());
		EXPECT_TRUE(std::ranges::equal(words, azo::array<std::string, 4>{ "vertex", "vertex", "fragment", "vertex" }));

		words.resize(9, words.front());
		EXPECT_EQ(words.back(), "vertex");

		words.insert(std::ranges::next(words.begin(), 2), words.begin(), std::ranges::next(words.begin(), 2));
		EXPECT_EQ(words.size(), 11u);
		EXPECT_EQ(words.at(2), "vertex");
		EXPECT_EQ(words.at(3), "vertex");
	}

	TEST(SmallVector, MoveOwnershipAndAllSwapStorageCombinations)
	{
		azo::small_vector<std::unique_ptr<int>, 2> inlineValues;
		inlineValues.emplace_back(std::make_unique<int>(4));
		azo::small_vector<std::unique_ptr<int>, 2> moved(std::move(inlineValues));
		EXPECT_TRUE(inlineValues.empty()); // NOLINT(bugprone-use-after-move): Successful small_vector moves empty the source.
		EXPECT_EQ(*moved.at(0), 4);

		azo::small_vector<std::unique_ptr<int>, 2> heapValues;
		for (int number = 0; number < 7; ++number)
		{
			heapValues.emplace_back(std::make_unique<int>(number));
		}

		auto * allocation = heapValues.data();
		swap(moved, heapValues);
		EXPECT_EQ(moved.data(), allocation);
		EXPECT_EQ(*heapValues.at(0), 4);

		azo::small_vector<std::unique_ptr<int>, 2> secondHeap;
		secondHeap.resize(5);
		auto * secondAllocation = secondHeap.data();
		moved.swap(secondHeap);
		EXPECT_EQ(moved.data(), secondAllocation);
		EXPECT_EQ(secondHeap.data(), allocation);

		heapValues = std::move(secondHeap);
		EXPECT_TRUE(secondHeap.empty()); // NOLINT(bugprone-use-after-move): Successful small_vector moves empty the source.
		EXPECT_EQ(heapValues.data(), allocation);
		secondHeap.emplace_back(std::make_unique<int>(12));
		heapValues.swap(heapValues);
		EXPECT_EQ(*secondHeap.at(0), 12);
	}

	TEST(SmallVector, CopyOnlyAndOverAlignedElements)
	{
		azo::small_vector<copy_only_element, 1> values;
		values.emplace_back(1);
		values.emplace_back(3);
		values.emplace(std::ranges::next(values.begin()), 2);
		values.erase(values.begin());
		EXPECT_EQ(values.at(0).value, 2);
		EXPECT_EQ(values.at(1).value, 3);
		azo::small_vector<copy_only_element, 1> copied(values);
		copied = values;
		EXPECT_EQ(copied.back().value, 3);
		const copy_only_element repeated(6);
		copied.insert(copied.begin(), 3, repeated);
		EXPECT_EQ(copied.size(), 5u);
		EXPECT_EQ(copied.at(0).value, 6);
		EXPECT_EQ(copied.at(3).value, 2);

		azo::small_vector<AlignedVectorElement, 1> aligned;
		aligned.emplace_back(1);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(aligned.data()) % alignof(AlignedVectorElement), 0u);

		aligned.emplace_back(2);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(aligned.data()) % alignof(AlignedVectorElement), 0u);
	}

	TEST(SmallVector, MoveOnlyBulkInsertionRetainsEveryElement)
	{
		azo::small_vector<std::unique_ptr<int>, 2> values;
		for (int number : { 1, 4, 5 })
		{
			values.emplace_back(std::make_unique<int>(number));
		}

		azo::array inserted{ std::make_unique<int>(2), std::make_unique<int>(3) };
		values.insert(std::ranges::next(values.begin()), std::make_move_iterator(inserted.begin()), std::make_move_iterator(inserted.end()));
		ASSERT_TRUE(std::ranges::equal(values,
			std::views::iota(1, 6),
			{},
			[](const auto & element)
			{
				return *element;
			}));
		azo::array tail{ std::make_unique<int>(6), std::make_unique<int>(7), std::make_unique<int>(8) };
		values.insert(std::ranges::prev(values.end()), std::make_move_iterator(tail.begin()), std::make_move_iterator(tail.end()));
		const azo::array expected{ 1, 2, 3, 4, 6, 7, 8, 5 };
		ASSERT_EQ(values.size(), expected.size());
		ASSERT_TRUE(std::ranges::equal(values,
			expected,
			{},
			[](const auto & element)
			{
				return *element;
			}));
	}

	TEST(SmallVector, ThrowingCopyRollsBackGrowthAndConstruction)
	{
		vector_lifetime::s_CopiesLeft = -1;
		{
			azo::small_vector<vector_lifetime, 2> values;
			values.emplace_back(10);
			values.emplace_back(20);
			vector_lifetime::s_CopiesLeft = 1;
			EXPECT_THROW(values.emplace_back(30), std::runtime_error);
			EXPECT_EQ(values.size(), 2u);
			EXPECT_EQ(values.at(0).value, 10);
			EXPECT_EQ(values.at(1).value, 20);
			EXPECT_EQ(vector_lifetime::s_Live, 2);
			vector_lifetime::s_CopiesLeft = 1;
			EXPECT_THROW(values.reserve(16), std::runtime_error);
			EXPECT_EQ(vector_lifetime::s_Live, 2);
			vector_lifetime::s_CopiesLeft = 1;
			EXPECT_THROW((azo::small_vector<vector_lifetime, 2>{ values }), std::runtime_error);
			EXPECT_EQ(vector_lifetime::s_Live, 2);
			vector_lifetime::s_CopiesLeft = -1;
			values.reserve(8);
			vector_lifetime::s_CopiesLeft = 1;
			EXPECT_THROW(values.shrink_to_fit(), std::runtime_error);
			EXPECT_EQ(values.size(), 2u);
			EXPECT_EQ(vector_lifetime::s_Live, 2);
		}

		vector_lifetime::s_CopiesLeft = -1;
		EXPECT_EQ(vector_lifetime::s_Live, 0);
	}

	TEST(SmallVector, ThrowingMoveOnlyRelocationRetainsValidOwnership)
	{
		throwing_vector_move::s_MovesLeft = -1;
		{
			azo::small_vector<throwing_vector_move, 2> values;
			values.emplace_back(1);
			values.emplace_back(2);
			throwing_vector_move::s_MovesLeft = 1;
			EXPECT_THROW(values.reserve(16), std::runtime_error);
			EXPECT_EQ(values.size(), 2u);
			EXPECT_EQ(throwing_vector_move::s_Live, 2);

			values.clear();
			EXPECT_EQ(throwing_vector_move::s_Live, 0);
		}

		throwing_vector_move::s_MovesLeft = -1;
	}

	TEST(SmallVector, BoundsAndCapacityFailures)
	{
		azo::small_vector<int, 2> values{ 1, 2 };
		EXPECT_DEATH(AZO_DISCARD(values.at(2)), "small_vector index out of range");
		EXPECT_DEATH(AZO_DISCARD(std::as_const(values).at(2)), "small_vector index out of range");
		EXPECT_DEATH(values.reserve(values.max_size() + 1), "small_vector capacity exceeded");
		EXPECT_DEATH(values.insert(values.begin(), values.max_size(), 1), "small_vector capacity exceeded");
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 2 }));
	}

	TEST(SmallVector, PropagatesInlineMoveAndSwapFailuresWithoutLeaking)
	{
		using throwing_vector			  = azo::small_vector<throwing_vector_move, 2>;
		throwing_vector_move::s_MovesLeft = -1;
		{
			throwing_vector source;
			source.emplace_back(1);
			source.emplace_back(2);
			throwing_vector_move::s_MovesLeft = 1;
			EXPECT_THROW(throwing_vector(std::move(source)), std::runtime_error);
			// NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move): Failed construction retains the source.
			EXPECT_EQ(source.size(), 2u);
			EXPECT_EQ(throwing_vector_move::s_Live, 2);

			throwing_vector destination;
			destination.emplace_back(9);
			throwing_vector_move::s_MovesLeft = 1;
			EXPECT_THROW(destination = std::move(source), std::runtime_error);
			EXPECT_EQ(destination.size(), 1u);
			EXPECT_EQ(throwing_vector_move::s_Live, 3);

			throwing_vector_move::s_MovesLeft = 1;
			EXPECT_THROW(source.swap(destination), std::runtime_error); // NOLINT(bugprone-use-after-move): Failed assignment retains the source.
			EXPECT_EQ(source.size(), 2u);
			EXPECT_EQ(destination.size(), 1u);
			EXPECT_EQ(throwing_vector_move::s_Live, 3);
		}

		throwing_vector_move::s_MovesLeft = -1;
		EXPECT_EQ(throwing_vector_move::s_Live, 0);
	}

	TEST(SmallVector, RvalueRangesAndDistinctSentinels)
	{
		azo::small_vector<int, 2> values;
		values.assign_range(std::initializer_list<int>{ 1, 4 });
		std::istringstream numbers("2 3");
		values.insert_range(std::ranges::next(values.cbegin()), std::ranges::istream_view<int>(numbers));
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 2, 3, 4 }));
		azo::array owning{ std::make_unique<int>(5), std::make_unique<int>(6) };
		azo::small_vector<std::unique_ptr<int>, 1> moved;
		moved.assign_range(std::ranges::subrange(std::make_move_iterator(owning.begin()), std::make_move_iterator(owning.end())));
		EXPECT_TRUE(std::ranges::equal(moved,
			azo::array{ 5, 6 },
			{},
			[](const auto & element)
			{
				return *element;
			}));
		EXPECT_EQ(owning.at(0), nullptr);
		EXPECT_EQ(owning.at(1), nullptr);
	}

	TEST(SmallVector, RandomizedMutationsMatchStdVector)
	{
		azo::small_vector<int, 4> values;
		std::vector<int> reference;
		std::mt19937 random(741); // NOLINT(bugprone-random-generator-seed): The mutation sequence must be reproducible.
		for (int step = 0; step < 4000; ++step)
		{
			const std::size_t index = reference.empty() ? 0 : random() % (reference.size() + 1);
			const int number		= static_cast<int>(random() % 500);
			switch (random() % 6) // NOLINT(bugprone-switch-missing-default-case): Modulo six reaches exactly the six listed cases.
			{
			case 0:
				values.push_back(number);
				reference.push_back(number);
				break;
			case 1:
				values.insert(std::ranges::next(values.begin(), static_cast<std::ptrdiff_t>(index)), number);
				reference.insert(std::ranges::next(reference.begin(), static_cast<std::ptrdiff_t>(index)), number);
				break;
			case 2:
			{
				const std::size_t count = random() % 6;
				values.insert(std::ranges::next(values.begin(), static_cast<std::ptrdiff_t>(index)), count, number);
				reference.insert(std::ranges::next(reference.begin(), static_cast<std::ptrdiff_t>(index)), count, number);
				break;
			}
			case 3:
				if (index < reference.size())
				{
					values.erase(std::ranges::next(values.begin(), static_cast<std::ptrdiff_t>(index)));
					reference.erase(std::ranges::next(reference.begin(), static_cast<std::ptrdiff_t>(index)));
				}

				break;
			case 4:
			{
				const std::size_t count = random() % 40;
				values.resize(count, number);
				reference.resize(count, number);
				break;
			}
			case 5: values.shrink_to_fit(); break;
			}

			ASSERT_TRUE(std::ranges::equal(values, reference)) << step;
		}
	}

} // namespace
