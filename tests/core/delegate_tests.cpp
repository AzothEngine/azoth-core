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

// unique_delegate and fixed_delegate invoke const targets. function_ref also accepts mutable callables.

#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/array.hpp"
#include "azoth/core/delegates/delegate.hpp"
#include "azoth/core/delegates/event.hpp"
#include "azoth/core/delegates/fixed_delegate.hpp"
#include "azoth/core/delegates/function_ref.hpp"
#include "azoth/core/delegates/unique_delegate.hpp"
#include "azoth/core/stl/flat_hash_set.hpp"
#include "azoth/core/stl/vector.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>

using namespace azo;

namespace
{

	int free_add(int a, int b)
	{
		return a + b;
	}

	struct counter
	{
		int Total = 0;

		void add(int x)
		{
			Total += x;
		}

		[[nodiscard]] int get_total() const
		{
			return Total;
		}
	};

	// Too large for unique_delegate inline storage so it uses the heap.
	struct big_callable
	{
		azo::array<std::int64_t, 8> Pad{};
		std::int64_t Base = 0;

		std::int64_t operator()(std::int64_t x) const
		{
			return Base + x + Pad.front();
		}
	};

	int call_through(function_ref<int(int)> fn, int x)
	{
		return fn(x);
	}

	class event_move_counter
	{
		int * m_moves;

	public:
		explicit event_move_counter(int & moves) AZO_NOEXCEPT : m_moves(std::addressof(moves)) {}

		event_move_counter(event_move_counter const &)			   = delete;
		event_move_counter & operator=(event_move_counter const &) = delete;
		event_move_counter & operator=(event_move_counter &&)	   = delete;

		event_move_counter(event_move_counter && other) AZO_NOEXCEPT : m_moves(other.m_moves)
		{
			++*m_moves;
		}

		~event_move_counter() = default;

		void operator()() const {}
	};

	struct event_result_counts
	{
		int Live		= 0;
		int Moves		= 0;
		int ThrowOnMove = 0;
	};

	class tracked_event_result
	{
		event_result_counts * m_counts;

	public:
		explicit tracked_event_result(event_result_counts & counts) : m_counts(std::addressof(counts))
		{
			++m_counts->Live;
		}

		tracked_event_result(tracked_event_result const &)			   = delete;
		tracked_event_result & operator=(tracked_event_result const &) = delete;
		tracked_event_result & operator=(tracked_event_result &&)	   = delete;

		// NOLINTNEXTLINE(bugprone-unsafe-to-allow-exceptions): Exercise throwing result moves in event.
		tracked_event_result(tracked_event_result && other) AZO_NOEXCEPT_COND(false) : m_counts(other.m_counts)
		{
			if (++m_counts->Moves == m_counts->ThrowOnMove)
			{
				throw std::runtime_error("event result move failed");
			}

			++m_counts->Live;
		}

		~tracked_event_result()
		{
			--m_counts->Live;
		}
	};

	template <typename Signature, typename Argument>
	concept can_raise_event_with = requires(event<Signature> & ev, Argument && argument)
	{
		ev.raise(AZO_FWD(argument));
		ev(AZO_FWD(argument));
	};

	static_assert(!can_raise_event_with<void(std::unique_ptr<int>), std::unique_ptr<int>>);
	static_assert(can_raise_event_with<void(std::unique_ptr<int> const &), std::unique_ptr<int>>);
	static_assert(can_raise_event_with<void(std::unique_ptr<int> &&), std::unique_ptr<int>>);
	static_assert(can_raise_event_with<void(int &), int &>);

} // namespace

TEST(UniqueDelegate, DefaultConstructedIsEmpty)
{
	delegate<int(int)> d;
	EXPECT_TRUE(d.empty());
	EXPECT_FALSE(static_cast<bool>(d));
}

TEST(UniqueDelegate, NullptrConstructedIsEmpty)
{
	delegate<void()> d{ nullptr };
	EXPECT_TRUE(d.empty());
}

TEST(UniqueDelegate, InvokesLambdaReturningValue)
{
	delegate<int(int)> d{ [](int x)
		{
			return x * 3;
		} };
	EXPECT_FALSE(d.empty());
	EXPECT_TRUE(static_cast<bool>(d));
	EXPECT_EQ(d.invoke(4), 12);
	EXPECT_EQ(d(5), 15);
}

