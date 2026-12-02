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

#include "azoth/core/atomic/cc/fence.h"
#include "azoth/core/atomic/cc/integer.h"
#include "azoth/base/pp/discard.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <thread>
#include <type_traits>

extern "C"
{
	void azoth_atomic_test_escape(void * object);
	void azoth_atomic_test_escape_payload();
	void azoth_atomic_test_publish(azo_atomic_t(uint32_t) * storage, std::uint32_t value);
	std::uint32_t azoth_atomic_test_consume(azo_atomic_t(uint32_t) * storage);
	alignas(8) std::uint32_t g_AzothAtomicExchangePayload = 0;
}

namespace
{
	template <typename Storage>
	struct api;

#define AZOTH_ATOMIC_TEST_API(suffix, type, context)                                                                                                           \
	template <>                                                                                                                                                \
	struct api<azo_atomic_##suffix>                                                                                                                            \
	{                                                                                                                                                          \
		static constexpr auto Init			  = &internal_azoth_atomic_init_##suffix;                                                                          \
		static constexpr auto Destroy		  = &internal_azoth_atomic_destroy_##suffix;                                                                       \
		static constexpr auto Load			  = &internal_azoth_atomic_load_##suffix;                                                                          \
		static constexpr auto Store			  = &internal_azoth_atomic_store_##suffix;                                                                         \
		static constexpr auto Exchange		  = &internal_azoth_atomic_exchange_##suffix;                                                                      \
		static constexpr auto CompareExchange = &internal_azoth_atomic_compare_exchange_##suffix;                                                              \
		static constexpr auto FetchAdd		  = &internal_azoth_atomic_fetch_add_##suffix;                                                                     \
		static constexpr auto FetchSub		  = &internal_azoth_atomic_fetch_sub_##suffix;                                                                     \
		static constexpr auto FetchAnd		  = &internal_azoth_atomic_fetch_and_##suffix;                                                                     \
		static constexpr auto FetchOr		  = &internal_azoth_atomic_fetch_or_##suffix;                                                                      \
		static constexpr auto FetchXor		  = &internal_azoth_atomic_fetch_xor_##suffix;                                                                     \
		static constexpr auto Add			  = &internal_azoth_atomic_add_##suffix;                                                                           \
		static constexpr auto Sub			  = &internal_azoth_atomic_sub_##suffix;                                                                           \
		static constexpr auto BitAnd		  = &internal_azoth_atomic_and_##suffix;                                                                           \
		static constexpr auto BitOr			  = &internal_azoth_atomic_or_##suffix;                                                                            \
		static constexpr auto BitXor		  = &internal_azoth_atomic_xor_##suffix;                                                                           \
	};

	INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(AZOTH_ATOMIC_TEST_API, 0)

#undef AZOTH_ATOMIC_TEST_API

	void check(bool condition, const char * what)
	{
		if (!condition)
		{
			std::cerr << "FAILED: " << what << '\n';
			std::abort();
		}
	}

