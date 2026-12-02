#include "azoth/core/atomic/cc/atomic.h"
#include "azoth/core/atomic/cc/bool.h"
#include "azoth/core/atomic/cc/integer.h"
#include "azoth/core/atomic/cc/pointer.h"
#include "azoth/base/pp/discard.hpp"

#include "c_api_linkage.h"

#include <array>
#include <atomic>
#include <barrier>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <thread>

#define CHECK(condition) failures += report((condition), #condition, __LINE__)

namespace
{
	int report(bool passed, const char * what, int line)
	{
		if (passed)
		{
			return 0;
		}

		std::cerr << "FAILED line " << line << ": " << what << "\n";

		return 1;
	}

	int check_reinitialization()
	{
		int failures = 0;
		azo_atomic_t(int32_t) storage;
		std::memset(storage.opaque, 0xa5, sizeof(storage.opaque));
		for (int32_t initial = 0; initial < 1000; ++initial)
		{
			azoth_test_atomic_c_init(&storage, initial);
			CHECK(azoth_test_atomic_cxx(&storage) == initial);
			CHECK(internal_azoth_atomic_load_int(&storage) == initial + 1);
			azoth_test_atomic_cxx_destroy(&storage);
			azoth_test_atomic_cxx_init(&storage, -initial);
			CHECK(azoth_test_atomic_c(&storage) == -initial);
			CHECK(internal_azoth_atomic_load_int(&storage) == 1 - initial);
			azoth_test_atomic_c_destroy(&storage);
		}

		std::array<azo_atomic_t(int32_t), 4> elements;
		for (int32_t index = 0; index < 4; ++index)
		{
			internal_azoth_atomic_init_int(&elements[static_cast<std::size_t>(index)], index);
		}

		CHECK(internal_azoth_atomic_exchange_int(&elements[1], 9) == 1);
		CHECK(internal_azoth_atomic_load_int(&elements[0]) == 0);
		CHECK(internal_azoth_atomic_load_int(&elements[2]) == 2);
		CHECK(internal_azoth_atomic_load_int(&elements[3]) == 3);
		for (auto & element : elements)
		{
			internal_azoth_atomic_destroy_int(&element);
		}

		return failures;
	}

	int check_bool_and_pointer_reinitialization()
	{
		int failures = 0;
		azo_atomic_t(bool) boolean;
		azo_atomic_t(void *) pointer;
		azo_atomic_flag_t flag;
		int target = 0;
		for (int iteration = 0; iteration < 100; ++iteration)
		{
			const bool initial = iteration % 2 != 0;
			internal_azoth_atomic_init_bool(&boolean, initial);
			CHECK(internal_azoth_atomic_load_bool(&boolean) == initial);
			CHECK(internal_azoth_atomic_exchange_bool(&boolean, !initial) == initial);
			internal_azoth_atomic_destroy_bool(&boolean);
			void * initialPointer = initial ? &target : nullptr;
			internal_azoth_atomic_init_ptr(&pointer, initialPointer);
			CHECK(internal_azoth_atomic_load_ptr(&pointer) == initialPointer);
			CHECK(internal_azoth_atomic_exchange_ptr(&pointer, nullptr) == initialPointer);
			internal_azoth_atomic_destroy_ptr(&pointer);
			azoth_atomic_flag_init(&flag);
			CHECK(!azoth_atomic_flag_test_and_set(&flag));
			CHECK(azoth_atomic_flag_test(&flag));
			azoth_atomic_flag_destroy(&flag);
		}

		return failures;
	}

	int check_contention()
	{
		constexpr int iterations = 100000;
		int failures			 = 0;
		azo_atomic_t(int32_t) storage;
		azoth_test_atomic_c_init(&storage, 0);
		std::thread cWriter(
			[&storage]
			{
				for (int index = 0; index < iterations; ++index)
				{
					AZO_DISCARD(azoth_test_atomic_c(&storage));
				}
			});

		std::thread cppWriter(
			[&storage]
			{
				for (int index = 0; index < iterations; ++index)
				{
					AZO_DISCARD(azoth_test_atomic_cxx(&storage));
				}
			});
		cWriter.join();
		cppWriter.join();
		CHECK(internal_azoth_atomic_load_int(&storage) == 2 * iterations);
		azoth_test_atomic_cxx_destroy(&storage);

		return failures;
	}

	int check_sequential_consistency()
	{
		constexpr int iterations = 3000;
		int failures			 = 0;
		azo_atomic_t(int32_t) left;
		azo_atomic_t(int32_t) right;
		azoth_test_atomic_c_init(&left, 0);
		azoth_test_atomic_cxx_init(&right, 0);
		std::atomic<int> leftObserved{ 0 };
		std::atomic<int> rightObserved{ 0 };
		std::barrier rendezvous{ 3 };
		std::thread leftWriter(
			[&]
			{
				for (int index = 0; index < iterations; ++index)
				{
					rendezvous.arrive_and_wait();
					AZO_DISCARD(azoth_test_atomic_c(&left));
					leftObserved.store(internal_azoth_atomic_load_int(&right), std::memory_order_relaxed);
					rendezvous.arrive_and_wait();
				}
			});

		std::thread rightWriter(
			[&]
			{
				for (int index = 0; index < iterations; ++index)
				{
					rendezvous.arrive_and_wait();
					AZO_DISCARD(azoth_test_atomic_cxx(&right));
					rightObserved.store(internal_azoth_atomic_load_int(&left), std::memory_order_relaxed);
					rendezvous.arrive_and_wait();
				}
			});

		for (int index = 0; index < iterations; ++index)
		{
			internal_azoth_atomic_store_int(&left, 0);
			internal_azoth_atomic_store_int(&right, 0);
			rendezvous.arrive_and_wait();
			rendezvous.arrive_and_wait();
			CHECK(leftObserved.load(std::memory_order_relaxed) != 0 || rightObserved.load(std::memory_order_relaxed) != 0);
		}

		leftWriter.join();
		rightWriter.join();
		azoth_test_atomic_cxx_destroy(&left);
		azoth_test_atomic_c_destroy(&right);

		return failures;
	}
} // namespace

int main()
{
	int failures = check_reinitialization() + check_bool_and_pointer_reinitialization() + check_contention() + check_sequential_consistency();

	return failures == 0 ? 0 : 1;
}
