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
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/hazard_pointer.hpp"
#include "azoth/core/stl/vector.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <type_traits>
#include <utility>

using namespace azo;

// NOLINTBEGIN(cppcoreguidelines-owning-memory): retire hands each raw object to the hazard pointer domain.
namespace
{
	struct tracked : hazard_pointer_obj_base<tracked>
	{
		explicit tracked(int initial) : value(initial)
		{
			s_Live.fetch_add(1, std::memory_order_relaxed);
		}

		tracked(const tracked &)			 = delete;
		tracked(tracked &&)					 = delete;
		tracked & operator=(const tracked &) = delete;
		tracked & operator=(tracked &&)		 = delete;

		~tracked()
		{
			s_Live.fetch_sub(1, std::memory_order_relaxed);
		}

		int value;
		static inline std::atomic<int> s_Live{ 0 };
	};

	struct leading_base
	{
		azo::array<std::uint64_t, 3> padding{ 1, 2, 3 };
	};

	struct offset_base : leading_base, hazard_pointer_obj_base<offset_base> // NOLINT(misc-multiple-inheritance): puts the base at a nonzero offset.
	{
		offset_base()
		{
			s_Live.fetch_add(1, std::memory_order_relaxed);
		}

		offset_base(const offset_base &)			 = delete;
		offset_base(offset_base &&)					 = delete;
		offset_base & operator=(const offset_base &) = delete;
		offset_base & operator=(offset_base &&)		 = delete;

		~offset_base()
		{
			s_Live.fetch_sub(1, std::memory_order_relaxed);
		}

		static inline std::atomic<int> s_Live{ 0 };
	};

	struct custom_deleted;

	struct counted_deleter
	{
		int tag			   = 0;
		int * calls		   = nullptr;
		int * seenTag	   = nullptr;
		const void ** seen = nullptr;

		void operator()(custom_deleted * object) const;
	};

	struct custom_deleted : hazard_pointer_obj_base<custom_deleted, counted_deleter>
	{
		int value = 0;
	};

	void counted_deleter::operator()(custom_deleted * object) const
	{
		++*calls;
		*seenTag = tag;
		*seen	 = object;
		delete object;
	}

	struct chained;

	struct chain_deleter
	{
		chained * next = nullptr;
		bool drain	   = false;

		void operator()(chained * object) const;

		static inline std::atomic<int> s_Depth{ 0 };
		static inline std::atomic<int> s_Deepest{ 0 };
	};

	struct chained : hazard_pointer_obj_base<chained, chain_deleter>
	{
		chained()
		{
			s_Live.fetch_add(1, std::memory_order_relaxed);
		}

		chained(const chained &)			 = delete;
		chained(chained &&)					 = delete;
		chained & operator=(const chained &) = delete;
		chained & operator=(chained &&)		 = delete;

		~chained()
		{
			s_Live.fetch_sub(1, std::memory_order_relaxed);
		}

		chained * successor = nullptr;
		static inline std::atomic<int> s_Live{ 0 };
	};

	void chain_deleter::operator()(chained * object) const
	{
		const int depth = s_Depth.fetch_add(1, std::memory_order_relaxed) + 1;
		int deepest		= s_Deepest.load(std::memory_order_relaxed);
		while (depth > deepest && !s_Deepest.compare_exchange_weak(deepest, depth, std::memory_order_relaxed))
		{
		}

		if (next != nullptr)
		{
			next->retire(chain_deleter{
				.next  = next->successor,
				.drain = drain,
			});
		}

		if (drain)
		{
			hazard_pointer_reclaim();
		}

		delete object;
		s_Depth.fetch_sub(1, std::memory_order_relaxed);
	}

	struct peak_counted;

	struct slow_deleter
	{
		void operator()(peak_counted * object) const;

		static inline std::atomic<int> s_Spins{ 0 };
	};

	struct peak_counted : hazard_pointer_obj_base<peak_counted, slow_deleter>
	{
		peak_counted()
		{
			const int live = s_Live.fetch_add(1, std::memory_order_relaxed) + 1;
			int peak	   = s_Peak.load(std::memory_order_relaxed);
			while (live > peak && !s_Peak.compare_exchange_weak(peak, live, std::memory_order_relaxed))
			{
			}
		}