	template <class UInt, class Atomic>
	void check_width()
	{
		using ops = api<Atomic>;
		// Static because MSVC rejects a lambda that names a constexpr local function pointer (C2326).
		static constexpr auto load			  = ops::Load;
		static constexpr auto store			  = ops::Store;
		static constexpr auto exchange		  = ops::Exchange;
		static constexpr auto compareExchange = ops::CompareExchange;
		static_assert(std::is_standard_layout_v<Atomic>);
		static_assert(sizeof(Atomic) == sizeof(UInt));
		static_assert(alignof(Atomic) == sizeof(UInt));
		static_assert(offsetof(Atomic, opaque) == 0);
		static_assert(!std::is_convertible_v<UInt *, Atomic *>);
		static_assert(!std::is_invocable_v<decltype(load), UInt *>);
		static_assert(sizeof(std::array<Atomic, 3>) == 3 * sizeof(UInt));
		std::array<Atomic, 3> elements{};
		ops::Init(&elements[0], 1);
		ops::Init(&elements[1], 2);
		ops::Init(&elements[2], 3);
		check(exchange(&elements[1], 9) == 2, "array element has independent storage");
		check(load(&elements[0]) == 1 && load(&elements[1]) == 9 && load(&elements[2]) == 3, "array operations preserve adjacent elements");

		struct alignas(8) guarded_storage
		{
			UInt before = static_cast<UInt>(UINT64_C(0x193749abcd275861));
			Atomic storage{ 0 };
			UInt after = static_cast<UInt>(UINT64_C(0x8265439adef75321));
		} guarded;

		ops::Init(&guarded.storage, 0);

		const UInt highestBit = static_cast<UInt>(UInt{ 1 } << (std::numeric_limits<UInt>::digits - 1));
		const std::array<UInt, 5> values{ 0, 1, std::numeric_limits<UInt>::max(), highestBit, static_cast<UInt>(UINT64_C(0xa55a963cc3695aa5)) };
		for (UInt value : values)
		{
			store(&guarded.storage, value);
			check(load(&guarded.storage) == value, "load and store preserve every bit");
			const UInt replacement = static_cast<UInt>(~value);
			check(exchange(&guarded.storage, replacement) == value, "exchange returns the previous value");
			check(load(&guarded.storage) == replacement, "exchange writes the desired value");
			UInt expected = value;
			check(compareExchange(&guarded.storage, &expected, value) == 0, "compare-exchange fails on mismatch");
			check(expected == replacement, "failed compare-exchange updates expected");
			check(load(&guarded.storage) == replacement, "failed compare-exchange preserves storage");
			check(compareExchange(&guarded.storage, &expected, value) == 1, "compare-exchange succeeds on equality");
			check(expected == replacement, "successful compare-exchange preserves expected");
			check(load(&guarded.storage) == value, "successful compare-exchange writes desired");
			for (int repetition = 0; repetition != 1000; ++repetition)
			{
				expected = value;
				check(compareExchange(&guarded.storage, &expected, value) == 1, "strong compare-exchange does not fail spuriously");
			}

			check(guarded.before == static_cast<UInt>(UINT64_C(0x193749abcd275861)), "operations preserve the preceding object");
			check(guarded.after == static_cast<UInt>(UINT64_C(0x8265439adef75321)), "operations preserve the following object");
		}

		const int increments = sizeof(UInt) == 1 ? 40 : 5000;
		const int rounds	 = sizeof(UInt) == 1 ? 100 : 1;
		for (int round = 0; round != rounds; ++round)
		{
			store(&guarded.storage, 0);
			std::array<std::thread, 4> workers;
			for (std::thread & worker : workers)
			{
				worker = std::thread(
					[&]
					{
						for (int increment = 0; increment != increments; ++increment)
						{
							UInt expected = load(&guarded.storage);
							while (!compareExchange(&guarded.storage, &expected, static_cast<UInt>(expected + 1)))
							{
							}
						}
					});
			}

			for (std::thread & worker : workers)
			{
				worker.join();
			}

			check(load(&guarded.storage) == static_cast<UInt>(4 * increments), "contending compare-exchange loses no increments");
		}

		Atomic published{};
		ops::Init(&published, 0);
		azoth_atomic_test_escape(&g_AzothAtomicExchangePayload);
		std::thread publisher(
			[&]
			{
				for (std::uint32_t sequence = 1; sequence != 10001; ++sequence)
				{
					while (load(&published) != 0)
					{
					}

					g_AzothAtomicExchangePayload = sequence;
					check(exchange(&published, 1) == 0, "publication exchange observes the acknowledgment");
				}
			});

		for (std::uint32_t sequence = 1; sequence != 10001; ++sequence)
		{
			while (load(&published) == 0)
			{
			}

			check(g_AzothAtomicExchangePayload == sequence, "exchange publishes the ordinary payload");
			store(&published, 0);
		}

		publisher.join();

		Atomic left{ 0 };
		Atomic right{ 0 };
		azo_atomic_t(uint32_t) epoch{ 0 };
		azo_atomic_t(uint32_t) left_done{ 0 };
		azo_atomic_t(uint32_t) right_done{ 0 };
		ops::Init(&left, 0);
		ops::Init(&right, 0);
		internal_azoth_atomic_init_uint(&epoch, 0);
		internal_azoth_atomic_init_uint(&left_done, 0);
		internal_azoth_atomic_init_uint(&right_done, 0);
		UInt leftObserved  = 0;
		UInt rightObserved = 0;
		std::thread leftWorker(
			[&]
			{
				for (std::uint32_t round = 1; round != 2501; ++round)
				{
					while (internal_azoth_atomic_load_uint(&epoch) != round)
					{
					}

					store(&left, 1);
					leftObserved = load(&right);
					internal_azoth_atomic_store_uint(&left_done, round);
				}
			});

		std::thread rightWorker(
			[&]
			{
				for (std::uint32_t round = 1; round != 2501; ++round)
				{
					while (internal_azoth_atomic_load_uint(&epoch) != round)
					{
					}

					store(&right, 1);
					rightObserved = load(&left);
					internal_azoth_atomic_store_uint(&right_done, round);
				}
			});

		for (std::uint32_t round = 1; round != 2501; ++round)
		{
			store(&left, 0);
			store(&right, 0);
			internal_azoth_atomic_store_uint(&epoch, round);
			while (internal_azoth_atomic_load_uint(&left_done) != round || internal_azoth_atomic_load_uint(&right_done) != round)
			{
			}

			check(leftObserved != 0 || rightObserved != 0, "SC store buffering forbids two zero observations");
		}

		leftWorker.join();
		rightWorker.join();
		ops::Destroy(&left);
		ops::Destroy(&right);
		ops::Destroy(&published);
		ops::Destroy(&guarded.storage);
		for (Atomic & element : elements)
		{
			ops::Destroy(&element);
		}

		internal_azoth_atomic_destroy_uint(&epoch);
		internal_azoth_atomic_destroy_uint(&left_done);
		internal_azoth_atomic_destroy_uint(&right_done);
	}

