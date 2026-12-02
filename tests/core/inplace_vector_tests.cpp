#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/array.hpp"

#include <gtest/gtest.h>

#include <azoth/core/stl/inplace_vector.hpp>

#include <algorithm>
#include <bit>
#include <concepts>
#include <cstdint>
#include <iterator>
#include <memory>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <version>

namespace
{

	using int_vector = azo::inplace_vector<int, 8>;

	static_assert(std::ranges::contiguous_range<int_vector>);
	static_assert(std::ranges::contiguous_range<azo::inplace_vector<int, 0>>);
	static_assert(std::ranges::sized_range<int_vector>);
	static_assert(std::is_same_v<decltype(std::declval<int_vector &>().push_back(1)), void>);
	static_assert(std::is_same_v<decltype(std::declval<int_vector &>().emplace_back(1)), int &>);
	static_assert(!std::is_copy_constructible_v<azo::inplace_vector<std::unique_ptr<int>, 2>> &&
				  !std::is_copy_assignable_v<azo::inplace_vector<std::unique_ptr<int>, 2>>);
	static_assert(
		[]
		{
			azo::inplace_vector<int, 0> values;
			return values.begin() == values.end();
		}());
	static_assert(
		[]
		{
			int_vector values;
			values.push_back(1);
			values.emplace_back(3);
			values.insert(std::ranges::next(values.begin()), 2);
			values.erase(values.begin());
			return values.size() == 2 && values.at(0) == 2 && values.at(1) == 3;
		}());

	struct copy_only
	{
		explicit copy_only(int number) : value(number) {}

		copy_only(const copy_only &)			 = default;
		copy_only & operator=(const copy_only &) = default;
		copy_only(copy_only &&)					 = delete;
		copy_only & operator=(copy_only &&)		 = delete;
		~copy_only()							 = default;

		int value;
	};

	struct alignas(64) LifetimeProbe
	{
		static inline int s_Live = 0;

		explicit LifetimeProbe(int number) : value(number)
		{
			++s_Live;
		}

		LifetimeProbe(const LifetimeProbe & other) : value(other.value)
		{
			++s_Live;
		}

		LifetimeProbe(LifetimeProbe && other) AZO_NOEXCEPT : value(other.value)
		{
			++s_Live;
		}

		LifetimeProbe & operator=(const LifetimeProbe &) = default;
		LifetimeProbe & operator=(LifetimeProbe &&)		 = default;

		~LifetimeProbe()
		{
			--s_Live;
		}

		int value;
	};

	struct throw_on_copy
	{
		static inline int s_Live			  = 0;
		static inline bool s_Fail			  = false;
		static inline int s_CopiesBeforeThrow = -1;

		explicit throw_on_copy(int number) : value(number)
		{
			++s_Live;
		}

		throw_on_copy(const throw_on_copy & other) : value(other.value)
		{
			if (s_Fail || s_CopiesBeforeThrow == 0)
			{
				throw std::runtime_error("copy failed");
			}

			if (s_CopiesBeforeThrow > 0)
			{
				--s_CopiesBeforeThrow;
			}

			++s_Live;
		}

		throw_on_copy(throw_on_copy && other) AZO_NOEXCEPT : value(other.value)
		{
			++s_Live;
		}

		throw_on_copy & operator=(const throw_on_copy &) = default;
		throw_on_copy & operator=(throw_on_copy &&)		 = default;

		~throw_on_copy()
		{
			--s_Live;
		}

		int value;
	};

	struct alignas(64) AlignedValue
	{
		int value;
	};

	struct throw_on_move
	{
		static inline int s_Live			 = 0;
		static inline int s_MovesBeforeThrow = -1;
		static inline bool s_FailSwap		 = false;

		explicit throw_on_move(int number) : value(number)
		{
			++s_Live;
		}

		throw_on_move(const throw_on_move &)			 = delete;
		throw_on_move & operator=(const throw_on_move &) = delete;

		// NOLINTNEXTLINE(bugprone-exception-escape,performance-noexcept-move-constructor): Tests require a throwing element move.
		throw_on_move(throw_on_move && other) : value(other.value)
		{
			checkMove();
			++s_Live;
		}