TEST(UniqueDelegate, InvokesVoidLambdaMutatingThroughCapture)
{
	int sink = 0;
	delegate<void(int)> d{ [&sink](int x)
		{
			sink += x;
		} };
	d(10);
	d(5);
	EXPECT_EQ(sink, 15);
}

TEST(UniqueDelegate, ReadsByValueCapture)
{
	int base = 100;
	delegate<int(int)> d{ [base](int x)
		{
			return base + x;
		} };

	base = 0;
	EXPECT_EQ(base, 0);
	EXPECT_EQ(d(5), 105);
}

TEST(UniqueDelegate, ForwardsMultipleParameters)
{
	delegate<int(int, int, int)> d{ [](int a, int b, int c)
		{
			return a + (b * c);
		} };
	EXPECT_EQ(d(1, 2, 3), 7);
}

TEST(UniqueDelegate, ForwardsByReference)
{
	delegate<void(int &)> d{ [](int & r)
		{
			r += 10;
		} };

	int v = 5;
	d(v);
	EXPECT_EQ(v, 15);
}

TEST(UniqueDelegate, ForwardsMoveOnlyArgument)
{
	delegate<int(std::unique_ptr<int>)> d{ [](std::unique_ptr<int> p)
		{
			return *p;
		} };
	EXPECT_EQ(d(std::make_unique<int>(11)), 11);
}

TEST(UniqueDelegate, MoveConstructionTransfersAndEmptiesSource)
{
	delegate<int(int)> source{ [](int x)
		{
			return x + 1;
		} };
	delegate<int(int)> moved{ std::move(source) };
	EXPECT_TRUE(source.empty()); // NOLINT(bugprone-use-after-move): A moved delegate must be empty.
	ASSERT_FALSE(moved.empty());
	EXPECT_EQ(moved(9), 10);
}

TEST(UniqueDelegate, MoveAssignmentReplacesAndDestroysOldTarget)
{
	auto sp = std::make_shared<int>(0);
	delegate<void()> d{ [sp] {} };
	EXPECT_EQ(sp.use_count(), 2);

	d = delegate<void()>{ [] {} };
	EXPECT_EQ(sp.use_count(), 1);
	EXPECT_FALSE(d.empty());
}

TEST(UniqueDelegate, SelfMoveAssignmentIsSafe)
{
	delegate<int()> d{ []
		{
			return 5;
		} };
	delegate<int()> & alias = d;
	d						= std::move(alias);
	ASSERT_FALSE(d.empty());
	EXPECT_EQ(d(), 5);
}

TEST(UniqueDelegate, SwapExchangesTargets)
{
	delegate<int()> a{ []
		{
			return 1;
		} };

	delegate<int()> b{ []
		{
			return 2;
		} };
	a.swap(b);
	EXPECT_EQ(a(), 2);
	EXPECT_EQ(b(), 1);
}

TEST(UniqueDelegate, ClearMakesEmpty)
{
	delegate<int()> d{ []
		{
			return 1;
		} };
	d.clear();
	EXPECT_TRUE(d.empty());
}

TEST(UniqueDelegateDeathTest, InvokeWhenEmptyTraps)
{
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	delegate<int()> d;
	EXPECT_DEATH(d.invoke(), "unique_delegate invoked while empty");
	EXPECT_DEATH(d(), "unique_delegate invoked while empty");
}

TEST(UniqueDelegate, BindFreeFunction)
{
	auto d = delegate<int(int, int)>::bind<&free_add>();
	EXPECT_EQ(d(3, 4), 7);
}

TEST(UniqueDelegate, BindMemberFunctionByReference)
{
	counter c;
	auto d = delegate<void(int)>::bind<counter, &counter::add>(c);
	d(5);
	d(7);
	EXPECT_EQ(c.Total, 12);
}

TEST(UniqueDelegate, BindMemberFunctionByPointer)
{
	counter c;
	auto d = delegate<void(int)>::bind<counter, &counter::add>(&c);
	d(3);
	EXPECT_EQ(c.Total, 3);
}

TEST(UniqueDelegateDeathTest, BindNullPointerTraps)
{
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	counter * c	  = nullptr;
	auto bindNull = [c]
	{
		AZO_DISCARD((delegate<void(int)>::bind<counter, &counter::add>(c)));
	};
	EXPECT_DEATH(bindNull(), "unique_delegate::bind requires a non-null object");
}