	template <class UInt, class Atomic>
	void check_arithmetic()
	{
		using ops = api<Atomic>;

		struct alignas(8) guarded_storage
		{
			UInt before = static_cast<UInt>(UINT64_C(0x193749abcd275861));
			Atomic storage{ 0 };
			UInt after = static_cast<UInt>(UINT64_C(0x8265439adef75321));
		} guarded;

		ops::Init(&guarded.storage, 0);

		Atomic * storage	  = &guarded.storage;
		const UInt highestBit = static_cast<UInt>(UInt{ 1 } << (std::numeric_limits<UInt>::digits - 1));
		const std::array<UInt, 6> values{
			0, 1, std::numeric_limits<UInt>::max(), highestBit, static_cast<UInt>(highestBit - 1), static_cast<UInt>(UINT64_C(0xa55a963cc3695aa5))
		};
		for (UInt value : values)
		{
			for (UInt operand : values)
			{
				const UInt sum		   = static_cast<UInt>(value + operand);
				const UInt difference  = static_cast<UInt>(value - operand);
				const UInt conjunction = static_cast<UInt>(value & operand);
				const UInt disjunction = static_cast<UInt>(value | operand);
				const UInt exclusive   = static_cast<UInt>(value ^ operand);
				ops::Store(storage, value);
				check(ops::FetchAdd(storage, operand) == value && ops::Load(storage) == sum, "fetch_add wraps and returns the old value");
				ops::Store(storage, value);
				check(ops::FetchSub(storage, operand) == value && ops::Load(storage) == difference, "fetch_sub wraps and returns the old value");
				ops::Store(storage, value);
				check(ops::FetchAnd(storage, operand) == value && ops::Load(storage) == conjunction, "fetch_and returns the old value");
				ops::Store(storage, value);
				check(ops::FetchOr(storage, operand) == value && ops::Load(storage) == disjunction, "fetch_or returns the old value");
				ops::Store(storage, value);
				check(ops::FetchXor(storage, operand) == value && ops::Load(storage) == exclusive, "fetch_xor returns the old value");
				ops::Store(storage, value);
				ops::Add(storage, operand);
				check(ops::Load(storage) == sum, "add wraps");
				ops::Store(storage, value);
				ops::Sub(storage, operand);
				check(ops::Load(storage) == difference, "sub wraps");
				ops::Store(storage, value);
				ops::BitAnd(storage, operand);
				check(ops::Load(storage) == conjunction, "and writes the conjunction");
				ops::Store(storage, value);
				ops::BitOr(storage, operand);
				check(ops::Load(storage) == disjunction, "or writes the disjunction");
				ops::Store(storage, value);
				ops::BitXor(storage, operand);
				check(ops::Load(storage) == exclusive, "xor writes the exclusive disjunction");
			}

			check(guarded.before == static_cast<UInt>(UINT64_C(0x193749abcd275861)), "arithmetic preserves the preceding object");
			check(guarded.after == static_cast<UInt>(UINT64_C(0x8265439adef75321)), "arithmetic preserves the following object");
		}

		const int increments = sizeof(UInt) == 1 ? 30 : 5000;
		ops::Store(storage, 0);
		std::array<std::thread, 4> adders;
		for (std::thread & adder : adders)
		{
			adder = std::thread(
				[&]
				{
					for (int increment = 0; increment != increments; ++increment)
					{
						AZO_DISCARD(ops::FetchAdd(storage, 1));
						ops::Add(storage, 1);
					}
				});
		}

		for (std::thread & adder : adders)
		{
			adder.join();
		}

		check(ops::Load(storage) == static_cast<UInt>(8 * increments), "contending additions lose no increments");
		for (std::thread & subtracter : adders)
		{
			subtracter = std::thread(
				[&]
				{
					for (int increment = 0; increment != increments; ++increment)
					{
						AZO_DISCARD(ops::FetchSub(storage, 1));
						ops::Sub(storage, 1);
					}
				});
		}

		for (std::thread & subtracter : adders)
		{
			subtracter.join();
		}

		check(ops::Load(storage) == 0, "contending subtractions lose no decrements");

		std::array<std::thread, 4> togglers;
		for (unsigned owner = 0; owner != togglers.size(); ++owner)
		{
			togglers[owner] = std::thread(
				[&, owner]
				{
					const UInt own	  = static_cast<UInt>(1U << owner);
					const UInt shadow = static_cast<UInt>(1U << (owner + 4));
					for (int iteration = 0; iteration != 5000; ++iteration)
					{
						check((ops::FetchOr(storage, own) & own) == 0, "contending fetch_or sees only its own bit history");
						ops::BitXor(storage, shadow);
						check((ops::FetchXor(storage, shadow) & shadow) != 0, "contending fetch_xor keeps a neighbor's toggle");
						check((ops::FetchAnd(storage, static_cast<UInt>(~own)) & own) != 0, "contending fetch_and keeps a neighbor's set");
						ops::BitOr(storage, own);
						ops::BitAnd(storage, static_cast<UInt>(~own));
					}
				});
		}

		for (std::thread & toggler : togglers)
		{
			toggler.join();
		}

		check(ops::Load(storage) == 0, "contending bitwise retries lose no updates");
		check(guarded.before == static_cast<UInt>(UINT64_C(0x193749abcd275861)) && guarded.after == static_cast<UInt>(UINT64_C(0x8265439adef75321)),
			"contending arithmetic preserves neighbors");
		ops::Destroy(&guarded.storage);
	}
} // namespace