		peak_counted(const peak_counted &)			   = delete;
		peak_counted(peak_counted &&)				   = delete;
		peak_counted & operator=(const peak_counted &) = delete;
		peak_counted & operator=(peak_counted &&)	   = delete;

		~peak_counted()
		{
			s_Live.fetch_sub(1, std::memory_order_relaxed);
		}

		static inline std::atomic<int> s_Live{ 0 };
		static inline std::atomic<int> s_Peak{ 0 };
	};

	void slow_deleter::operator()(peak_counted * object) const
	{
		for (int spin = 0; spin < 200; ++spin)
		{
			s_Spins.fetch_add(1, std::memory_order_relaxed);
		}

		delete object;
	}

	struct assignable : hazard_pointer_obj_base<assignable>
	{
		explicit assignable(int initial) : value(initial)
		{
			s_Live.fetch_add(1, std::memory_order_relaxed);
		}

		assignable(const assignable & other) : hazard_pointer_obj_base<assignable>(other), value(other.value)
		{
			s_Live.fetch_add(1, std::memory_order_relaxed);
		}

		assignable(assignable &&)				   = delete;
		assignable & operator=(const assignable &) = default;
		assignable & operator=(assignable &&)	   = delete;

		~assignable()
		{
			s_Live.fetch_sub(1, std::memory_order_relaxed);
		}

		int value;
		static inline std::atomic<int> s_Live{ 0 };
	};

	class hazard_pointer_test : public testing::Test
	{
	protected:
		void SetUp() override
		{
			hazard_pointer_reclaim();
			ASSERT_EQ(tracked::s_Live.load(), 0);
		}

		void TearDown() override
		{
			hazard_pointer_reclaim();
			EXPECT_EQ(tracked::s_Live.load(), 0);
		}
	};

	struct unrelated
	{
	};

	struct private_base : private hazard_pointer_obj_base<private_base>
	{
	};

	struct virtual_base : virtual hazard_pointer_obj_base<virtual_base>
	{
	};

	struct derived_from_protectable : tracked
	{
		derived_from_protectable() : tracked(0) {}
	};

	// NOLINTNEXTLINE(misc-multiple-inheritance): the two bases are the case under test.
	struct two_deleters : hazard_pointer_obj_base<two_deleters>, hazard_pointer_obj_base<two_deleters, void (*)(two_deleters *)>
	{
	};

	// NOLINTNEXTLINE(misc-multiple-inheritance): the inherited second base is the case under test.
	struct inherits_another : tracked, hazard_pointer_obj_base<inherits_another>
	{
	};
} // namespace

static_assert(detail_hazard_pointer::hazard_protectable<tracked>);
static_assert(detail_hazard_pointer::hazard_protectable<offset_base>);
static_assert(detail_hazard_pointer::hazard_protectable<custom_deleted>);
static_assert(!detail_hazard_pointer::hazard_protectable<unrelated>);
static_assert(!detail_hazard_pointer::hazard_protectable<int>);
static_assert(!detail_hazard_pointer::hazard_protectable<private_base>);
static_assert(!detail_hazard_pointer::hazard_protectable<virtual_base>);
static_assert(!detail_hazard_pointer::hazard_protectable<derived_from_protectable>);
static_assert(!detail_hazard_pointer::hazard_protectable<two_deleters>);
static_assert(!detail_hazard_pointer::hazard_protectable<inherits_another>);
static_assert(!detail_hazard_pointer::hazard_protectable<const tracked>, "const tracked has no hazard_pointer_obj_base<const tracked> base");

static_assert(sizeof(hazard_pointer_obj_base<tracked>) == 2 * sizeof(void *), "the default deleter takes no space");
static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_default_constructible_v<hazard_pointer>);
static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_constructible_v<hazard_pointer>);
static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_assignable_v<hazard_pointer>);
static_assert(!std::is_copy_constructible_v<hazard_pointer>);
static_assert(!std::is_copy_assignable_v<hazard_pointer>);
static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_swappable_v<hazard_pointer>);
static_assert(std::is_same_v<decltype(make_hazard_pointer()), hazard_pointer>);

TEST_F(hazard_pointer_test, DefaultConstructedIsEmpty)
{
	const hazard_pointer hazard;
	EXPECT_TRUE(hazard.empty());
}

TEST_F(hazard_pointer_test, MakeHazardPointerOwnsOne)
{
	const hazard_pointer hazard = make_hazard_pointer();
	EXPECT_FALSE(hazard.empty());
}