		// NOLINTNEXTLINE(bugprone-exception-escape,performance-noexcept-move-constructor): Tests require a throwing element assignment.
		throw_on_move & operator=(throw_on_move && other)
		{
			checkMove();
			value = other.value;

			return *this;
		}

		~throw_on_move()
		{
			--s_Live;
		}

		// NOLINTNEXTLINE(bugprone-exception-escape,performance-noexcept-swap): Tests require a throwing element swap.
		friend void swap(throw_on_move & left, throw_on_move & right)
		{
			if (s_FailSwap)
			{
				throw std::runtime_error("swap failed");
			}

			std::ranges::swap(left.value, right.value);
		}

		int value;

	private:
		static void checkMove()
		{
			if (s_MovesBeforeThrow == 0)
			{
				throw std::runtime_error("move failed");
			}

			if (s_MovesBeforeThrow > 0)
			{
				--s_MovesBeforeThrow;
			}
		}
	};

	using throwing_vector = azo::inplace_vector<throw_on_move, 3>;
	static_assert(!std::is_nothrow_move_constructible_v<throwing_vector>);
	static_assert(!std::is_nothrow_move_assignable_v<throwing_vector>);
	static_assert(!std::is_nothrow_swappable_v<throwing_vector>);
	static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_constructible_v<int_vector>);
	static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_swappable_v<int_vector>);
	static_assert(!std::is_trivially_default_constructible_v<azo::detail_inplace_vector::storage<int, 8>>);

	TEST(InplaceVector, ConstructorsAssignmentAndContiguousIteration)
	{
		const int_vector counted(3, 7);
		EXPECT_TRUE(std::ranges::equal(counted, azo::array{ 7, 7, 7 }));

		int_vector values{ 1, 2, 3 };
		int_vector copied(values);
		EXPECT_EQ(copied, values);
		int_vector moved(std::move(copied));
		EXPECT_EQ(moved, values);
		EXPECT_TRUE(copied.empty()); // NOLINT(bugprone-use-after-move): Successful inplace_vector moves empty the source.

		const azo::array replacement{ 4, 5, 6 };
		moved.assign(replacement.begin(), replacement.end());
		EXPECT_TRUE(std::ranges::equal(moved, replacement));
		moved = { 9, 8 };
		EXPECT_TRUE(std::ranges::equal(moved, azo::array{ 9, 8 }));
		EXPECT_EQ((std::span{ moved.data(), moved.size() }.subspan(moved.size()).data()), moved.end());
		EXPECT_EQ(*moved.rbegin(), 8);
	}

	TEST(InplaceVector, InsertEraseAndResizeMatchVectorSemantics)
	{
		int_vector values{ 1, 4 };
		EXPECT_EQ(*values.insert(std::ranges::next(values.begin()), 2), 2);
		EXPECT_EQ(*values.emplace(std::ranges::next(values.begin(), 2), 3), 3);
		values.insert(values.end(), 2, 5);
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 2, 3, 4, 5, 5 }));

		EXPECT_EQ(*values.erase(std::ranges::next(values.begin()), std::ranges::next(values.begin(), 3)), 4);
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 4, 5, 5 }));

		values.resize(6, 9);
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 4, 5, 5, 9, 9 }));

		values.resize(2);
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 4 }));

		values.pop_back();
		EXPECT_EQ(values.back(), 1);
	}

	TEST(InplaceVector, RangeOperationsAndAliasedValueInsertion)
	{
		int_vector values{ 1, 2, 3 };
		values.insert(std::ranges::next(values.begin()), values.back());
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 3, 2, 3 }));

		const azo::array more{ 4, 5 };
		values.append_range(more);
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 3, 2, 3, 4, 5 }));

		values.insert_range(std::ranges::next(values.begin(), 2), std::span{ more });
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 3, 4, 5, 2, 3, 4, 5 }));

		values.assign_range(azo::array{ 7, 8 });
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 7, 8 }));

#ifdef __cpp_lib_containers_ranges
		int_vector fromRange(std::from_range, more);
		EXPECT_TRUE(std::ranges::equal(fromRange, more));
