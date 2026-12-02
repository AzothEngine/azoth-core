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

#include "azoth/core/atomic/spin_lock.hpp"

#include <atomic>
#include <concepts>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>

namespace
{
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

	static_assert(requires(azo::spin_lock lock)
	{
		lock.lock();
		{ lock.try_lock() } -> std::same_as<bool>;
		lock.unlock();
	});

	void check_acquire_and_release()
	{
		azo::spin_lock lock;
		CHECK(lock.try_lock());
		CHECK(!lock.try_lock());
		lock.unlock();

		lock.lock();
		CHECK(!lock.try_lock());
		lock.unlock();
		CHECK(lock.try_lock());
		lock.unlock();

		{
			const std::scoped_lock guard(lock);
			CHECK(!lock.try_lock());
		}

		CHECK(lock.try_lock());
		lock.unlock();
	}

	void check_serializes_increments()
	{
		constexpr int threads	= 8;
		constexpr int perThread = 4096;

		azo::spin_lock lock;
		std::uint64_t counter = 0;
		std::atomic<int> ready{ 0 };
		std::vector<std::thread> workers;
		workers.reserve(threads);
		for (int worker = 0; worker < threads; ++worker)
		{
			workers.emplace_back(
				[&]
				{
					ready.fetch_add(1, std::memory_order_release);
					while (ready.load(std::memory_order_acquire) < threads)
					{
						azo::cpu_spin_hint();
					}

					for (int index = 0; index < perThread; ++index)
					{
						const std::scoped_lock guard(lock);
						++counter;
					}
				});
		}

		for (std::thread & worker : workers)
		{
			worker.join();
		}

		CHECK(counter == static_cast<std::uint64_t>(threads) * perThread);
	}

	void check_release_is_visible_to_next_owner()
	{
		azo::spin_lock lock;
		int guarded = 0;
		int seen	= 0;
		std::atomic<bool> written{ false };

		lock.lock();
		std::thread reader(
			[&]
			{
				while (!written.load(std::memory_order_acquire))
				{
					azo::cpu_spin_hint();
				}

				const std::scoped_lock guard(lock);
				seen = guarded;
			});

		guarded = 1234;
		written.store(true, std::memory_order_release);
		lock.unlock();
		reader.join();

		CHECK(seen == 1234);
	}
} // namespace

int main()
{
	check_acquire_and_release();
	check_serializes_increments();
	check_release_is_visible_to_next_owner();

	return g_Failures == 0 ? 0 : 1;
}
