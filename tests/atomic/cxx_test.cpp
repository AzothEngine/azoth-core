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

#include "azoth/core/atomic/min_max.hpp"
#include "azoth/core/atomic/padded.hpp"
#include "azoth/core/atomic/shared.hpp"
#include "azoth/core/atomic/wait.hpp"
#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/discard.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <thread>
#include <type_traits>
#include <vector>

#if AZOTH_OS_POSIX
	#include <sys/mman.h>
	#include <sys/wait.h>
	#include <unistd.h>
#endif

namespace
{
	using namespace std::chrono_literals;

	int g_Failures = 0;

	void check(const bool passed, const char * what, const int line)
	{
		if (!passed)
		{
			std::fprintf(stderr, "FAILED line %d: %s\n", line, what);
			++g_Failures;
		}
	}

#define CHECK(condition) check((condition), #condition, __LINE__)

	using azo::detail_atomic::load_part;
	static_assert(load_part(std::memory_order_relaxed) == std::memory_order_relaxed && load_part(std::memory_order_consume) == std::memory_order_consume &&
				  load_part(std::memory_order_acquire) == std::memory_order_acquire && load_part(std::memory_order_release) == std::memory_order_relaxed &&
				  load_part(std::memory_order_acq_rel) == std::memory_order_acquire && load_part(std::memory_order_seq_cst) == std::memory_order_seq_cst);

	template <typename T>
	void check_integer_min_max()
	{
		constexpr T lowest	= std::numeric_limits<T>::lowest();
		constexpr T highest = std::numeric_limits<T>::max();

		std::atomic<T> object{ 0 };
		CHECK(azo::atomic_fetch_max(&object, highest) == 0);
		CHECK(azo::atomic_fetch_max(&object, T{ 1 }) == highest);
		CHECK(object.load() == highest);
		CHECK(azo::atomic_fetch_min(&object, lowest) == highest);
		CHECK(azo::atomic_fetch_min(&object, T{ 0 }) == lowest);
		CHECK(object.load() == lowest);
		CHECK(azo::atomic_fetch_max_explicit(&object, T{ 7 }, std::memory_order_acq_rel) == lowest);
		CHECK(azo::atomic_fetch_min_explicit(&object, T{ 3 }, std::memory_order_release) == T{ 7 });
		CHECK(object.load() == T{ 3 });

		T plain = 5;
		CHECK(azo::atomic_fetch_max(std::atomic_ref<T>(plain), T{ 9 }) == T{ 5 });
		CHECK(azo::atomic_fetch_min(std::atomic_ref<T>(plain), T{ 2 }, std::memory_order_relaxed) == T{ 9 });
		CHECK(plain == T{ 2 });
	}

	template <typename T>
	void check_floating_min_max()
	{
		const T nan = std::numeric_limits<T>::quiet_NaN();

		std::atomic<T> object{ T{ 1.5 } };
		CHECK(azo::atomic_fetch_min(&object, T{ -3 }) == T{ 1.5 });
		CHECK(object.load() == T{ -3 });
		CHECK(azo::atomic_fetch_max(&object, T{ 8 }) == T{ -3 });
		CHECK(object.load() == T{ 8 });

		// NaN never replaces a number. A stored NaN stays.
		CHECK(azo::atomic_fetch_max(&object, nan) == T{ 8 });
		CHECK(azo::atomic_fetch_min(&object, nan) == T{ 8 });
		CHECK(object.load() == T{ 8 });
		object.store(nan);
		CHECK(std::isnan(azo::atomic_fetch_max(&object, T{ 2 })));
		CHECK(std::isnan(azo::atomic_fetch_min(&object, nan)));
		CHECK(std::isnan(object.load()));

		// Negative zero orders below positive zero in both directions.
		object.store(T{ 0 });
		AZO_DISCARD(azo::atomic_fetch_min(&object, -T{ 0 }));
		CHECK(std::signbit(object.load()));
		AZO_DISCARD(azo::atomic_fetch_min(&object, T{ 0 }));
		CHECK(std::signbit(object.load()));
		AZO_DISCARD(azo::atomic_fetch_max(&object, T{ 0 }));
		CHECK(!std::signbit(object.load()));
		AZO_DISCARD(azo::atomic_fetch_max(&object, -T{ 0 }));
		CHECK(!std::signbit(object.load()));
	}