#endif
	}

	TEST(InplaceVector, FullCapacityFailsWithoutChangingElements)
	{
		using small_vector = azo::inplace_vector<int, 2>;
		EXPECT_DEATH(small_vector(3), "inplace_vector capacity exceeded");
		EXPECT_DEATH(small_vector(3, 9), "inplace_vector capacity exceeded");

		small_vector values{ 1, 2 };
		const azo::array overflow{ 3 };
		EXPECT_DEATH(values.push_back(3), "inplace_vector capacity exceeded");
		EXPECT_DEATH(values.insert(values.begin(), 1, 3), "inplace_vector capacity exceeded");
		EXPECT_DEATH(values.insert(values.begin(), overflow.begin(), overflow.end()), "inplace_vector capacity exceeded");
		EXPECT_DEATH(values.reserve(3), "inplace_vector capacity exceeded");
		EXPECT_DEATH(values.resize(3), "inplace_vector capacity exceeded");
		EXPECT_DEATH(values.assign(3, 9), "inplace_vector capacity exceeded");
		EXPECT_DEATH(values.append_range(azo::array{ 3 }), "inplace_vector capacity exceeded");
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 1, 2 }));
		EXPECT_EQ(values.capacity(), 2);
		EXPECT_EQ(values.max_size(), 2);
		EXPECT_DEATH(AZO_DISCARD(values.at(2)), "inplace_vector index out of range");

		azo::inplace_vector<int, 0> empty;
		EXPECT_EQ(empty.begin(), empty.end());
		EXPECT_DEATH(empty.emplace_back(1), "inplace_vector capacity exceeded");

		empty.assign(0, 1);
		EXPECT_EQ(empty.insert(empty.begin(), 0, 1), empty.end());
		EXPECT_EQ(empty.erase(empty.begin(), empty.end()), empty.end());
		empty.resize(0);
		azo::inplace_vector<int, 0>::reserve(0);
		azo::inplace_vector<int, 0>::shrink_to_fit();
	}

	TEST(InplaceVector, SupportsMoveOnlyAndOverAlignedValues)
	{
		azo::inplace_vector<std::unique_ptr<int>, 3> values;
		values.emplace_back(std::make_unique<int>(3));
		values.insert(values.begin(), std::make_unique<int>(2));
		EXPECT_EQ(**values.begin(), 2);
		EXPECT_EQ(**std::ranges::next(values.begin()), 3);

		azo::inplace_vector<AlignedValue, 2> aligned;
		aligned.push_back(AlignedValue{ 5 });
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(aligned.data()) % alignof(AlignedValue), 0u);

		azo::inplace_vector<LifetimeProbe, 2> observed;
		observed.emplace_back(7);
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(observed.data()) % alignof(LifetimeProbe), 0u);
		const auto & constObserved = observed;
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(constObserved.data()) % alignof(LifetimeProbe), 0u);
		EXPECT_EQ(constObserved.front().value, 7);
	}

	TEST(InplaceVector, EmptyErasePreservesElements)
	{
		azo::inplace_vector<std::string, 3> values{ "alpha", "beta", "gamma" };
		const auto * position = std::ranges::next(values.cbegin());
		EXPECT_EQ(values.erase(position, position), std::ranges::next(values.begin()));
		EXPECT_EQ(values.at(0), "alpha");
		EXPECT_EQ(values.at(1), "beta");
		EXPECT_EQ(values.at(2), "gamma");
	}

	TEST(InplaceVector, CopyAssignmentSupportsNonmovableElements)
	{
		azo::inplace_vector<copy_only, 3> source;
		source.emplace_back(4);
		source.emplace_back(5);
		azo::inplace_vector<copy_only, 3> destination;
		destination.emplace_back(1);
		destination = source;
		ASSERT_EQ(destination.size(), 2);
		EXPECT_EQ(destination.at(0).value, 4);
		EXPECT_EQ(destination.at(1).value, 5);

		const copy_only repeated{ 7 };
		destination.assign(3, repeated);
		EXPECT_EQ(destination.size(), 3);
		EXPECT_EQ(destination.at(2).value, 7);
	}

	TEST(InplaceVector, DestroysOnlyLiveElements)
	{
		LifetimeProbe::s_Live = 0;
		{
			azo::inplace_vector<LifetimeProbe, 4> values;
			values.emplace_back(1);
			values.emplace_back(2);
			EXPECT_EQ(LifetimeProbe::s_Live, 2);

			values.pop_back();
			EXPECT_EQ(LifetimeProbe::s_Live, 1);

			values.clear();
			EXPECT_EQ(LifetimeProbe::s_Live, 0);
			values.emplace_back(3);
		}

		EXPECT_EQ(LifetimeProbe::s_Live, 0);
	}

	TEST(InplaceVector, FailedAppendPreservesLivePrefix)
	{
		throw_on_copy::s_Live			   = 0;
		throw_on_copy::s_Fail			   = false;
		throw_on_copy::s_CopiesBeforeThrow = -1;

		{
			throw_on_copy source(1);
			azo::inplace_vector<throw_on_copy, 3> values;
			values.push_back(source);
			throw_on_copy::s_Fail = true;
			EXPECT_THROW(values.push_back(source), std::runtime_error);
			throw_on_copy::s_Fail = false;
			EXPECT_EQ(values.size(), 1);
			EXPECT_EQ(values.front().value, 1);
			EXPECT_EQ(throw_on_copy::s_Live, 2);
		}

		EXPECT_EQ(throw_on_copy::s_Live, 0);
	}

	TEST(InplaceVector, FailedRangeConstructionDestroysPartialPrefix)
	{
		throw_on_copy::s_Live			   = 0;
		throw_on_copy::s_Fail			   = false;
		throw_on_copy::s_CopiesBeforeThrow = -1;
		{
			const azo::array source{ throw_on_copy{ 1 }, throw_on_copy{ 2 }, throw_on_copy{ 3 } };
			throw_on_copy::s_CopiesBeforeThrow = 1;
			using probe_vector				   = azo::inplace_vector<throw_on_copy, 3>;
			EXPECT_THROW(probe_vector(source.begin(), source.end()), std::runtime_error);
			EXPECT_EQ(throw_on_copy::s_Live, 3);
		}

		throw_on_copy::s_CopiesBeforeThrow = -1;
		EXPECT_EQ(throw_on_copy::s_Live, 0);
	}

	TEST(InplaceVector, SwapExchangesUnequalSizes)
	{
		int_vector first{ 1 };
		int_vector second{ 2, 3, 4 };
		swap(first, second);
		EXPECT_TRUE(std::ranges::equal(first, azo::array{ 2, 3, 4 }));
		EXPECT_TRUE(std::ranges::equal(second, azo::array{ 1 }));
	}

	TEST(InplaceVector, PropagatesMoveAndSwapFailuresWithoutLeaking)
	{
		throw_on_move::s_Live			  = 0;
		throw_on_move::s_MovesBeforeThrow = -1;
		{
			throwing_vector source;
			source.emplace_back(1);
			source.emplace_back(2);
			throw_on_move::s_MovesBeforeThrow = 1;
			EXPECT_THROW(throwing_vector(std::move(source)), std::runtime_error);
			EXPECT_EQ(throw_on_move::s_Live, 2);
			EXPECT_EQ(source.size(), 2); // NOLINT(bugprone-use-after-move): Failed construction retains the source elements.
			EXPECT_EQ(source.back().value, 2);

			throwing_vector destination;
			destination.emplace_back(9);
			throw_on_move::s_MovesBeforeThrow = 1;
			EXPECT_THROW(destination = std::move(source), std::runtime_error);
			EXPECT_EQ(destination.size(), 1);
			EXPECT_EQ(destination.front().value, 1);
			EXPECT_EQ(throw_on_move::s_Live, 3);

			throw_on_move::s_MovesBeforeThrow = -1;
			throw_on_move::s_FailSwap		  = true;
			EXPECT_THROW(source.swap(destination), std::runtime_error); // NOLINT(bugprone-use-after-move): Failed assignment retains the source elements.
			throw_on_move::s_FailSwap = false;
			EXPECT_EQ(source.size(), 2);
			EXPECT_EQ(destination.size(), 1);
			EXPECT_EQ(throw_on_move::s_Live, 3);

			destination.clear();
			throw_on_move::s_MovesBeforeThrow = 1;
			EXPECT_THROW(source.swap(destination), std::runtime_error);
			EXPECT_EQ(source.size(), 2);
			EXPECT_EQ(destination.size(), 1);
			EXPECT_EQ(throw_on_move::s_Live, 3);
		}

		throw_on_move::s_MovesBeforeThrow = -1;
		EXPECT_EQ(throw_on_move::s_Live, 0);
	}

} // namespace