TEST_F(hazard_pointer_test, MoveConstructionTransfersOwnership)
{
	hazard_pointer source = make_hazard_pointer();
	hazard_pointer target(std::move(source));

	EXPECT_TRUE(source.empty()); // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move): the postcondition under test.
	EXPECT_FALSE(target.empty());

	hazard_pointer fromEmpty(std::move(source)); // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move): moving from an empty one is defined.
	EXPECT_TRUE(fromEmpty.empty());
}

TEST_F(hazard_pointer_test, MoveAssignmentTransfersOwnership)
{
	hazard_pointer source = make_hazard_pointer();
	hazard_pointer target;
	target = std::move(source);

	EXPECT_TRUE(source.empty()); // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move): the postcondition under test.
	EXPECT_FALSE(target.empty());

	target = hazard_pointer{};
	EXPECT_TRUE(target.empty());
}

TEST_F(hazard_pointer_test, SelfMoveAssignmentKeepsOwnership)
{
	hazard_pointer hazard = make_hazard_pointer();
	auto & alias		  = hazard;
	hazard				  = std::move(alias);

	EXPECT_FALSE(hazard.empty()); // NOLINT(bugprone-use-after-move): self move assignment has no effect.
}

TEST_F(hazard_pointer_test, SwapExchangesOwnership)
{
	hazard_pointer owning = make_hazard_pointer();
	hazard_pointer empty;

	owning.swap(empty);
	EXPECT_TRUE(owning.empty());
	EXPECT_FALSE(empty.empty());

	swap(owning, empty);
	EXPECT_FALSE(owning.empty());
	EXPECT_TRUE(empty.empty());
}

TEST_F(hazard_pointer_test, ProtectReturnsTheCurrentValue)
{
	auto * object = new tracked(7);
	std::atomic<tracked *> source{ object };
	hazard_pointer hazard = make_hazard_pointer();

	EXPECT_EQ(hazard.protect(source), object);
	EXPECT_EQ(hazard.protect(source)->value, 7);

	source.store(nullptr);
	EXPECT_EQ(hazard.protect(source), nullptr);

	object->retire();
}

TEST_F(hazard_pointer_test, TryProtectSucceedsWhenTheSourceIsUnchanged)
{
	auto * object = new tracked(1);
	std::atomic<tracked *> source{ object };
	hazard_pointer hazard = make_hazard_pointer();

	tracked * pointer = object;
	EXPECT_TRUE(hazard.try_protect(pointer, source));
	EXPECT_EQ(pointer, object);

	object->retire();
	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), 1) << "try_protect left the object unprotected";

	hazard.reset_protection();
}

TEST_F(hazard_pointer_test, TryProtectFailsAndReloadsWhenTheSourceChanged)
{
	auto * stale   = new tracked(1);
	auto * current = new tracked(2);
	std::atomic<tracked *> source{ current };
	hazard_pointer hazard = make_hazard_pointer();

	tracked * pointer = stale;
	EXPECT_FALSE(hazard.try_protect(pointer, source));
	EXPECT_EQ(pointer, current);

	stale->retire();
	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), 1) << "a failed try_protect kept protecting the old pointer";

	current->retire();
}

TEST_F(hazard_pointer_test, UnprotectedRetiredObjectIsReclaimed)
{
	auto * object = new tracked(3);
	object->retire();
	hazard_pointer_reclaim();

	EXPECT_EQ(tracked::s_Live.load(), 0);
}

TEST_F(hazard_pointer_test, ProtectedObjectSurvivesUntilProtectionEnds)
{
	auto * object = new tracked(4);
	std::atomic<tracked *> source{ object };
	hazard_pointer hazard	  = make_hazard_pointer();
	tracked * protectedObject = hazard.protect(source);

	source.store(nullptr);
	object->retire();
	hazard_pointer_reclaim();
	ASSERT_EQ(tracked::s_Live.load(), 1);
	EXPECT_EQ(protectedObject->value, 4);

	hazard.reset_protection();
	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), 0);
}

TEST_F(hazard_pointer_test, ResetProtectionWithAPointerProtects)
{
	auto * object		  = new tracked(5);
	hazard_pointer hazard = make_hazard_pointer();
	hazard.reset_protection(object);

	object->retire();
	hazard_pointer_reclaim();
	ASSERT_EQ(tracked::s_Live.load(), 1);

	hazard.reset_protection(static_cast<const tracked *>(nullptr));
	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), 0);
}