	void check_contended_min_max()
	{
		constexpr int threads	= 8;
		constexpr int perThread = 20000;

		std::atomic<std::int64_t> highest{ std::numeric_limits<std::int64_t>::lowest() };
		std::atomic<std::int64_t> lowest{ std::numeric_limits<std::int64_t>::max() };
		std::atomic<double> highestReal{ -std::numeric_limits<double>::infinity() };
		std::vector<std::thread> workers;
		for (int worker = 0; worker < threads; ++worker)
		{
			workers.emplace_back(
				[&, worker]
				{
					for (int index = 0; index < perThread; ++index)
					{
						const std::int64_t value = (static_cast<std::int64_t>(index) * threads) + worker - (threads * perThread / 2);
						AZO_DISCARD(azo::atomic_fetch_max_explicit(&highest, value, std::memory_order_relaxed));
						AZO_DISCARD(azo::atomic_fetch_min_explicit(&lowest, value, std::memory_order_relaxed));
						AZO_DISCARD(azo::atomic_fetch_max(&highestReal, static_cast<double>(value)));
					}
				});
		}

		for (std::thread & thread : workers)
		{
			thread.join();
		}

		CHECK(highest.load() == (threads * perThread / 2) - 1);
		CHECK(lowest.load() == -(threads * perThread / 2));
		CHECK(highestReal.load() == static_cast<double>((threads * perThread / 2) - 1));
	}

	void check_padded()
	{
		static_assert(sizeof(azo::padded_atomic<std::uint32_t>) == azo::DestructiveInterferenceSize);
		static_assert(alignof(azo::padded_atomic<std::uint64_t>) == azo::DestructiveInterferenceSize);
		static_assert(std::is_base_of_v<std::atomic<std::uint32_t>, azo::padded_atomic<std::uint32_t>>);

		std::array<azo::padded_atomic<std::uint32_t>, 2> counters{};
		const auto first  = reinterpret_cast<std::uintptr_t>(&counters[0]);
		const auto second = reinterpret_cast<std::uintptr_t>(&counters[1]);
		CHECK(second - first == azo::DestructiveInterferenceSize);
		CHECK(first % azo::DestructiveInterferenceSize == 0);

		azo::padded_atomic<std::uint32_t> counter{ 4 };
		counter = 6;
		CHECK(counter.fetch_add(1) == 6);
		CHECK(counter.load() == 7);
		CHECK(azo::atomic_fetch_max(&counter, 11U) == 7);
	}