TEST(UniqueDelegate, HeapStoredCallableWorks)
{
	big_callable big;
	big.Base = 1000;
	delegate<std::int64_t(std::int64_t)> d{ big };
	EXPECT_EQ(d(5), 1005);
}

TEST(UniqueDelegate, HeapStoredCallableMovePreserves)
{
	big_callable big;
	big.Base = 50;
	delegate<std::int64_t(std::int64_t)> a{ big };
	delegate<std::int64_t(std::int64_t)> b{ std::move(a) };
	EXPECT_TRUE(a.empty()); // NOLINT(bugprone-use-after-move): A moved delegate must be empty.
	EXPECT_EQ(b(2), 52);
}

TEST(UniqueDelegate, DestroysStoredCallableInline)
{
	auto sp = std::make_shared<int>(0);
	{
		delegate<void()> d{ [sp] {} };
		EXPECT_EQ(sp.use_count(), 2);
	}

	EXPECT_EQ(sp.use_count(), 1);
}

TEST(UniqueDelegate, DestroysStoredCallableHeap)
{
	auto sp = std::make_shared<int>(0);
	{
		azo::array<std::int64_t, 8> pad{};
		delegate<void()> d{ [sp, pad]
			{
				AZO_DISCARD(pad);
			} };

		EXPECT_EQ(sp.use_count(), 2);
	}

	EXPECT_EQ(sp.use_count(), 1);
}

TEST(UniqueDelegate, DestroysMovedHeapCallableOnce)
{
	auto sp = std::make_shared<int>(0);
	{
		azo::array<std::int64_t, 8> pad{};
		delegate<void()> source{ [sp, pad]
			{
				AZO_DISCARD(pad);
			} };
		delegate<void()> target{ std::move(source) };
		EXPECT_EQ(sp.use_count(), 2);
	}

	EXPECT_EQ(sp.use_count(), 1);
}

TEST(UniqueDelegate, HoldsMoveOnlyCallable)
{
	delegate<int()> d{ [p = std::make_unique<int>(7)]
		{
			return *p;
		} };
	EXPECT_EQ(d(), 7);
	delegate<int()> moved{ std::move(d) };
	EXPECT_TRUE(d.empty()); // NOLINT(bugprone-use-after-move): A moved delegate must be empty.
	EXPECT_EQ(moved(), 7);
}

TEST(FixedDelegate, InvokesLambda)
{
	fixed_delegate<32, int(int)> d{ [](int x)
		{
			return x + 2;
		} };
	EXPECT_EQ(d(3), 5);
}

TEST(FixedDelegate, ImplicitConstructionFromLambda)
{
	fixed_delegate<32, int(int)> d = [](int x)
	{
		return x * 2;
	};
	EXPECT_EQ(d(4), 8);
}

TEST(FixedDelegate, MoveTransfersAndEmptiesSource)
{
	fixed_delegate<32, int()> a{ []
		{
			return 9;
		} };
	fixed_delegate<32, int()> b{ std::move(a) };
	EXPECT_TRUE(a.empty()); // NOLINT(bugprone-use-after-move): A moved delegate must be empty.
	EXPECT_EQ(b(), 9);
}

TEST(FixedDelegate, BindFreeFunctionAndMember)
{
	auto f = fixed_delegate<32, int(int, int)>::bind<&free_add>();
	EXPECT_EQ(f(2, 5), 7);

	counter c;
	auto m = fixed_delegate<32, void(int)>::bind<counter, &counter::add>(c);
	m(4);
	EXPECT_EQ(c.Total, 4);
}

TEST(FixedDelegateDeathTest, ClearMakesEmptyAndInvokeTraps)
{
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	fixed_delegate<32, int()> d{ []
		{
			return 1;
		} };
	d.clear();
	EXPECT_TRUE(d.empty());
	EXPECT_DEATH(d.invoke(), "fixed_delegate invoked while empty");
}

TEST(FixedDelegate, DestroysStoredCallable)
{
	auto sp = std::make_shared<int>(0);
	{
		fixed_delegate<32, void()> d{ [sp] {} };
		EXPECT_EQ(sp.use_count(), 2);
	}

	EXPECT_EQ(sp.use_count(), 1);
}

TEST(FunctionRef, DefaultIsEmpty)
{
	function_ref<void()> f;
	EXPECT_TRUE(f.empty());
	EXPECT_FALSE(static_cast<bool>(f));
}