TEST_F(hazard_pointer_test, AssigningToARetiredObjectKeepsTheRetiredList)
{
	auto * older = new assignable(1);
	auto * held	 = new assignable(2);
	const assignable fresh(3);
	hazard_pointer hazard = make_hazard_pointer();
	hazard.reset_protection(held);

	older->retire();
	held->retire();
	*held = fresh;
	hazard_pointer_reclaim();
	EXPECT_EQ(assignable::s_Live.load(), 2) << "the assignment cut the older object off the retired list";
	EXPECT_EQ(held->value, 3);

	hazard.reset_protection();
	hazard_pointer_reclaim();
	EXPECT_EQ(assignable::s_Live.load(), 1);
}

TEST_F(hazard_pointer_test, ACopyOfARetiredObjectIsNotRetired)
{
	auto * original		  = new assignable(4);
	hazard_pointer hazard = make_hazard_pointer();
	hazard.reset_protection(original);
	original->retire();

	auto * copy = new assignable(*original);
	copy->retire();
	hazard_pointer_reclaim();
	EXPECT_EQ(assignable::s_Live.load(), 1);

	hazard.reset_protection();
	hazard_pointer_reclaim();
	EXPECT_EQ(assignable::s_Live.load(), 0);
}

TEST_F(hazard_pointer_test, DestroyingTheHazardPointerEndsProtection)
{
	auto * object = new tracked(8);
	{
		hazard_pointer hazard = make_hazard_pointer();
		hazard.reset_protection(object);
		object->retire();
		hazard_pointer_reclaim();
		ASSERT_EQ(tracked::s_Live.load(), 1);
	}

	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), 0);
}

TEST_F(hazard_pointer_test, MoveAssignmentEndsTheTargetsProtection)
{
	auto * first		  = new tracked(1);
	auto * second		  = new tracked(2);
	hazard_pointer target = make_hazard_pointer();
	hazard_pointer source = make_hazard_pointer();
	target.reset_protection(first);
	source.reset_protection(second);

	target = std::move(source);
	first->retire();
	second->retire();
	hazard_pointer_reclaim();

	EXPECT_EQ(tracked::s_Live.load(), 1) << "the overwritten hazard pointer kept its object or the moved one lost its";

	target.reset_protection();
}

TEST_F(hazard_pointer_test, SwapKeepsEachProtection)
{
	auto * object		 = new tracked(9);
	hazard_pointer first = make_hazard_pointer();
	hazard_pointer second;
	first.reset_protection(object);

	swap(first, second);
	object->retire();
	hazard_pointer_reclaim();
	ASSERT_EQ(tracked::s_Live.load(), 1);

	second = hazard_pointer{};
	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), 0);
}

TEST_F(hazard_pointer_test, ProtectsAnObjectWhoseBaseIsNotFirst)
{
	auto * object = new offset_base();
	EXPECT_NE(static_cast<const void *>(object), static_cast<const void *>(static_cast<hazard_pointer_obj_base<offset_base> *>(object)))
		<< "the layout this test needs did not happen";

	std::atomic<offset_base *> source{ object };
	hazard_pointer hazard = make_hazard_pointer();
	EXPECT_EQ(hazard.protect(source), object);

	object->retire();
	hazard_pointer_reclaim();
	ASSERT_EQ(offset_base::s_Live.load(), 1);

	hazard.reset_protection();
	hazard_pointer_reclaim();
	EXPECT_EQ(offset_base::s_Live.load(), 0);
}

TEST_F(hazard_pointer_test, RetireUsesTheGivenDeleter)
{
	int calls				   = 0;
	int seenTag				   = 0;
	const void * seen		   = nullptr;
	auto * object			   = new custom_deleted();
	const void * objectAddress = object;

	object->retire(counted_deleter{
		.tag	 = 3,
		.calls	 = &calls,
		.seenTag = &seenTag,
		.seen	 = &seen,
	});
	EXPECT_EQ(calls, 0) << "retire reclaimed before any scan";

	hazard_pointer_reclaim();
	EXPECT_EQ(calls, 1);
	EXPECT_EQ(seenTag, 3);
	EXPECT_EQ(seen, objectAddress);
}

