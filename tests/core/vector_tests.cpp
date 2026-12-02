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

#include <gtest/gtest.h>

#include <azoth/core/debug/assert.hpp>
#include <azoth/core/debug/bounds.hpp>
#include <azoth/core/memory/arena.hpp>
#include <azoth/core/memory/frame_allocator.hpp>
#include <azoth/core/memory/linear_arena.hpp>
#include <azoth/core/memory/resource_allocator.hpp>
#include <azoth/core/memory/tagged_heap.hpp>
#include <azoth/core/stl/allocator.hpp>
#include <azoth/core/stl/memory_resource.hpp>
#include <azoth/core/stl/vector.hpp>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
	class counting_resource final : public azo::memory_resource
	{
	public:
		counting_resource()										 = default;
		counting_resource(const counting_resource &)			 = delete;
		counting_resource & operator=(const counting_resource &) = delete;
		counting_resource(counting_resource &&)					 = delete;
		counting_resource & operator=(counting_resource &&)		 = delete;
		~counting_resource()									 = default;

		[[nodiscard]] void * allocate(std::size_t size, std::size_t alignment) AZO_NOEXCEPT override
		{
			void * allocation = azo::heap_allocate(size, alignment);
			m_live.push_back({
				.pointer   = allocation,
				.size	   = size,
				.alignment = alignment,
			});
			++m_allocations;

			return allocation;
		}

		void deallocate(void * pointer, std::size_t size, std::size_t alignment) AZO_NOEXCEPT override
		{
			const auto found = std::ranges::find(m_live, pointer, &record::pointer);
			if (found == m_live.end())
			{
				ADD_FAILURE() << "Deallocate of a pointer this resource never allocated";
				return;
			}

			const counting_resource::record record = *found;
			m_live.erase(found);
			EXPECT_EQ(record.size, size);
			EXPECT_EQ(record.alignment, alignment);
			azo::heap_deallocate(pointer, record.size, record.alignment);
		}

		[[nodiscard]] std::size_t live() const AZO_NOEXCEPT
		{
			return m_live.size();
		}

		[[nodiscard]] std::size_t allocations() const AZO_NOEXCEPT
		{
			return m_allocations;
		}

	private:
		struct record
		{
			void * pointer;
			std::size_t size;
			std::size_t alignment;
		};

		std::vector<record> m_live;
		std::size_t m_allocations = 0;
	};

	struct copy_counter
	{
		static inline int s_Copies = 0;
		static inline int s_Moves  = 0;

		int value = 0;

		explicit copy_counter(int number) : value(number) {}

		copy_counter(const copy_counter & other) : value(other.value)
		{
			++s_Copies;
		}

		copy_counter(copy_counter && other) AZO_NOEXCEPT : value(other.value)
		{
			++s_Moves;
		}

		copy_counter & operator=(const copy_counter & other)
		{
			value = other.value;
			++s_Copies;

			return *this;
		}

		copy_counter & operator=(copy_counter && other) AZO_NOEXCEPT
		{
			value = other.value;
			++s_Moves;

			return *this;
		}

		~copy_counter() = default;
	};

	struct throw_on_construct
	{
		int value = 0;

		explicit throw_on_construct(int number) : value(number)
		{
			if (number < 0)
			{
				throw std::runtime_error("ThrowOnConstruct constructor threw");
			}
		}
	};

	void count_down_or_throw(int & countdown, const char * what)
	{
		if (countdown == 0)
		{
			throw std::runtime_error(what);
		}

		if (countdown > 0)
		{
			--countdown;
		}
	}

	struct throwing_copy
	{
		static inline int s_CopiesBeforeThrow = -1;
		static inline int s_MovesBeforeThrow  = -1;
		static inline int s_Live			  = 0;

		std::string text;

		explicit throwing_copy(std::string value) : text(std::move(value))
		{
			++s_Live;
		}

		throwing_copy(const throwing_copy & other) : text(other.text)
		{
			count_down_or_throw(s_CopiesBeforeThrow, "ThrowingCopy copy threw");
			++s_Live;
		}

		// A move that may throw makes growth relocate through the copy above.
		throwing_copy(throwing_copy && other) AZO_NOEXCEPT_COND(false) : text(std::move(other.text)) // NOLINT(bugprone-unsafe-to-allow-exceptions): it throws by design.
		{
			count_down_or_throw(s_MovesBeforeThrow, "ThrowingCopy move threw");
			++s_Live;
		}

		throwing_copy & operator=(const throwing_copy &) = default;
		throwing_copy & operator=(throwing_copy &&)		 = default;

		~throwing_copy()
		{
			--s_Live;
		}
	};

	struct throw_on_default
	{
		static inline int s_ConstructionsBeforeThrow = -1;
		static inline int s_Live					 = 0;

		throw_on_default()
		{
			count_down_or_throw(s_ConstructionsBeforeThrow, "ThrowOnDefault constructor threw");
			++s_Live;
		}

		throw_on_default(const throw_on_default & /*other*/)
		{
			++s_Live;
		}

		throw_on_default(throw_on_default && /*other*/) AZO_NOEXCEPT
		{
			++s_Live;
		}

		throw_on_default & operator=(const throw_on_default &) = default;
		throw_on_default & operator=(throw_on_default &&)	   = default;

		~throw_on_default()
		{
			--s_Live;
		}
	};

	std::string long_text(const char * prefix, std::size_t index)
	{
		return prefix + std::to_string(index) + " is long enough to defeat small string storage";
	}

	template <class Allocator>
	azo::vector<std::string, Allocator> make_strings(counting_resource & resource, std::size_t count, const char * prefix)
	{
		azo::vector<std::string, Allocator> values(resource);
		for (std::size_t i = 0; i < count; ++i)
		{
			values.push_back(long_text(prefix, i));
		}

		return values;
	}

	template <class Vector>
	void expect_strings(const Vector & values, std::size_t count, const char * prefix)
	{
		ASSERT_EQ(values.size(), count);
		for (std::size_t i = 0; i < count; ++i)
		{
			EXPECT_EQ(azo::at(values, i), long_text(prefix, i));
		}
	}

	static_assert(sizeof(azo::vector<int>) <= sizeof(int *) + (2 * sizeof(azo::vector<int>::length_type)));
	static_assert(sizeof(azo::heap_allocator) == 1 && std::is_empty_v<azo::heap_allocator>);
	static_assert(std::is_nothrow_move_constructible_v<azo::vector<std::string>>);
	static_assert(std::is_nothrow_move_constructible_v<azo::vector<std::unique_ptr<int>>>);
	static_assert(std::is_default_constructible_v<azo::vector<int, azo::resource_allocator<>>>);
	static_assert(!std::is_default_constructible_v<azo::vector<int, azo::resource_allocator<counting_resource>>>);
	static_assert(std::is_convertible_v<azo::vector<int> &, std::span<int>>);
	static_assert(std::is_convertible_v<const azo::vector<int> &, std::span<const int>>);
	static_assert(azo::heap_allocator::SeparateStorage && azo::resource_allocator<azo::heap_resource>::SeparateStorage);
	static_assert(!azo::resource_allocator<>::SeparateStorage && !azo::resource_allocator<azo::frame_allocator<2>>::SeparateStorage);

	constexpr int checked_in_constant_evaluation(int value)
	{
		AZO_ASSERT(value > 0, "value must be positive", value);
		AZO_ENFORCE(value < 100, "value must be small", value);

		return value * 2;
	}

	static_assert(checked_in_constant_evaluation(6) == 12);

	constexpr bool build_int_vector_at_compile_time()
	{
		azo::vector<int> values;
		for (int number = 0; number < 64; ++number)
		{
			values.push_back(number);
		}

		values.reserve(100);

		azo::vector<int> copy(values);
		azo::vector<int> moved(std::move(copy));
		azo::vector<int> assigned;
		assigned = moved;
		assigned.erase_fast(0);
		assigned.resize(10);
		assigned.shrink_to_fit();
		moved = std::move(assigned);
		swap(moved, values);
		values.pop_back();
		values.resize(12, 7);

		const azo::vector<int> listed{ 1, 2, 3 };

		return values.size() == 12 && azo::at(values, 0) == 63 && azo::at(values, 8) == 8 && values.back() == 7 && moved.size() == 64 && moved.back() == 63 &&
			   moved.at(10) == 10 && listed == azo::vector<int>(listed.begin(), listed.end());
	}

	static_assert(build_int_vector_at_compile_time());

	struct tracked
	{
		int value  = 0;
		int * live = nullptr;

		constexpr tracked(int number, int & liveCount) : value(number), live(&liveCount)
		{
			++*live;
		}

		constexpr tracked(const tracked & other) : value(other.value), live(other.live)
		{
			++*live;
		}

		constexpr tracked(tracked && other) AZO_NOEXCEPT : value(std::exchange(other.value, -1)), live(other.live)
		{
			++*live;
		}

		// NOLINTNEXTLINE(bugprone-unhandled-self-assignment): Copies value onto itself and never touches live.
		constexpr tracked & operator=(const tracked & other)
		{
			value = other.value;

			return *this;
		}

		constexpr tracked & operator=(tracked && other) AZO_NOEXCEPT
		{
			value = std::exchange(other.value, -1);

			return *this;
		}

		constexpr ~tracked()
		{
			--*live;
		}
	};

	constexpr bool build_non_trivial_vector_at_compile_time()
	{
		int live	 = 0;
		bool correct = false;
		{
			azo::vector<tracked> values;
			for (int number = 0; number < 20; ++number)
			{
				values.emplace_back(number, live);
			}

			azo::vector<tracked> copy(values);
			azo::vector<tracked> moved(std::move(copy));
			moved.erase_fast(2, 5);
			moved.resize(10, tracked(99, live));
			values = moved;
			moved.push_back(azo::at(values, 0));
			azo::vector<tracked> assigned;
			assigned = std::move(moved);
			assigned.swap(values);
			correct = values.size() == 11 && azo::at(values, 2).value == 17 && azo::at(values, 10).value == 0 && assigned.size() == 10 && live == 21;
		}

		azo::vector<azo::vector<int>> rows;
		for (int row = 0; row < 8; ++row)
		{
			rows.emplace_back(static_cast<std::size_t>(row), row);
		}

		const azo::vector<azo::vector<int>> rowsCopy(rows);
		rows.erase_fast(0);

		return correct && live == 0 && rows.size() == 7 && azo::at(rows, 0).size() == 7 && azo::at(azo::at(rowsCopy, 7), 6) == 7 &&
			   azo::at(rowsCopy, 0).empty();
	}

	static_assert(build_non_trivial_vector_at_compile_time());

	struct immovable
	{
		static inline int s_Live = 0;

		std::string text = "slot";

		constexpr immovable()
		{
			if !consteval
			{
				++s_Live;
			}
		}

		immovable(const immovable &)			 = delete;
		immovable(immovable &&)					 = delete;
		immovable & operator=(const immovable &) = delete;
		immovable & operator=(immovable &&)		 = delete;

		constexpr ~immovable()
		{
			if !consteval
			{
				--s_Live;
			}
		}
	};

	static_assert(!std::is_copy_constructible_v<immovable> && !std::is_move_constructible_v<immovable>);

	constexpr bool construct_immovable_elements_at_compile_time()
	{
		const azo::vector<immovable> values(3);

		return values.size() == 3 && values.at(0).text == "slot" && values.at(2).text == "slot";
	}

	static_assert(construct_immovable_elements_at_compile_time());

	TEST(Vector, FixedSizeConstructionSupportsImmovableElements)
	{
		EXPECT_EQ(immovable::s_Live, 0);
		{
			azo::vector<immovable> values(4);
			EXPECT_EQ(values.size(), 4u);
			EXPECT_EQ(immovable::s_Live, 4);

			values.at(0).text = "first";
			EXPECT_EQ(values.at(3).text, "slot");
			const immovable * buffer = values.data();
			azo::vector<immovable> moved(std::move(values));
			EXPECT_EQ(moved.data(), buffer);
			EXPECT_EQ(moved.at(0).text, "first");
			EXPECT_EQ(immovable::s_Live, 4);
		}

		EXPECT_EQ(immovable::s_Live, 0);
	}

	TEST(Vector, FixedSizeImmovableElementsUseTheResourceAllocator)
	{
		counting_resource resource;
		EXPECT_EQ(immovable::s_Live, 0);
		{
			azo::vector<immovable, azo::resource_allocator<counting_resource>> values(3, resource);
			EXPECT_EQ(values.size(), 3u);
			EXPECT_EQ(resource.allocations(), 1u);
			EXPECT_EQ(resource.live(), 1u);
			EXPECT_EQ(immovable::s_Live, 3);
			EXPECT_EQ(values.at(2).text, "slot");
		}

		EXPECT_EQ(immovable::s_Live, 0);
		EXPECT_EQ(resource.live(), 0u);
	}

	struct const_value
	{
		const int value; // NOLINT(cppcoreguidelines-avoid-const-or-ref-data-members): the transfer test needs an element type that cannot be assigned.

		constexpr explicit const_value(int number) : value(number) {}
	};

	constexpr bool transfer_unassignable_elements_at_compile_time()
	{
		azo::vector<const_value> left;
		azo::vector<const_value> right;
		left.emplace_back(1);
		right.emplace_back(2);
		right.emplace_back(3);
		left = std::move(right);
		// NOLINTBEGIN(clang-analyzer-cplusplus.Move): A moved-from vector is empty and swappable by contract.
		swap(left, right);

		return left.empty() && right.size() == 2 && azo::at(right, 1).value == 3;
		// NOLINTEND(clang-analyzer-cplusplus.Move)
	}

	static_assert(transfer_unassignable_elements_at_compile_time());
	static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_assignable_v<azo::vector<throwing_copy>>);
	static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_swappable_v<azo::vector<throwing_copy>>);
	static_assert(!std::is_nothrow_move_assignable_v<azo::vector<throwing_copy, azo::resource_allocator<>>>);
	static_assert(!std::is_nothrow_swappable_v<azo::vector<throwing_copy, azo::resource_allocator<>>>);

	TEST(Vector, GrowthMovesNothrowMovableElementsWithoutCopying)
	{
		if (AZOTH_CONFIG_DISABLE_NOEXCEPT)
		{
			GTEST_SKIP() << "copy_counter is not nothrow movable with AZOTH_CONFIG_DISABLE_NOEXCEPT";
		}

		copy_counter::s_Copies = 0;
		copy_counter::s_Moves  = 0;
		azo::vector<copy_counter> values;
		for (int number = 0; number < 1000; ++number)
		{
			values.emplace_back(number);
		}

		EXPECT_EQ(copy_counter::s_Copies, 0);
		EXPECT_GT(copy_counter::s_Moves, 0);

		for (std::size_t i = 0; i < values.size(); ++i)
		{
			EXPECT_EQ(azo::at(values, i).value, static_cast<int>(i));
		}
	}

	TEST(Vector, AppendingItsOwnElementDuringGrowthReadsItBeforeTheBufferMoves)
	{
		azo::vector<std::string> values{ long_text("first ", 0) };
		ASSERT_EQ(values.size(), values.capacity());
		values.push_back(azo::at(values, 0));
		ASSERT_EQ(values.size(), values.capacity());
		values.emplace_back(azo::at(values, 1));
		values.resize(values.capacity() + 5, azo::at(values, 0));
		for (const std::string & text : values)
		{
			EXPECT_EQ(text, long_text("first ", 0));
		}
	}

	TEST(Vector, EraseFastFillsTheHoleFromTheEnd)
	{
		azo::vector<std::string> values{ "a", "b", "c", "d", "e", "f" };
		values.erase_fast(1);
		EXPECT_EQ(values, (azo::vector<std::string>{ "a", "f", "c", "d", "e" }));

		values.erase_fast(4);
		EXPECT_EQ(values, (azo::vector<std::string>{ "a", "f", "c", "d" }));

		values.erase_fast(0, 2);
		EXPECT_EQ(values, (azo::vector<std::string>{ "c", "d" }));
		values.push_back("e");
		values.erase_fast(0, 2);
		EXPECT_EQ(values, (azo::vector<std::string>{ "e" }));

		values.erase_fast(1, 1);
		EXPECT_EQ(values.size(), 1u);
	}

	TEST(Vector, EraseFastOfTheLastElementMovesNothing)
	{
		azo::vector<copy_counter> values;
		values.emplace_back(1);
		values.emplace_back(2);
		copy_counter::s_Copies = 0;
		copy_counter::s_Moves  = 0;
		values.erase_fast(1);
		values.erase_fast(0, 1);
		EXPECT_TRUE(values.empty());
		EXPECT_EQ(copy_counter::s_Moves, 0);
		EXPECT_EQ(copy_counter::s_Copies, 0);
	}

	TEST(Vector, UninitializedGrowthLeavesConstructionToTheCaller)
	{
		azo::vector<int> values(azo::CtorNoInitialize, 4);
		EXPECT_EQ(values.size(), 4u);
		EXPECT_EQ(values.capacity(), 4u);
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			azo::at(values, i) = static_cast<int>(i);
		}

		int & slot = values.push_back_uninitialized();
		slot	   = 10;
		EXPECT_EQ(values.size(), 5u);
		EXPECT_EQ(values.back(), 10);

		values.resize_uninitialized(values.capacity());
		EXPECT_EQ(values.size(), values.capacity());

		values.force_size(2);
		EXPECT_EQ(values.size(), 2u);
		EXPECT_EQ(azo::at(values, 1), 1);

		int & appended = values.push_back();
		EXPECT_EQ(appended, 0);
		EXPECT_EQ(values.size(), 3u);
	}

	TEST(Vector, ConstructorsAndShrinkKeepElements)
	{
		const azo::array source{ 4, 5, 6 };
		const azo::vector<int> fromRange(source.data(), std::to_address(source.end()));
		const azo::vector<int> listed{ 4, 5, 6 };
		EXPECT_EQ(fromRange, listed);
		EXPECT_EQ(azo::vector<int>(3, 9), (azo::vector<int>{ 9, 9, 9 }));
		EXPECT_EQ(azo::vector<int>(3), (azo::vector<int>{ 0, 0, 0 }));

		azo::vector<int> values(listed);
		values.reserve(64);
		EXPECT_EQ(values.capacity(), 64u);

		values.shrink_to_fit();
		EXPECT_EQ(values.capacity(), 3u);
		EXPECT_EQ(values, listed);
		values.clear();
		values.shrink_to_fit();
		EXPECT_EQ(values.capacity(), 0u);
		EXPECT_EQ(values.data(), nullptr);
	}

	TEST(Vector, CopyTakesTheDefaultAllocatorWhenThereIsOne)
	{
		counting_resource resource;
		counting_resource other;
		{
			azo::vector<int, azo::resource_allocator<>> source(resource);
			source.push_back(1);
			const azo::vector<int, azo::resource_allocator<>> copy(source);
			EXPECT_EQ(copy.get_allocator(), azo::resource_allocator<>(*azo::get_heap_resource()));
			EXPECT_EQ(copy, source);
			const azo::vector<int, azo::resource_allocator<>> extended(source, other);
			EXPECT_EQ(extended.get_allocator(), azo::resource_allocator<>(other));
			EXPECT_EQ(other.live(), 1u);

			azo::vector<int, azo::resource_allocator<counting_resource>> concrete(resource);
			concrete.push_back(2);
			const azo::vector<int, azo::resource_allocator<counting_resource>> concreteCopy(concrete);
			EXPECT_EQ(concreteCopy.get_allocator(), concrete.get_allocator());
			EXPECT_EQ(resource.live(), 3u);
		}

		EXPECT_EQ(resource.live(), 0u);
		EXPECT_EQ(other.live(), 0u);
	}

	template <class Allocator>
	class vector_transfer : public testing::Test
	{
	};

	using transfer_allocators = testing::Types<azo::resource_allocator<>, azo::resource_allocator<counting_resource>>;
	TYPED_TEST_SUITE(vector_transfer, transfer_allocators);

	TYPED_TEST(vector_transfer, MoveAssignWithEqualAllocatorsStealsTheBuffer)
	{
		counting_resource resource;
		{
			auto source					  = make_strings<TypeParam>(resource, 10, "source ");
			auto destination			  = make_strings<TypeParam>(resource, 3, "destination ");
			const std::string * buffer	  = source.data();
			const std::size_t allocations = resource.allocations();
			destination					  = std::move(source);
			EXPECT_EQ(destination.data(), buffer);
			EXPECT_EQ(resource.allocations(), allocations);
			EXPECT_EQ(resource.live(), 1u);
			EXPECT_EQ(destination.get_allocator(), TypeParam{ resource });
			expect_strings(destination, 10, "source ");
			// NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move): a moved-from vector is empty by contract.
			EXPECT_EQ(source.capacity(), 0u);
		}

		EXPECT_EQ(resource.live(), 0u);
	}

	TYPED_TEST(vector_transfer, MoveAssignWithUnequalAllocatorsMovesElementsAndKeepsTheDestinationAllocator)
	{
		counting_resource sourceResource;
		counting_resource destinationResource;
		{
			auto source						 = make_strings<TypeParam>(sourceResource, 10, "source ");
			auto destination				 = make_strings<TypeParam>(destinationResource, 3, "destination ");
			const std::string * sourceBuffer = source.data();
			destination						 = std::move(source);
			EXPECT_NE(destination.data(), sourceBuffer);
			EXPECT_EQ(destination.get_allocator(), TypeParam{ destinationResource });
			// NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move): A moved-from vector keeps its allocator.
			EXPECT_EQ(source.get_allocator(), TypeParam{ sourceResource });
			expect_strings(destination, 10, "source ");
			EXPECT_EQ(source.capacity(), 0u);
			EXPECT_EQ(sourceResource.live(), 0u);
			EXPECT_EQ(destinationResource.live(), 1u);
		}

		EXPECT_EQ(sourceResource.live(), 0u);
		EXPECT_EQ(destinationResource.live(), 0u);
	}

	TYPED_TEST(vector_transfer, CopyAssignKeepsTheDestinationAllocator)
	{
		counting_resource sourceResource;
		counting_resource destinationResource;
		{
			const auto source = make_strings<TypeParam>(sourceResource, 10, "source ");
			auto destination  = make_strings<TypeParam>(destinationResource, 3, "destination ");
			destination		  = source;
			EXPECT_EQ(destination.get_allocator(), TypeParam{ destinationResource });
			expect_strings(destination, 10, "source ");
			expect_strings(source, 10, "source ");
			EXPECT_EQ(sourceResource.live(), 1u);
			EXPECT_EQ(destinationResource.live(), 1u);
		}

		EXPECT_EQ(sourceResource.live(), 0u);
		EXPECT_EQ(destinationResource.live(), 0u);
	}

	TYPED_TEST(vector_transfer, SwapWithEqualAllocatorsExchangesBuffers)
	{
		counting_resource resource;
		{
			auto left						= make_strings<TypeParam>(resource, 4, "left ");
			auto right						= make_strings<TypeParam>(resource, 7, "right ");
			const std::string * leftBuffer	= left.data();
			const std::string * rightBuffer = right.data();
			const std::size_t allocations	= resource.allocations();
			swap(left, right);
			EXPECT_EQ(left.data(), rightBuffer);
			EXPECT_EQ(right.data(), leftBuffer);
			EXPECT_EQ(resource.allocations(), allocations);
			expect_strings(left, 7, "right ");
			expect_strings(right, 4, "left ");
		}

		EXPECT_EQ(resource.live(), 0u);
	}

	TYPED_TEST(vector_transfer, SwapWithUnequalAllocatorsMovesElementsAndEachSideKeepsItsAllocator)
	{
		counting_resource leftResource;
		counting_resource rightResource;
		{
			auto left  = make_strings<TypeParam>(leftResource, 4, "left ");
			auto right = make_strings<TypeParam>(rightResource, 7, "right ");
			left.swap(right);
			EXPECT_EQ(left.get_allocator(), TypeParam{ leftResource });
			EXPECT_EQ(right.get_allocator(), TypeParam{ rightResource });
			expect_strings(left, 7, "right ");
			expect_strings(right, 4, "left ");
			EXPECT_EQ(leftResource.live(), 1u);
			EXPECT_EQ(rightResource.live(), 1u);
		}

		EXPECT_EQ(leftResource.live(), 0u);
		EXPECT_EQ(rightResource.live(), 0u);
	}

	template <class Allocator, class Resource, class Owns>
	void exercise_vector_on(Resource & resource, Owns owns)
	{
		azo::vector<std::string, Allocator> empty(resource);
		const azo::vector<std::string, Allocator> emptyCopy(empty, Allocator{ resource });
		empty.reserve(0);
		empty.shrink_to_fit();
		EXPECT_EQ(emptyCopy.capacity(), 0u);

		azo::vector<std::string, Allocator> values(resource);
		for (std::size_t i = 0; i < 100; ++i)
		{
			values.push_back(long_text("value ", i));
		}

		EXPECT_TRUE(owns(values.data()));

		values.erase_fast(0);
		EXPECT_EQ(azo::at(values, 0), long_text("value ", 99));
		values.resize(50);
		values.shrink_to_fit();
		EXPECT_EQ(values.capacity(), 50u);
		EXPECT_TRUE(owns(values.data()));

		azo::vector<std::string, Allocator> moved(std::move(values));
		EXPECT_EQ(moved.size(), 50u);
		EXPECT_EQ(moved.get_allocator(), Allocator{ resource });

		const azo::vector<std::string, Allocator> copied(moved, Allocator{ resource });
		EXPECT_EQ(copied, moved);
		EXPECT_TRUE(owns(copied.data()));
		moved.clear();
		moved.shrink_to_fit();
		EXPECT_EQ(moved.data(), nullptr);
	}

	TEST(Vector, RunsOnArena)
	{
		azo::arena arena;
		auto owns = [&arena](const void *)
		{
			return arena.get_bytes_used() > 0;
		};
		exercise_vector_on<azo::resource_allocator<>>(arena, owns);
		exercise_vector_on<azo::resource_allocator<azo::arena>>(arena, owns);
	}

	TEST(Vector, RunsOnLinearArena)
	{
		azo::linear_arena arena(std::size_t{ 64 } * 1024);
		auto owns = [&arena](const void * pointer)
		{
			return arena.owns(pointer);
		};
		exercise_vector_on<azo::resource_allocator<>>(arena, owns);
		exercise_vector_on<azo::resource_allocator<azo::linear_arena>>(arena, owns);
	}

	TEST(Vector, RunsOnFrameAllocator)
	{
		azo::frame_allocator<2> frames(2, std::size_t{ 64 } * 1024);
		auto owns = [&frames](const void *)
		{
			return frames.used_this_frame() > 0;
		};
		exercise_vector_on<azo::resource_allocator<>>(frames, owns);
		frames.begin_frame();
		exercise_vector_on<azo::resource_allocator<azo::frame_allocator<2>>>(frames, owns);
	}

	TEST(Vector, RunsOnTaggedAllocator)
	{
		azo::tagged_heap heap(4, std::size_t{ 64 } * 1024);
		azo::tagged_allocator tagged(heap, 1);
		auto owns = [&tagged](const void *)
		{
			return tagged.blocks_owned() > 0;
		};
		exercise_vector_on<azo::resource_allocator<>>(tagged, owns);
		exercise_vector_on<azo::resource_allocator<azo::tagged_allocator>>(tagged, owns);
	}

	struct alignas(64) CacheLine
	{
		int value = 0;
	};

	template <class Vector>
	void expect_aligned_through_growth(Vector & values)
	{
		for (int number = 0; number < 100; ++number)
		{
			values.push_back(CacheLine{ number });
			EXPECT_EQ(std::bit_cast<std::uintptr_t>(values.data()) % alignof(CacheLine), 0u);
		}
	}

	TEST(Vector, OverAlignedElementsGetAlignedStorage)
	{
		azo::vector<CacheLine> heap;
		expect_aligned_through_growth(heap);
		counting_resource resource;

		{
			azo::vector<CacheLine, azo::resource_allocator<counting_resource>> counted(resource);
			expect_aligned_through_growth(counted);
		}

		EXPECT_EQ(resource.live(), 0u);
	}

	TEST(Vector, ThrowingConstructionDuringGrowthLeavesNoLiveAllocations)
	{
		counting_resource resource;
		{
			azo::vector<throw_on_construct, azo::resource_allocator<counting_resource>> values(resource);
			values.emplace_back(1);
			values.emplace_back(2);
			ASSERT_EQ(values.size(), values.capacity());
			const throw_on_construct * buffer = values.data();
			EXPECT_THROW(values.emplace_back(-1), std::runtime_error);
			EXPECT_EQ(resource.live(), 1u);
			EXPECT_EQ(values.data(), buffer);
			ASSERT_EQ(values.size(), 2u);
			EXPECT_EQ(azo::at(values, 1).value, 2);
		}

		EXPECT_EQ(resource.live(), 0u);
	}

	TEST(Vector, ThrowingCopyDuringRelocationLeavesTheVectorUnchanged)
	{
		counting_resource resource;
		throwing_copy::s_Live = 0;
		{
			azo::vector<throwing_copy, azo::resource_allocator<counting_resource>> values(resource);
			throwing_copy::s_CopiesBeforeThrow = -1;

			for (std::size_t i = 0; i < 4; ++i)
			{
				values.emplace_back(long_text("element ", i));
			}

			ASSERT_EQ(values.size(), values.capacity());
			const throwing_copy * buffer	   = values.data();
			throwing_copy::s_CopiesBeforeThrow = 2;
			EXPECT_THROW(values.emplace_back(long_text("appended ", 0)), std::runtime_error);
			throwing_copy::s_CopiesBeforeThrow = -1;
			EXPECT_EQ(throwing_copy::s_Live, 4);
			EXPECT_EQ(resource.live(), 1u);
			EXPECT_EQ(values.data(), buffer);
			ASSERT_EQ(values.size(), 4u);
			EXPECT_EQ(azo::at(values, 3).text, long_text("element ", 3));
		}

		EXPECT_EQ(throwing_copy::s_Live, 0);
		EXPECT_EQ(resource.live(), 0u);
	}

	TEST(Vector, ThrowingCopyInsideAConstructorLeavesNoLiveAllocations)
	{
		counting_resource resource;
		using vector		  = azo::vector<throwing_copy, azo::resource_allocator<counting_resource>>;
		throwing_copy::s_Live = 0;
		{
			const throwing_copy prototype(long_text("prototype ", 0));
			throwing_copy::s_CopiesBeforeThrow = 3;
			EXPECT_THROW(AZO_DISCARD(vector(8, prototype, resource)), std::runtime_error);
			throwing_copy::s_CopiesBeforeThrow = 5;
			EXPECT_THROW(AZO_DISCARD(vector(8, prototype, resource)), std::runtime_error);
			EXPECT_EQ(throwing_copy::s_Live, 1);

			throwing_copy::s_CopiesBeforeThrow = -1;
			const vector source(4, prototype, resource);
			throwing_copy::s_CopiesBeforeThrow = 2;
			EXPECT_THROW(AZO_DISCARD(vector(source)), std::runtime_error);
			throwing_copy::s_CopiesBeforeThrow = -1;
			EXPECT_EQ(throwing_copy::s_Live, 5);
			EXPECT_EQ(resource.live(), 1u);
		}

		EXPECT_EQ(throwing_copy::s_Live, 0);
		EXPECT_EQ(resource.live(), 0u);
	}

	TEST(Vector, ThrowingMoveDuringUnequalMoveAssignLeavesNoLiveAllocations)
	{
		counting_resource sourceResource;
		counting_resource destinationResource;
		using vector		  = azo::vector<throwing_copy, azo::resource_allocator<counting_resource>>;
		throwing_copy::s_Live = 0;
		{
			vector source(sourceResource);
			vector destination(destinationResource);

			for (std::size_t i = 0; i < 6; ++i)
			{
				source.emplace_back(long_text("source ", i));
			}

			destination.emplace_back(long_text("destination ", 0));
			throwing_copy::s_MovesBeforeThrow = 2;
			EXPECT_THROW(destination = std::move(source), std::runtime_error);
			throwing_copy::s_MovesBeforeThrow = -1;
			EXPECT_EQ(throwing_copy::s_Live, 6);
			EXPECT_TRUE(destination.empty());
			EXPECT_EQ(destinationResource.live(), 0u);
			// NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move): The move threw and the source still owns its buffer.
			EXPECT_EQ(source.size(), 6u);
			EXPECT_EQ(sourceResource.live(), 1u);
		}

		EXPECT_EQ(throwing_copy::s_Live, 0);
		EXPECT_EQ(sourceResource.live(), 0u);
		EXPECT_EQ(destinationResource.live(), 0u);
	}

	TEST(Vector, ThrowingValueConstructionInResizeDestroysWhatItBuilt)
	{
		counting_resource resource;
		{
			azo::vector<throw_on_default, azo::resource_allocator<counting_resource>> values(resource);
			throw_on_default::s_Live					 = 0;
			throw_on_default::s_ConstructionsBeforeThrow = -1;
			values.reserve(10);
			values.resize(2);
			throw_on_default::s_ConstructionsBeforeThrow = 3;
			EXPECT_THROW(values.resize(8), std::runtime_error);
			EXPECT_EQ(throw_on_default::s_Live, 2);
			EXPECT_EQ(values.size(), 2u);

			throw_on_default::s_ConstructionsBeforeThrow = 3;
			EXPECT_THROW(values.resize(20), std::runtime_error);
			throw_on_default::s_ConstructionsBeforeThrow = -1;
			EXPECT_EQ(throw_on_default::s_Live, 2);
			EXPECT_EQ(values.size(), 2u);
			EXPECT_EQ(resource.live(), 1u);
		}

		EXPECT_EQ(throw_on_default::s_Live, 0);
		EXPECT_EQ(resource.live(), 0u);
	}

	TEST(VectorDeathTest, SetAllocatorAfterAllocatingDies)
	{
		counting_resource first;
		counting_resource second;
		azo::vector<int, azo::resource_allocator<>> values(first);
		values.set_allocator(second);
		EXPECT_EQ(values.get_allocator(), azo::resource_allocator<>(second));

		values.push_back(1);
		EXPECT_EQ(second.live(), 1u);

		values.set_allocator(second);
		EXPECT_DEATH(values.set_allocator(first), "set_allocator");
	}

	TEST(VectorDeathTest, AtPastTheEndDies)
	{
		const azo::vector<int> values{ 1, 2, 3 };
		EXPECT_DEATH(AZO_DISCARD(values.at(3)), "index out of range");
	}

	TEST(VectorDeathTest, LengthBeyondTheLengthTypeDies)
	{
		azo::vector<char> values;
		EXPECT_DEATH(values.reserve(std::size_t{ std::numeric_limits<azo::vector<char>::length_type>::max() } + 1), "length overflow");
	}

	TEST(Vector, ContiguousRangesAndSelfAssignmentPreserveValues)
	{
		const std::vector<int> source{ 2, 4, 6, 8 };
		azo::vector<int> values(source.cbegin(), source.cend());
		EXPECT_TRUE(std::ranges::equal(values, source));

		values.assign(source.cbegin() + 1, source.cend());
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 4, 6, 8 }));

		values.assign(values.begin() + 1, values.end());
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 6, 8 }));

		values.assign(values.begin(), values.end());
		EXPECT_TRUE(std::ranges::equal(values, azo::array{ 6, 8 }));
		const int * empty = nullptr;
		values.assign(empty, empty);
		EXPECT_TRUE(values.empty());
		const azo::vector<int> emptyRange(empty, empty);
		EXPECT_TRUE(emptyRange.empty());
		const std::vector<int> emptySource;
		const azo::vector<int> emptyIterators(emptySource.cbegin(), emptySource.cend());
		EXPECT_TRUE(emptyIterators.empty());
	}

	TEST(Vector, FillAssignmentPreservesAliasedValuesThroughGrowthAndShrink)
	{
		azo::vector<std::string> values{ "one", "two", "three" };
		values.reserve(16);
		auto * original = values.data();
		values.assign(5, values.at(1));
		EXPECT_EQ(values.data(), original);
		EXPECT_EQ(values.size(), 5u);
		EXPECT_TRUE(std::ranges::all_of(values,
			[](const auto & value)
			{
				return value == "two";
			}));
		values.at(4) = "tail";
		values.assign(2, values.at(4));
		EXPECT_TRUE(std::ranges::equal(values, azo::array<std::string, 2>{ "tail", "tail" }));

		values.assign(values.capacity() + 1, values.at(0));
		EXPECT_TRUE(std::ranges::all_of(values,
			[](const auto & value)
			{
				return value == "tail";
			}));
		values.assign(0, values.at(0));
		EXPECT_TRUE(values.empty());
	}

	TEST(Vector, FillAssignmentFailureDestroysOnlyNewElements)
	{
		counting_resource resource;
		throwing_copy::s_CopiesBeforeThrow = -1;
		{
			const throwing_copy prototype("fill");
			azo::vector<throwing_copy, azo::resource_allocator<counting_resource>> values(resource);
			values.reserve(16);
			values.emplace_back("first");
			values.emplace_back("second");
			throwing_copy::s_CopiesBeforeThrow = 1;
			EXPECT_THROW(values.assign(8, prototype), std::runtime_error);
			EXPECT_EQ(values.size(), 2u);
			EXPECT_EQ(throwing_copy::s_Live, 3);
			throwing_copy::s_CopiesBeforeThrow = 1;
			EXPECT_THROW(values.assign(values.capacity() + 1, prototype), std::runtime_error);
			EXPECT_EQ(values.size(), 2u);
			EXPECT_EQ(throwing_copy::s_Live, 3);
			EXPECT_EQ(resource.live(), 1u);
			throwing_copy::s_CopiesBeforeThrow = -1;
		}

		EXPECT_EQ(throwing_copy::s_Live, 0);
		EXPECT_EQ(resource.live(), 0u);
	}

	TEST(Vector, EraseMovesSurvivorsAndDestroysRemovedElements)
	{
		int live = 0;
		{
			azo::vector<tracked> values;
			for (int index = 0; index < 5; ++index)
			{
				values.emplace_back(index, live);
			}

			const auto * survivor = values.erase(values.cbegin() + 1, values.cbegin() + 3);
			ASSERT_EQ(values.size(), 3u);
			EXPECT_EQ(live, 3);
			EXPECT_EQ(survivor, values.data() + 1);
			EXPECT_EQ(survivor->value, 3);
			EXPECT_EQ(values.at(2).value, 4);
			// EXPECT_EQ may read end() before the erase runs.
			const auto * pastLast = values.erase(values.cend() - 1);
			EXPECT_EQ(pastLast, values.end());
			EXPECT_EQ(live, 2);
			EXPECT_EQ(values.erase(values.cbegin(), values.cbegin()), values.begin());

			values.erase(values.cbegin(), values.cend());
			EXPECT_TRUE(values.empty());
			EXPECT_EQ(live, 0);
		}

		azo::vector<int> empty;
		EXPECT_EQ(empty.erase(empty.cbegin(), empty.cend()), empty.end());
	}

	TEST(Vector, RangeInsertAppendsBytes)
	{
		const azo::array source{ std::byte{ 1 }, std::byte{ 2 }, std::byte{ 3 }, std::byte{ 4 } };
		azo::vector<std::byte> bytes;
		const auto * inserted = bytes.insert(bytes.end(), source.begin(), source.end());
		EXPECT_EQ(inserted, bytes.begin());
		EXPECT_TRUE(std::ranges::equal(bytes, source));

		const auto * appended = bytes.insert(bytes.end(), source.data(), source.data() + source.size());
		EXPECT_EQ(appended, bytes.data() + source.size());
		ASSERT_EQ(bytes.size(), 8u);
		EXPECT_TRUE(std::ranges::equal(std::span(bytes.data() + 4, 4), source));
	}

	TEST(Vector, InsertOverloadsKeepOrderAndReturnTheFirstInsertedElement)
	{
		for (const bool spareCapacity : { false, true })
		{
			azo::vector<int> values{ 2, 5 };
			if (spareCapacity)
			{
				values.reserve(32);
			}

			const int first	   = 1;
			const auto * front = values.insert(values.cbegin(), first);
			EXPECT_EQ(front, values.begin());

			const auto * middle = values.insert(values.cbegin() + 2, 3);
			EXPECT_EQ(middle, values.begin() + 2);

			const auto * repeated = values.insert(values.cbegin() + 3, 2, 4);
			EXPECT_EQ(repeated, values.begin() + 3);

			const auto * listed = values.insert(values.cend(), { 6, 7 });
			EXPECT_EQ(listed, values.begin() + 6);
			EXPECT_EQ(values, (azo::vector<int>{ 1, 2, 3, 4, 4, 5, 6, 7 }));
		}
	}

	TEST(Vector, EmptyInsertionKeepsStorageAndPosition)
	{
		azo::vector<int> empty;
		const int * first = nullptr;
		EXPECT_EQ(empty.insert(empty.cend(), first, first), nullptr);
		EXPECT_EQ(empty.insert(empty.cend(), 0, 7), nullptr);
		EXPECT_EQ(empty.insert(empty.cend(), {}), nullptr);
		EXPECT_EQ(empty.capacity(), 0u);
		azo::vector<int> values{ 1, 2, 3 };
		const int * buffer = values.data();
		EXPECT_EQ(values.insert(values.cbegin() + 1, first, first), buffer + 1);
		EXPECT_EQ(values.insert(values.cend(), 0, 7), buffer + 3);
		EXPECT_EQ(values.data(), buffer);
		EXPECT_EQ(values, (azo::vector<int>{ 1, 2, 3 }));
	}

	TEST(Vector, InsertCopiesAliasedValuesAndRangesBeforeMovingElements)
	{
		for (const bool spareCapacity : { false, true })
		{
			azo::vector<std::string> single{ "first", "last" };
			azo::vector<std::string> repeated(single);
			azo::vector<std::string> range(single);
			if (spareCapacity)
			{
				single.reserve(16);
				repeated.reserve(16);
				range.reserve(16);
			}

			single.insert(single.cbegin(), single.back());
			EXPECT_EQ(single, (azo::vector<std::string>{ "last", "first", "last" }));

			repeated.insert(repeated.cbegin() + 1, 3, repeated.front());
			EXPECT_EQ(repeated, (azo::vector<std::string>{ "first", "first", "first", "first", "last" }));

			range.insert(range.cbegin() + 1, range.cbegin(), range.cend());
			EXPECT_EQ(range, (azo::vector<std::string>{ "first", "first", "last", "last" }));
		}
	}

	TEST(Vector, InsertMovesUniqueOwnership)
	{
		azo::vector<std::unique_ptr<int>> values;
		values.push_back(std::make_unique<int>(1));
		values.push_back(std::make_unique<int>(3));
		auto inserted		   = std::make_unique<int>(2);
		const int * allocation = inserted.get();
		const auto * middle	   = values.insert(values.cbegin() + 1, std::move(inserted));
		EXPECT_EQ(inserted, nullptr);
		EXPECT_EQ(middle, values.begin() + 1);
		EXPECT_EQ(middle->get(), allocation);
		ASSERT_EQ(values.size(), 3u);
		EXPECT_EQ(*values.at(0), 1);
		EXPECT_EQ(*values.at(1), 2);
		EXPECT_EQ(*values.at(2), 3);
	}

	struct tree_node
	{
		int Value = 0;
		azo::vector<tree_node> Children;
	};

	TEST(Vector, HoldsItsOwnElementType)
	{
		tree_node root;
		root.Value						   = 1;
		root.Children.emplace_back().Value = 2;
		const tree_node copy  = root;
		const tree_node moved = std::move(root);
		ASSERT_EQ(copy.Children.size(), 1u);
		EXPECT_EQ(copy.Children.front().Value, 2);
		ASSERT_EQ(moved.Children.size(), 1u);
		EXPECT_EQ(moved.Children.front().Value, 2);
	}

	TEST(Vector, GrowsAVectorOfMoveOnlyVectors)
	{
		azo::vector<azo::vector<std::unique_ptr<int>>> lanes;
		lanes.resize(1);
		lanes.front().push_back(std::make_unique<int>(7));
		const int * allocation = lanes.front().front().get();
		lanes.resize(9);
		ASSERT_EQ(lanes.size(), 9u);
		ASSERT_EQ(lanes.front().size(), 1u);
		EXPECT_EQ(lanes.front().front().get(), allocation);
	}

	TEST(Vector, InsertDestroysEveryConstructedElement)
	{
		int live = 0;
		{
			azo::vector<tracked> values;
			values.emplace_back(1, live);
			values.emplace_back(4, live);
			const tracked second(2, live);
			values.insert(values.cbegin() + 1, second);
			values.reserve(16);
			values.insert(values.cbegin() + 2, tracked(3, live));
			ASSERT_EQ(values.size(), 4u);
			EXPECT_EQ(live, 5);
			for (std::size_t index = 0; index < values.size(); ++index)
			{
				EXPECT_EQ(values.at(index).value, static_cast<int>(index) + 1);
			}
		}

		EXPECT_EQ(live, 0);
	}

	TEST(Vector, ThrowingInsertionDestroysPartialCopiesAndKeepsOriginalElements)
	{
		for (const bool spareCapacity : { false, true })
		{
			counting_resource resource;
			throwing_copy::s_CopiesBeforeThrow = -1;
			{
				const throwing_copy prototype("inserted");
				azo::vector<throwing_copy, azo::resource_allocator<counting_resource>> values(resource);
				values.emplace_back("first");
				values.emplace_back("last");
				if (spareCapacity)
				{
					values.reserve(16);
				}

				const throwing_copy * buffer	   = values.data();
				throwing_copy::s_CopiesBeforeThrow = 1;
				EXPECT_THROW(values.insert(values.cbegin() + 1, 3, prototype), std::runtime_error);
				throwing_copy::s_CopiesBeforeThrow = -1;
				EXPECT_EQ(values.data(), buffer);
				ASSERT_EQ(values.size(), 2u);
				EXPECT_EQ(values.at(0).text, "first");
				EXPECT_EQ(values.at(1).text, "last");
				EXPECT_EQ(throwing_copy::s_Live, 3);
				EXPECT_EQ(resource.live(), 1u);
			}

			EXPECT_EQ(throwing_copy::s_Live, 0);
			EXPECT_EQ(resource.live(), 0u);
		}
	}

	TEST(Vector, ByteVectorConvertsToAnOwningStringPreservingEveryByte)
	{
		static_assert(!std::is_convertible_v<const azo::vector<std::byte> &, std::string>);
		static_assert(std::is_constructible_v<std::string, const azo::vector<std::byte> &>);
		static_assert(!std::is_convertible_v<const azo::vector<int> &, std::string>);
		const azo::vector<std::byte> empty;
		const std::string emptyText = static_cast<std::string>(empty);
		EXPECT_TRUE(emptyText.empty());
		azo::vector<std::byte> bytes{ std::byte{ 'A' }, std::byte{ 0 }, std::byte{ 0x80 }, std::byte{ 0xff } };
		const std::string text = static_cast<std::string>(bytes);
		ASSERT_EQ(text.size(), bytes.size());
		EXPECT_EQ(text.at(0), 'A');
		EXPECT_EQ(text.at(1), '\0');
		EXPECT_EQ(static_cast<unsigned char>(text.at(2)), 0x80u);
		EXPECT_EQ(static_cast<unsigned char>(text.at(3)), 0xffu);
		bytes.at(0) = std::byte{ 'B' };
		bytes.clear();
		EXPECT_EQ(text.at(0), 'A');
		EXPECT_EQ(text.size(), 4u);
	}

	TEST(Vector, ByteStringConversionWorksWithAResourceAllocator)
	{
		counting_resource resource;
		std::string text;
		{
			const azo::vector<std::byte, azo::resource_allocator<counting_resource>> bytes({ std::byte{ 'O' }, std::byte{ 'K' } }, resource);
			text = static_cast<std::string>(bytes);
			EXPECT_EQ(text, "OK");
		}

		EXPECT_EQ(resource.live(), 0u);
		EXPECT_EQ(text, "OK");
	}

	TEST(VectorDeathTest, InsertRejectsOversizedCountsAndCombinedLengths)
	{
		azo::vector<int> empty;
		EXPECT_DEATH(empty.insert(empty.cend(), empty.max_size() + 1, 1), "length overflow");
		EXPECT_DEATH(empty.insert(empty.cend(), std::numeric_limits<std::size_t>::max(), 1), "length overflow");

		azo::vector<int> values{ 1 };
		EXPECT_DEATH(values.insert(values.cbegin(), values.max_size(), 2), "length overflow");
	}

	TEST(VectorDeathTest, MaxSizeRejectsOversizedAssignment)
	{
		azo::vector<int> values;
		EXPECT_EQ(values.max_size(),
			std::min<std::size_t>(std::numeric_limits<azo::vector<int>::length_type>::max(), std::numeric_limits<std::ptrdiff_t>::max() / sizeof(int)));
		EXPECT_DEATH(values.assign(values.max_size() + 1, 1), "length overflow");
	}

} // namespace