TEST(FunctionRef, InvokesReferencedLambda)
{
	int sink	= 0;
	auto lambda = [&sink](int x)
	{
		sink += x;
	};
	function_ref<void(int)> f = lambda;
	f(3);
	f(4);
	EXPECT_EQ(sink, 7);
}

TEST(FunctionRef, ReturnsValue)
{
	auto lambda = [](int x)
	{
		return x * x;
	};
	function_ref<int(int)> f = lambda;
	EXPECT_EQ(f(5), 25);
}

TEST(FunctionRef, InvokesMutableCallable)
{
	auto counter = [n = 0] mutable
	{
		return ++n;
	};
	function_ref<int()> f = counter;
	EXPECT_EQ(f(), 1);
	EXPECT_EQ(f(), 2);
	EXPECT_EQ(f(), 3);
}

TEST(FunctionRef, BindFreeFunction)
{
	auto f = function_ref<int(int, int)>::bind<&free_add>();
	EXPECT_EQ(f(6, 1), 7);
}

TEST(FunctionRef, BindMemberFunction)
{
	counter c;
	auto f = function_ref<void(int)>::bind<counter, &counter::add>(c);
	f(8);
	EXPECT_EQ(c.Total, 8);
}

TEST(FunctionRefDeathTest, InvokeWhenEmptyTraps)
{
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	function_ref<int()> f;
	EXPECT_DEATH(f.invoke(), "function_ref invoked while empty");
}

TEST(FunctionRef, BindsConstMemberFunction)
{
	struct counter const counter{ .Total = 12 };
	auto f = function_ref<int()>::bind<struct counter const, &counter::get_total>(counter);
	EXPECT_EQ(f(), 12);
}

TEST(DelegateAliases, NullptrImplicitlyConstructsEmptyDelegates)
{
	function_ref<void()> ref		 = nullptr;
	fixed_delegate<32, void()> fixed = nullptr;
	delegate<void()> owning			 = nullptr;
	EXPECT_TRUE(ref.empty());
	EXPECT_TRUE(fixed.empty());
	EXPECT_TRUE(owning.empty());
}

TEST(DelegateAliases, InvocationMayDiscardResult)
{
	int calls	  = 0;
	auto callable = [&calls]
	{
		return ++calls;
	};
	function_ref<int()> ref			= callable;
	fixed_delegate<32, int()> fixed = callable;
	delegate<int()> owning{ callable };
	ref.invoke();
	fixed.invoke();
	owning.invoke();
	EXPECT_EQ(calls, 3);
}

TEST(FunctionRef, PassesAsParameter)
{
	const int result = call_through(
		[](int x)
		{
			return x + 100;
		},
		5);
	EXPECT_EQ(result, 105);
}

TEST(Event, SubscribeAndRaiseFiresHandler)
{
	event<void(int)> ev;
	int sink				   = 0;
	const event_subscription s = ev.subscribe(
		[&sink](int x)
		{
			sink += x;
		});
	EXPECT_TRUE(s.is_valid());
	ev.raise(5);
	EXPECT_EQ(sink, 5);
}

TEST(Event, FiresHandlersInSubscriptionOrder)
{
	event<void()> ev;
	azo::vector<int> order;
	const auto s1 = ev.subscribe(
		[&order]
		{
			order.push_back(1);
		});

	const auto s2 = ev.subscribe(
		[&order]
		{
			order.push_back(2);
		});

	const auto s3 = ev.subscribe(
		[&order]
		{
			order.push_back(3);
		});
	AZO_DISCARD(s1);
	AZO_DISCARD(s2);
	AZO_DISCARD(s3);
	ev();
	EXPECT_EQ(order, (azo::vector<int>{ 1, 2, 3 }));
}

TEST(Event, UnsubscribeStopsHandler)
{
	event<void()> ev;
	int calls				   = 0;
	const event_subscription s = ev.subscribe(
		[&calls]
		{
			++calls;
		});
	ev();
	EXPECT_TRUE(ev.unsubscribe(s));
	ev();
	EXPECT_EQ(calls, 1);
	EXPECT_TRUE(ev.empty());
}

TEST(Event, UnsubscribeUnknownOrInvalidReturnsFalse)
{
	event<void()> ev;
	EXPECT_FALSE(ev.unsubscribe(event_subscription{ 999 }));
	EXPECT_FALSE(ev.unsubscribe(event_subscription{}));
}