TEST_F(hazard_pointer_test, ADeleterMayRetireAnotherObject)
{
	auto * second = new chained();
	auto * first  = new chained();
	first->retire(chain_deleter{ .next = second });

	hazard_pointer_reclaim();
	EXPECT_EQ(chained::s_Live.load(), 0);
}

TEST_F(hazard_pointer_test, ARetireInsideADeleterNeverNestsAReclamationPass)
{
	chain_deleter::s_Deepest.store(0);
	constexpr int parents = 6000;
	for (int index = 0; index < parents; ++index)
	{
		(new chained())->retire(chain_deleter{ .next = new chained() });
	}

	hazard_pointer_reclaim();
	EXPECT_EQ(chained::s_Live.load(), 0);
	EXPECT_EQ(chain_deleter::s_Deepest.load(), 1) << "a deleter ran inside another deleter";
}

TEST_F(hazard_pointer_test, ADrainInsideADeleterNeverNestsAReclamationPass)
{
	chain_deleter::s_Deepest.store(0);
	auto * head = new chained();
	auto * tail = head;
	for (int link = 1; link < 100; ++link)
	{
		tail->successor = new chained();
		tail			= tail->successor;
	}

	head->retire(chain_deleter{
		.next  = head->successor,
		.drain = true,
	});
	hazard_pointer_reclaim();
	EXPECT_EQ(chained::s_Live.load(), 0);
	EXPECT_EQ(chain_deleter::s_Deepest.load(), 1) << "hazard_pointer_reclaim inside a deleter ran a nested pass";
}

TEST_F(hazard_pointer_test, ManyHazardPointersAllProtect)
{
	constexpr int count = 700;
	azo::vector<hazard_pointer> hazards;
	azo::vector<tracked *> objects;
	hazards.reserve(count);
	objects.reserve(count);

	for (int index = 0; index < count; ++index)
	{
		objects.push_back(new tracked(index));
		hazards.push_back(make_hazard_pointer());
		hazards.back().reset_protection(objects.back());
	}

	for (tracked * object : objects)
	{
		object->retire();
	}

	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), count) << "an object behind one of many hazard pointers was reclaimed";

	hazards.clear();
	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), 0);
}

TEST_F(hazard_pointer_test, RetiringPastTheThresholdReclaimsWithoutADrain)
{
	constexpr int count = 20000;
	for (int index = 0; index < count; ++index)
	{
		(new tracked(index))->retire();
	}

	EXPECT_LT(tracked::s_Live.load(), count / 2) << "retire never reclaimed on its own";
}

TEST_F(hazard_pointer_test, DestroyedHazardPointersAreReused)
{
	for (int index = 0; index < 5000; ++index)
	{
		AZO_DISCARD(make_hazard_pointer());
	}

	constexpr int count = 3000;
	for (int index = 0; index < count; ++index)
	{
		(new tracked(index))->retire();
	}

	EXPECT_LT(tracked::s_Live.load(), count) << "short-lived hazard pointers grew the record list and with it the threshold";
}

TEST_F(hazard_pointer_test, ProtectionHeldOnAnotherThreadBlocksReclamation)
{
	auto * object = new tracked(10);
	std::atomic<tracked *> source{ object };
	std::atomic<int> stage{ 0 };

	std::thread reader(
		[&]
		{
			hazard_pointer hazard = make_hazard_pointer();
			const tracked * held  = hazard.protect(source);
			stage.store(1, std::memory_order_release);
			while (stage.load(std::memory_order_acquire) != 2)
			{
				std::this_thread::yield();
			}

			EXPECT_EQ(held->value, 10);
		});

	while (stage.load(std::memory_order_acquire) != 1)
	{
		std::this_thread::yield();
	}

	source.store(nullptr);
	object->retire();
	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), 1);

	stage.store(2, std::memory_order_release);
	reader.join();

	hazard_pointer_reclaim();
	EXPECT_EQ(tracked::s_Live.load(), 0);
}

namespace
{
	struct stress_node : hazard_pointer_obj_base<stress_node>
	{
		static constexpr std::uint32_t Alive = 0xA11CEu;

		explicit stress_node(int initial) : value(initial)
		{
			s_Live.fetch_add(1, std::memory_order_relaxed);
		}