int main()
{
	check_arithmetic<std::uint8_t, azo_atomic_t(uint8_t)>();
	check_arithmetic<std::uint16_t, azo_atomic_t(uint16_t)>();
	check_arithmetic<std::uint32_t, azo_atomic_t(uint32_t)>();
	check_arithmetic<std::uint64_t, azo_atomic_t(uint64_t)>();
	azoth_atomic_thread_fence();
	azoth_atomic_signal_fence();

	check_width<std::uint8_t, azo_atomic_t(uint8_t)>();
	check_width<std::uint16_t, azo_atomic_t(uint16_t)>();
	check_width<std::uint32_t, azo_atomic_t(uint32_t)>();
	check_width<std::uint64_t, azo_atomic_t(uint64_t)>();

	azo_atomic_t(uint32_t) published{};
	internal_azoth_atomic_init_uint(&published, 0);
	azoth_atomic_test_escape_payload();
	std::thread publisher(
		[&]
		{
			for (std::uint32_t sequence = 1; sequence != 10001; ++sequence)
			{
				while (internal_azoth_atomic_load_uint(&published) != 0)
				{
				}

				azoth_atomic_test_publish(&published, sequence);
			}
		});

	for (std::uint32_t sequence = 1; sequence != 10001; ++sequence)
	{
		check(azoth_atomic_test_consume(&published) == sequence, "optimized caller preserves payload publication");
		internal_azoth_atomic_store_uint(&published, 0);
	}

	publisher.join();
	internal_azoth_atomic_destroy_uint(&published);
	std::cout << "All widths passed functional, contention, publication and SC checks.\n";
}