TEST(Event, SizeAndEmptyTrackSubscriptions)
{
	event<void()> ev;
	EXPECT_TRUE(ev.empty());
	EXPECT_EQ(ev.size(), 0u);
	const auto s1 = ev.subscribe([] {});
	const auto s2 = ev.subscribe([] {});
	AZO_DISCARD(s2);
	EXPECT_EQ(ev.size(), 2u);
	EXPECT_FALSE(ev.empty());
	EXPECT_TRUE(ev.unsubscribe(s1));
	EXPECT_EQ(ev.size(), 1u);
}

TEST(Event, OperatorPlusAndMinus)
{
	event<void()> ev;
	int calls				   = 0;
	const event_subscription s = (ev +=
								  [&calls]
								  {
									  ++calls;
								  });
	ev();
	ev -= s;
	ev();
	EXPECT_EQ(calls, 1);
}

TEST(Event, ClearRemovesAll)
{
	event<void()> ev;
	const auto s1 = ev.subscribe([] {});
	const auto s2 = ev.subscribe([] {});
	AZO_DISCARD(s1);
	AZO_DISCARD(s2);
	ev.clear();
	EXPECT_TRUE(ev.empty());
	EXPECT_EQ(ev.size(), 0u);
}

TEST(Event, NonVoidRaiseReturnsLastResult)
{
	event<int(int)> ev;
	const auto s1 = ev.subscribe(
		[](int x)
		{
			return x + 1;
		});

	const auto s2 = ev.subscribe(
		[](int x)
		{
			return x + 2;
		});
	AZO_DISCARD(s1);
	AZO_DISCARD(s2);
	EXPECT_EQ(ev.raise(10), 12);
}

TEST(EventDeathTest, NonVoidRaiseWithoutSubscribersTraps)
{
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	event<int()> ev;
	EXPECT_DEATH(ev.raise(), "event::raise has no subscriber to produce a result");
}

TEST(Event, CopiesValueArgumentsForEveryVoidHandler)
{
	event<void(std::string)> ev;
	azo::vector<std::string> received;
	std::string source = "message";
	auto handler	   = [&received, &source](std::string text)
	{
		source.clear();
		received.push_back(std::move(text));
	};
	AZO_DISCARD(ev.subscribe(handler));
	AZO_DISCARD(ev.subscribe(handler));
	ev.raise(source);
	EXPECT_TRUE(source.empty());
	EXPECT_EQ(received, (azo::vector<std::string>{ "message", "message" }));
}

TEST(Event, CopiesValueArgumentsForEveryNonVoidHandler)
{
	event<std::string(std::string)> ev;
	auto handler = [](std::string text)
	{
		return text;
	};
	AZO_DISCARD(ev.subscribe(handler));
	AZO_DISCARD(ev.subscribe(handler));
	EXPECT_EQ(ev.raise("message"), "message");
}

TEST(Event, DestroysEachResultOnceWhenLaterHandlerThrows)
{
	event_result_counts counts;
	event<tracked_event_result()> ev;
	AZO_DISCARD(ev.subscribe(
		[&counts]
		{
			return tracked_event_result(counts);
		}));
	AZO_DISCARD(ev.subscribe(
		[] -> tracked_event_result
		{
			throw std::runtime_error("event handler failed");
		}));
	EXPECT_THROW(AZO_DISCARD(ev.raise()), std::runtime_error);
	EXPECT_EQ(counts.Live, 0);

	ev.clear();
	EXPECT_TRUE(ev.empty());
}

TEST(Event, SharesMutableReferenceArguments)
{
	event<void(int &)> ev;
	auto handler = [](int & value)
	{
		++value;
	};
	AZO_DISCARD(ev.subscribe(handler));
	AZO_DISCARD(ev.subscribe(handler));
	int value = 0;
	ev.raise(value);
	EXPECT_EQ(value, 2);
}