		stress_node(const stress_node &)			 = delete;
		stress_node(stress_node &&)					 = delete;
		stress_node & operator=(const stress_node &) = delete;
		stress_node & operator=(stress_node &&)		 = delete;

		~stress_node()
		{
			magic.store(0, std::memory_order_relaxed);
			s_Live.fetch_sub(1, std::memory_order_relaxed);
		}

		std::atomic<std::uint32_t> magic{ Alive };
		int value;
		static inline std::atomic<int> s_Live{ 0 };
	};

	int run_readers_against_writers(int swaps, bool drainEveryRetire)
	{
		constexpr int readers = 4;
		constexpr int writers = 2;

		std::atomic<stress_node *> source{ new stress_node(0) };
		std::atomic<bool> done{ false };
		std::atomic<int> corrupt{ 0 };
		azo::vector<std::thread> threads;
		for (int reader = 0; reader < readers; ++reader)
		{
			threads.emplace_back(
				[&]
				{
					hazard_pointer hazard = make_hazard_pointer();
					while (!done.load(std::memory_order_acquire))
					{
						const stress_node * current = hazard.protect(source);
						for (int read = 0; read < 32; ++read)
						{
							if (current->magic.load(std::memory_order_relaxed) != stress_node::Alive)
							{
								corrupt.fetch_add(1, std::memory_order_relaxed);
							}
						}

						hazard.reset_protection();
					}
				});
		}

		for (int writer = 0; writer < writers; ++writer)
		{
			threads.emplace_back(
				[&, writer]
				{
					for (int swap = 0; swap < swaps; ++swap)
					{
						stress_node * previous = source.exchange(new stress_node((writer * swaps) + swap), std::memory_order_acq_rel);
						previous->retire();

						if (drainEveryRetire)
						{
							hazard_pointer_reclaim();
						}
					}
				});
		}

		for (int index = readers; index < readers + writers; ++index)
		{
			azo::at(threads, static_cast<std::size_t>(index)).join();
		}

		done.store(true, std::memory_order_release);

		for (int index = 0; index < readers; ++index)
		{
			azo::at(threads, static_cast<std::size_t>(index)).join();
		}

		source.exchange(nullptr)->retire();

		return corrupt.load();
	}
} // namespace

TEST_F(hazard_pointer_test, ConcurrentReadersNeverSeeAReclaimedObject)
{
	EXPECT_EQ(run_readers_against_writers(5000, true), 0);
}

TEST_F(hazard_pointer_test, ConcurrentRetiresReclaimThroughTheThreshold)
{
	constexpr int swaps = 20000;
	EXPECT_EQ(run_readers_against_writers(swaps, false), 0);
	EXPECT_LT(stress_node::s_Live.load(), swaps) << "no concurrent retire crossed the threshold";
}

TEST_F(hazard_pointer_test, ConcurrentRetiresStayBoundedByTheThreshold)
{
	constexpr int workers	= 8;
	constexpr int perWorker = 20000;
	peak_counted::s_Peak.store(0);

	azo::vector<std::thread> retirers;
	for (int worker = 0; worker < workers; ++worker)
	{
		retirers.emplace_back(
			[]
			{
				for (int index = 0; index < perWorker; ++index)
				{
					(new peak_counted())->retire();
				}
			});
	}

	for (std::thread & retirer : retirers)
	{
		retirer.join();
	}

	EXPECT_LT(peak_counted::s_Peak.load(), 20000) << "unreclaimed objects grew with the workload instead of staying near the threshold";
}

#ifndef NDEBUG
TEST(hazard_pointer_death, EmptyHazardPointerPreconditionsAssert)
{
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	std::atomic<tracked *> source{ nullptr };

	EXPECT_DEATH(
		{
			hazard_pointer hazard;
			tracked * pointer = nullptr;
			AZO_DISCARD(hazard.try_protect(pointer, source));
		},
		"try_protect on an empty hazard_pointer");
	EXPECT_DEATH(
		{
			hazard_pointer hazard;
			hazard.reset_protection(static_cast<const tracked *>(nullptr));
		},
		"reset_protection on an empty hazard_pointer");
	EXPECT_DEATH(
		{
			hazard_pointer hazard;
			hazard.reset_protection();
		},
		"reset_protection on an empty hazard_pointer");
}
#endif

// NOLINTEND(cppcoreguidelines-owning-memory)