	void check_shared()
	{
		using counter = azo::shared_atomic<std::uint64_t>;
		static_assert(std::is_aggregate_v<counter>);
		static_assert(std::is_standard_layout_v<counter>);
		static_assert(std::is_trivially_copyable_v<counter>);
		static_assert(sizeof(counter) == sizeof(std::uint64_t));
		static_assert(alignof(counter) == std::atomic_ref<std::uint64_t>::required_alignment);
#ifdef __cpp_lib_is_implicit_lifetime
		static_assert(std::is_implicit_lifetime_v<counter>);
#endif

		// calloc implicitly creates the object with a zero count.
		auto * const zeroed = static_cast<counter *>(std::calloc(1, sizeof(counter)));
		CHECK(zeroed->ref().load() == 0);
		CHECK(zeroed->ref().fetch_add(3) == 0);
		CHECK(azo::atomic_fetch_max(zeroed->ref(), std::uint64_t{ 10 }) == 3);
		const counter & view = *zeroed;
		CHECK(view.ref().load(std::memory_order_acquire) == 10);
		std::free(zeroed);

#if AZOTH_OS_POSIX
		constexpr int increments = 20000;

		void * const mapping = ::mmap(nullptr, sizeof(counter), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
		CHECK(mapping != MAP_FAILED);
		if (mapping == MAP_FAILED)
		{
			return;
		}

		auto * const shared = static_cast<counter *>(mapping);
		const pid_t child	= fork();
		if (child == 0)
		{
			for (int index = 0; index < increments; ++index)
			{
				AZO_DISCARD(shared->ref().fetch_add(1, std::memory_order_relaxed));
			}

			_exit(0);
		}

		for (int index = 0; index < increments; ++index)
		{
			AZO_DISCARD(shared->ref().fetch_add(1, std::memory_order_relaxed));
		}

		int status = 0;
		CHECK(child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);
		CHECK(shared->ref().load() == 2 * increments);
		munmap(mapping, sizeof(counter));
#endif
	}

	struct padded
	{
		std::uint8_t tag;
		std::uint16_t value;
	};

	void check_wait_concepts()
	{
		static_assert(azo::detail_atomic::timed_waitable<std::uint32_t>);
		static_assert(azo::detail_atomic::timed_waitable<float>);
		static_assert(!azo::detail_atomic::timed_waitable<std::uint16_t>);
		static_assert(!azo::detail_atomic::timed_waitable<padded>);
		static_assert(azo::detail_atomic::timed_waitable<std::uint64_t> == azo::detail_atomic::WaitsOnEightBytes);
	}

	void check_wait_timeouts()
	{
		std::atomic<std::uint32_t> word{ 0 };

		auto start = std::chrono::steady_clock::now();
		CHECK(!azo::atomic_wait_for(&word, 0U, 20ms));
		CHECK(std::chrono::steady_clock::now() - start >= 20ms);

		start = std::chrono::steady_clock::now();
		CHECK(!azo::atomic_wait_until(&word, 0U, std::chrono::steady_clock::now() - 1s));
		CHECK(std::chrono::steady_clock::now() - start < 1s);

		// A changed value returns at once. This also covers a notify before the wait.
		word.store(1);
		azo::atomic_notify_all(&word);
		start = std::chrono::steady_clock::now();
		CHECK(azo::atomic_wait_for(&word, 0U, 10s));
		CHECK(std::chrono::steady_clock::now() - start < 1s);

		// An unbounded timeout does not overflow the deadline.
		CHECK(azo::atomic_wait_for(&word, 0U, std::chrono::nanoseconds::max()));
		CHECK(azo::atomic_wait_for(&word, 0U, std::chrono::duration<double>(1e300)));

		std::atomic<float> real{ 0.0F };
		CHECK(!azo::atomic_wait_for(&real, 0.0F, 5ms));
		CHECK(azo::atomic_wait_for(&real, -0.0F, 5ms));
	}

	void check_wait_wakes()
	{
		std::atomic<std::uint32_t> word{ 0 };
		bool woke	= false;
		auto waited = std::chrono::steady_clock::duration::zero();
		std::thread waiter(
			[&]
			{
				const auto start = std::chrono::steady_clock::now();
				woke			 = azo::atomic_wait_for(&word, 0U, 10s, std::memory_order_acquire);
				waited			 = std::chrono::steady_clock::now() - start;
			});
		std::this_thread::sleep_for(20ms);
		word.store(1, std::memory_order_release);
		azo::atomic_notify_one(&word);
		waiter.join();
		CHECK(woke);
		CHECK(waited < 5s);

		// The azo notify also wakes a waiter blocked in std::atomic::wait.
		std::thread standard(
			[&]
			{
				word.wait(1);
			});
		std::this_thread::sleep_for(20ms);
		word.store(2);
		azo::atomic_notify_all(&word);
		standard.join();
	}

	template <typename T>
	void check_wait_ping_pong()
	{
		constexpr int rounds = 2000;

		std::atomic<T> turn{ 0 };
		std::atomic<int> timeouts{ 0 };
		auto play = [&](const T parity)
		{
			for (int round = 0; round < rounds; ++round)
			{
				const T mine = static_cast<T>((2 * round) + parity);
				while (turn.load(std::memory_order_acquire) != mine)
				{
					if (!azo::atomic_wait_for(&turn, static_cast<T>(mine - 1), 5s, std::memory_order_acquire))
					{
						timeouts.fetch_add(1);
					}
				}

				turn.store(static_cast<T>(mine + 1), std::memory_order_release);
				azo::atomic_notify_one(&turn);
			}
		};

		std::thread odd(
			[&]
			{
				play(1);
			});
		play(0);
		odd.join();
		CHECK(timeouts.load() == 0);
		CHECK(turn.load() == static_cast<T>(2 * rounds));
	}

	template <typename T>
	void check_wait_ping_pong_if_waitable()
	{
		if constexpr (azo::detail_atomic::timed_waitable<T>)
		{
			check_wait_ping_pong<T>();
		}
	}
} // namespace

int main()
{
	check_integer_min_max<std::int8_t>();
	check_integer_min_max<std::uint16_t>();
	check_integer_min_max<std::int32_t>();
	check_integer_min_max<std::uint64_t>();
	check_integer_min_max<std::int64_t>();
	check_floating_min_max<float>();
	check_floating_min_max<double>();
	check_contended_min_max();
	check_padded();
	check_shared();
	check_wait_concepts();
	check_wait_timeouts();
	check_wait_wakes();
	check_wait_ping_pong_if_waitable<std::uint32_t>();
	check_wait_ping_pong_if_waitable<std::uint64_t>();

	return g_Failures == 0 ? 0 : 1;
}