TEST(Event, PreservesMoveOnlyReferenceArguments)
{
	int constTotal = 0;
	event<void(std::unique_ptr<int> const &)> constEvent;
	auto readConst = [&constTotal](std::unique_ptr<int> const & value)
	{
		constTotal += *value;
	};
	AZO_DISCARD(constEvent.subscribe(readConst));
	AZO_DISCARD(constEvent.subscribe(readConst));
	constEvent(std::make_unique<int>(7));
	EXPECT_EQ(constTotal, 14);

	azo::vector<std::unique_ptr<int>> consumed;
	event<void(std::unique_ptr<int> &&)> rvalueEvent;
	auto consumeRvalue = [&consumed](std::unique_ptr<int> && value)
	{
		consumed.push_back(std::move(value));
	};
	AZO_DISCARD(rvalueEvent.subscribe(consumeRvalue));
	AZO_DISCARD(rvalueEvent.subscribe(consumeRvalue));
	rvalueEvent(std::make_unique<int>(7));
	ASSERT_EQ(consumed.size(), 2);
	ASSERT_NE(consumed.front(), nullptr);
	EXPECT_EQ(*consumed.front(), 7);
	EXPECT_EQ(consumed.back(), nullptr);
}

TEST(Event, DestroysStoredResultWhenReturnMoveThrows)
{
	event_result_counts counts{ .ThrowOnMove = 2 };
	event<tracked_event_result()> ev;
	AZO_DISCARD(ev.subscribe(
		[&counts]
		{
			return tracked_event_result(counts);
		}));
	EXPECT_THROW(AZO_DISCARD(ev.raise()), std::runtime_error);
	EXPECT_EQ(counts.Live, 0);
}

TEST(Event, VoidRaiseWithoutSubscribersIsNoop)
{
	event<void()> ev;
	EXPECT_NO_THROW(ev.raise());
}

TEST(Event, SubscriptionIdsAreUnique)
{
	event<void()> ev;
	const auto a = ev.subscribe([] {});
	const auto b = ev.subscribe([] {});
	const auto c = ev.subscribe([] {});
	EXPECT_NE(a.get_id(), b.get_id());
	EXPECT_NE(b.get_id(), c.get_id());
	EXPECT_NE(a.get_id(), c.get_id());
}

TEST(Event, UnsubscribeDuringRaiseIsDeferredAndSafe)
{
	event<void()> ev;
	azo::vector<int> fired;
	event_subscription later;
	const auto first = ev.subscribe(
		[&]
		{
			fired.push_back(1);
			EXPECT_TRUE(ev.unsubscribe(later));
		});
	later = ev.subscribe(
		[&]
		{
			fired.push_back(2);
		});
	const auto last = ev.subscribe(
		[&]
		{
			fired.push_back(3);
		});
	AZO_DISCARD(first);
	AZO_DISCARD(last);

	ev();
	EXPECT_EQ(fired, (azo::vector<int>{ 1, 3 }));
	EXPECT_EQ(ev.size(), 2u);
}

TEST(Event, SubscribeDuringRaiseWithReserveIsSafe)
{
	event<void()> ev;
	ev.reserve(8);
	int firstCalls	 = 0;
	int addedCalls	 = 0;
	bool added		 = false;
	const auto first = ev.subscribe(
		[&]
		{
			++firstCalls;

			if (!added)
			{
				added		   = true;
				const auto sub = ev.subscribe(
					[&addedCalls]
					{
						++addedCalls;
					});
				AZO_DISCARD(sub);
			}
		});
	AZO_DISCARD(first);

	ev();
	EXPECT_EQ(firstCalls, 1);
	EXPECT_EQ(addedCalls, 0);

	ev();
	EXPECT_EQ(firstCalls, 2);
	EXPECT_EQ(addedCalls, 1);
}

TEST(Event, ReserveDuringVoidRaiseKeepsHandlersStable)
{
	event<void()> ev;
	int laterCalls = 0;
	AZO_DISCARD(ev.subscribe(
		[&ev]
		{
			ev.reserve(4096);
		}));
	AZO_DISCARD(ev.subscribe(
		[&laterCalls]
		{
			++laterCalls;
		}));
	ev.raise();
	EXPECT_EQ(laterCalls, 1);
	ev.raise();
	EXPECT_EQ(laterCalls, 2);
}

TEST(Event, ReserveDuringNonVoidRaiseKeepsHandlersStable)
{
	event<int()> ev;
	AZO_DISCARD(ev.subscribe(
		[&ev]
		{
			ev.reserve(4096);
			return 1;
		}));
	AZO_DISCARD(ev.subscribe(
		[]
		{
			return 2;
		}));
	EXPECT_EQ(ev.raise(), 2);
	EXPECT_EQ(ev.raise(), 2);
}

TEST(Event, StagedSubscriptionsKeepHandlerMovesLinear)
{
	constexpr int subscriptionCount = 32;
	int moves						= 0;
	int added						= 0;
	event<void()> ev;
	AZO_DISCARD(ev.subscribe(
		[&]
		{
			if (added < subscriptionCount)
			{
				++added;
				AZO_DISCARD(ev.subscribe(event_move_counter(moves)));
			}
		}));
	for (int raise = 0; raise < subscriptionCount; ++raise)
	{
		ev.raise();
	}

	EXPECT_EQ(ev.size(), subscriptionCount + 1);
	EXPECT_LT(moves, 8 * subscriptionCount);
}

TEST(Event, ReentrantRaiseIsSafe)
{
	event<void(int)> ev;
	int total	 = 0;
	const auto s = ev.subscribe(
		[&](int depth)
		{
			total += depth;
			if (depth > 0)
			{
				ev.raise(depth - 1);
			}
		});
	AZO_DISCARD(s);
	ev.raise(3);
	EXPECT_EQ(total, 3 + 2 + 1 + 0);
}

TEST(Event, SubscriptionIdsUniqueAcrossThreads)
{
	constexpr int threadCount = 8;
	constexpr int perThread	  = 256;
	azo::vector<azo::vector<std::uint64_t>> perThreadIds(threadCount);
	azo::vector<std::thread> threads;
	threads.reserve(threadCount);
	for (int t = 0; t < threadCount; ++t)
	{
		threads.emplace_back(
			[&perThreadIds, t]
			{
				event<void()> ev;
				auto & ids = perThreadIds.at(static_cast<std::size_t>(t));
				ids.reserve(perThread);
				for (int i = 0; i < perThread; ++i)
				{
					const event_subscription s = ev.subscribe([] {});
					ids.push_back(s.get_id());
				}
			});
	}

	for (std::thread & th : threads)
	{
		th.join();
	}

	azo::flat_hash_set<std::uint64_t> seen;
	std::size_t total = 0;
	for (const azo::vector<std::uint64_t> & ids : perThreadIds)
	{
		for (const std::uint64_t id : ids)
		{
			seen.insert(id);
			++total;
		}
	}

	EXPECT_EQ(seen.size(), total);
}

TEST(EventView, SubscribeAndUnsubscribeThroughView)
{
	event<void(int)> ev;
	event_view<void(int)> view = ev.view();
	int sink				   = 0;
	const event_subscription s = view.subscribe(
		[&sink](int x)
		{
			sink += x;
		});
	ev.raise(4);
	EXPECT_EQ(sink, 4);
	EXPECT_TRUE(view.unsubscribe(s));
	ev.raise(4);
	EXPECT_EQ(sink, 4);
}

TEST(EventView, ReflectsOwnerSizeAndEmpty)
{
	event<void()> ev;
	event_view<void()> view = ev.view();
	EXPECT_TRUE(view.empty());
	const auto s = view.subscribe([] {});
	AZO_DISCARD(s);
	EXPECT_FALSE(view.empty());
	EXPECT_EQ(view.size(), 1u);
	EXPECT_TRUE(static_cast<bool>(view));
}

TEST(EventView, OperatorPlusAndMinusThroughView)
{
	event<void()> ev;
	event_view<void()> view	   = ev.view();
	int calls				   = 0;
	const event_subscription s = (view +=
								  [&calls]
								  {
									  ++calls;
								  });
	ev();
	view -= s;
	ev();
	EXPECT_EQ(calls, 1);
}

TEST(EventView, DefaultViewIsEmpty)
{
	event_view<void()> view;
	EXPECT_TRUE(view.empty());
	EXPECT_FALSE(static_cast<bool>(view));
	EXPECT_EQ(view.size(), 0u);
}

TEST(EventViewDeathTest, DefaultViewSubscribeTraps)
{
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	event_view<void()> view;
	EXPECT_DEATH(AZO_DISCARD(view.subscribe([] {})), "event_view is not bound to an event");
}

TEST(DelegateAliases, ActionAndPredicateAndDelegateType)
{
	static_assert(std::is_same_v<delegate<void(int)>, unique_delegate<void(int)>>);

	int sink = 0;
	azo::action<int> action{ [&sink](int x)
		{
			sink += x;
		} };
	action(5);
	EXPECT_EQ(sink, 5);

	azo::predicate<int> isEven{ [](int x)
		{
			return x % 2 == 0;
		} };
	EXPECT_TRUE(isEven(4));
	EXPECT_FALSE(isEven(3));
}
