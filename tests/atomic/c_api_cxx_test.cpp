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

#include "azoth/core/atomic/cc/atomic.h"
#include "azoth/core/atomic/cc/bool.h"
#include "azoth/core/atomic/cc/integer.h"
#include "azoth/core/atomic/cc/pointer.h"

#include "c_api_linkage.h"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <type_traits>

#ifdef AZOTH_ATOMIC_LOAD
	#error C generic atomic macros must not be exposed to C++
#endif

template <typename Storage>
struct atomic_api;

#define TEST_ATOMIC_VALUES(suffix)                                                                                                                             \
	static constexpr auto load			   = &internal_azoth_atomic_load_##suffix;                                                                             \
	static constexpr auto store			   = &internal_azoth_atomic_store_##suffix;                                                                            \
	static constexpr auto exchange		   = &internal_azoth_atomic_exchange_##suffix;                                                                         \
	static constexpr auto compare_exchange = &internal_azoth_atomic_compare_exchange_##suffix;                                                                 \
	static constexpr auto init			   = &internal_azoth_atomic_init_##suffix;                                                                             \
	static constexpr auto destroy		   = &internal_azoth_atomic_destroy_##suffix;

#define TEST_ATOMIC_OFFSETS(suffix)                                                                                                                            \
	static constexpr auto fetch_add = &internal_azoth_atomic_fetch_add_##suffix;                                                                               \
	static constexpr auto fetch_sub = &internal_azoth_atomic_fetch_sub_##suffix;                                                                               \
	static constexpr auto add		= &internal_azoth_atomic_add_##suffix;                                                                                     \
	static constexpr auto sub		= &internal_azoth_atomic_sub_##suffix;

#define TEST_ATOMIC_INTEGER(suffix, type, context)                                                                                                             \
	template <>                                                                                                                                                \
	struct atomic_api<azo_atomic_##suffix>                                                                                                                     \
	{                                                                                                                                                          \
		using value_type = type;                                                                                                                               \
		TEST_ATOMIC_VALUES(suffix)                                                                                                                             \
		TEST_ATOMIC_OFFSETS(suffix)                                                                                                                            \
		static constexpr auto fetch_and = &internal_azoth_atomic_fetch_and_##suffix;                                                                           \
		static constexpr auto fetch_or	= &internal_azoth_atomic_fetch_or_##suffix;                                                                            \
		static constexpr auto fetch_xor = &internal_azoth_atomic_fetch_xor_##suffix;                                                                           \
		static constexpr auto bit_and	= &internal_azoth_atomic_and_##suffix;                                                                                 \
		static constexpr auto bit_or	= &internal_azoth_atomic_or_##suffix;                                                                                  \
		static constexpr auto bit_xor	= &internal_azoth_atomic_xor_##suffix;                                                                                 \
	};

INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(TEST_ATOMIC_INTEGER, 0)

template <>
struct atomic_api<azo_atomic_t(bool)>
{
	using value_type = bool;
	TEST_ATOMIC_VALUES(bool)
};

template <>
struct atomic_api<azo_atomic_t(void *)>
{
	using value_type = void *;
	TEST_ATOMIC_VALUES(ptr) TEST_ATOMIC_OFFSETS(ptr)
};

#define TEST_ATOMIC_CALL(operation, object, ...) atomic_api<std::remove_pointer_t<decltype(object)>>::operation(object __VA_OPT__(, ) __VA_ARGS__)
#define TEST_ATOMIC_LOAD(object)				 TEST_ATOMIC_CALL(load, object)
#define TEST_ATOMIC_STORE(object, value)		 TEST_ATOMIC_CALL(store, object, value)
#define TEST_ATOMIC_EXCHANGE(object, value)		 TEST_ATOMIC_CALL(exchange, object, value)
#define TEST_ATOMIC_COMPARE_EXCHANGE_STRONG(object, expected, desired) TEST_ATOMIC_CALL(compare_exchange, object, expected, desired)
#define TEST_ATOMIC_COMPARE_EXCHANGE_WEAK(object, expected, desired)   TEST_ATOMIC_CALL(compare_exchange, object, expected, desired)
#define TEST_ATOMIC_FETCH_ADD(object, value)						   TEST_ATOMIC_CALL(fetch_add, object, value)
#define TEST_ATOMIC_FETCH_SUB(object, value)						   TEST_ATOMIC_CALL(fetch_sub, object, value)
#define TEST_ATOMIC_FETCH_AND(object, value)						   TEST_ATOMIC_CALL(fetch_and, object, value)
#define TEST_ATOMIC_FETCH_OR(object, value)							   TEST_ATOMIC_CALL(fetch_or, object, value)
#define TEST_ATOMIC_FETCH_XOR(object, value)						   TEST_ATOMIC_CALL(fetch_xor, object, value)
#define TEST_ATOMIC_ADD(object, value)								   TEST_ATOMIC_CALL(add, object, value)
#define TEST_ATOMIC_SUB(object, value)								   TEST_ATOMIC_CALL(sub, object, value)
#define TEST_ATOMIC_AND(object, value)								   TEST_ATOMIC_CALL(bit_and, object, value)
#define TEST_ATOMIC_OR(object, value)								   TEST_ATOMIC_CALL(bit_or, object, value)
#define TEST_ATOMIC_XOR(object, value)								   TEST_ATOMIC_CALL(bit_xor, object, value)

#define CHECK(condition) failures += report((condition), #condition, __LINE__)

#define CHECK_LAYOUT(type, width)                                                                                                                              \
	static_assert(sizeof(azo_atomic_t(type)) == (width), "atomic storage width");                                                                              \
	static_assert(alignof(azo_atomic_t(type)) == (width), "atomic storage alignment");                                                                         \
	static_assert(offsetof(azo_atomic_t(type), opaque) == 0, "atomic storage offset");                                                                         \
	static_assert(std::is_standard_layout<azo_atomic_t(type)>::value, "storage is standard layout");                                                           \
	static_assert(!std::is_same<azo_atomic_t(type), type>::value, "storage type is distinct")

#define CHECK_RESULT(type, expression) static_assert(std::is_same<decltype(expression), type>::value, "C function result type")

CHECK_LAYOUT(uint8_t, 1);
CHECK_LAYOUT(int16_t, 2);
CHECK_LAYOUT(int32_t, 4);
CHECK_LAYOUT(int64_t, 8);
CHECK_LAYOUT(size_t, 8);
CHECK_LAYOUT(ptrdiff_t, 8);
CHECK_LAYOUT(intptr_t, 8);
CHECK_LAYOUT(uintptr_t, 8);
static_assert(sizeof(azo_atomic_t(bool)) == 1 && alignof(azo_atomic_t(bool)) == 1, "bool storage layout");
static_assert(!std::is_same<azo_atomic_t(bool), azo_atomic_t(uint8_t)>::value, "bool storage is distinct");
static_assert(sizeof(azo_atomic_t(void *)) == 8 && alignof(azo_atomic_t(void *)) == 8, "pointer storage layout");
static_assert(sizeof(azo_atomic_flag_t) == 1 && alignof(azo_atomic_flag_t) == 1, "flag storage layout");
static_assert(std::is_same<azo_atomic_t(const uint32_t), azo_atomic_t(uint32_t)>::value, "qualifiers do not select storage");
static_assert(std::is_same<azo_atomic_t(size_t), azo_atomic_t(uintptr_t)>::value, "one fundamental type has one storage");

enum class atomic_tag : uint8_t
{
	eFirst,
	eSecond
};
static_assert(std::is_same<azo_atomic_t(atomic_tag), azo_atomic_t(uint8_t)>::value, "enum storage follows the underlying type");

template <typename T>
struct atomic_holder
{
	azo_atomic_t(T) storage;
};

static_assert(std::is_same<decltype(atomic_holder<void *>::storage), azo_atomic_t(void *)>::value, "template parameters pass through");

CHECK_RESULT(uint8_t, TEST_ATOMIC_LOAD(static_cast<azo_atomic_t(uint8_t) *>(nullptr)));
CHECK_RESULT(int16_t, TEST_ATOMIC_FETCH_ADD(static_cast<azo_atomic_t(int16_t) *>(nullptr), 1));
CHECK_RESULT(size_t, TEST_ATOMIC_EXCHANGE(static_cast<azo_atomic_t(size_t) *>(nullptr), 1));
CHECK_RESULT(ptrdiff_t, TEST_ATOMIC_FETCH_XOR(static_cast<azo_atomic_t(ptrdiff_t) *>(nullptr), 1));
CHECK_RESULT(bool, TEST_ATOMIC_LOAD(static_cast<azo_atomic_t(bool) *>(nullptr)));
CHECK_RESULT(void *, TEST_ATOMIC_FETCH_SUB(static_cast<azo_atomic_t(void *) *>(nullptr), 1));
CHECK_RESULT(int, TEST_ATOMIC_COMPARE_EXCHANGE_WEAK(static_cast<azo_atomic_t(intptr_t) *>(nullptr), static_cast<intptr_t *>(nullptr), 1));
CHECK_RESULT(void, TEST_ATOMIC_XOR(static_cast<azo_atomic_t(uint64_t) *>(nullptr), 1));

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

	template <typename Storage>
	typename atomic_api<Storage>::value_type store_then_load(Storage * storage, typename atomic_api<Storage>::value_type value)
	{
		TEST_ATOMIC_STORE(storage, value);

		return TEST_ATOMIC_LOAD(storage);
	}

	template <typename Storage>
	int check_unsigned()
	{
		typedef typename atomic_api<Storage>::value_type type;
		const type maximum = std::numeric_limits<type>::max();
		int failures	   = 0;
		Storage storage	   = {};
		type expected	   = 3;
		TEST_ATOMIC_CALL(init, &storage, maximum);
		CHECK(TEST_ATOMIC_FETCH_ADD(&storage, 1) == maximum);
		CHECK(TEST_ATOMIC_LOAD(&storage) == 0);
		CHECK(TEST_ATOMIC_FETCH_SUB(&storage, 1) == 0);
		CHECK(TEST_ATOMIC_LOAD(&storage) == maximum);
		CHECK(TEST_ATOMIC_FETCH_AND(&storage, 0xf0) == maximum);
		CHECK(TEST_ATOMIC_FETCH_OR(&storage, 0x0f) == 0xf0);
		CHECK(TEST_ATOMIC_FETCH_XOR(&storage, 0x3c) == 0xff);
		CHECK(TEST_ATOMIC_LOAD(&storage) == 0xc3);
		TEST_ATOMIC_ADD(&storage, 2);
		CHECK(TEST_ATOMIC_LOAD(&storage) == 0xc5);
		TEST_ATOMIC_SUB(&storage, 0xc6);
		CHECK(TEST_ATOMIC_LOAD(&storage) == maximum);
		TEST_ATOMIC_AND(&storage, 0x81);
		TEST_ATOMIC_OR(&storage, 0x02);
		TEST_ATOMIC_XOR(&storage, 0x80);
		CHECK(TEST_ATOMIC_LOAD(&storage) == 3);
		CHECK(TEST_ATOMIC_EXCHANGE(&storage, 5) == 3);
		CHECK(!TEST_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, 7) && expected == 5);
		CHECK(TEST_ATOMIC_COMPARE_EXCHANGE_WEAK(&storage, &expected, 7) && expected == 5);
		CHECK(TEST_ATOMIC_LOAD(&storage) == 7);
		CHECK(store_then_load(&storage, maximum) == maximum);
		TEST_ATOMIC_CALL(destroy, &storage);

		return failures;
	}

	template <typename Storage>
	int check_signed()
	{
		typedef typename atomic_api<Storage>::value_type type;
		const type minimum = std::numeric_limits<type>::min();
		const type maximum = std::numeric_limits<type>::max();
		int failures	   = 0;
		Storage storage	   = {};
		type expected	   = 0;
		TEST_ATOMIC_CALL(init, &storage, maximum);
		CHECK(TEST_ATOMIC_FETCH_ADD(&storage, 1) == maximum);
		CHECK(TEST_ATOMIC_LOAD(&storage) == minimum);
		CHECK(TEST_ATOMIC_FETCH_SUB(&storage, 1) == minimum);
		CHECK(TEST_ATOMIC_LOAD(&storage) == maximum);
		TEST_ATOMIC_STORE(&storage, -1);
		CHECK(TEST_ATOMIC_EXCHANGE(&storage, minimum) == -1);
		CHECK(!TEST_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, 5) && expected == minimum);
		CHECK(TEST_ATOMIC_COMPARE_EXCHANGE_WEAK(&storage, &expected, -5) && expected == minimum);
		CHECK(TEST_ATOMIC_FETCH_AND(&storage, 0x0f) == -5);
		CHECK(TEST_ATOMIC_FETCH_OR(&storage, -16) == 11);
		CHECK(TEST_ATOMIC_FETCH_XOR(&storage, -1) == -5);
		CHECK(TEST_ATOMIC_LOAD(&storage) == 4);
		TEST_ATOMIC_ADD(&storage, -10);
		CHECK(TEST_ATOMIC_LOAD(&storage) == -6);
		TEST_ATOMIC_SUB(&storage, -3);
		CHECK(TEST_ATOMIC_LOAD(&storage) == -3);
		TEST_ATOMIC_AND(&storage, -2);
		TEST_ATOMIC_OR(&storage, 1);
		TEST_ATOMIC_XOR(&storage, 2);
		CHECK(TEST_ATOMIC_LOAD(&storage) == -1);
		CHECK(store_then_load(&storage, minimum) == minimum);
		TEST_ATOMIC_CALL(destroy, &storage);

		return failures;
	}

	int check_integers()
	{
		int failures = check_unsigned<azo_atomic_t(uint8_t)>() + check_unsigned<azo_atomic_t(uint16_t)>() + check_unsigned<azo_atomic_t(uint32_t)>() +
					   check_unsigned<azo_atomic_t(uint64_t)>() + check_unsigned<azo_atomic_t(size_t)>() + check_unsigned<azo_atomic_t(uintptr_t)>() +
					   check_signed<azo_atomic_t(int8_t)>() + check_signed<azo_atomic_t(int16_t)>() + check_signed<azo_atomic_t(int32_t)>() +
					   check_signed<azo_atomic_t(int64_t)>() + check_signed<azo_atomic_t(ptrdiff_t)>() + check_signed<azo_atomic_t(intptr_t)>();

		azo_atomic_t(int32_t) named{};
		internal_azoth_atomic_init_int(&named, -2);
		CHECK(internal_azoth_atomic_fetch_add_int(&named, 5) == -2);
		CHECK(internal_azoth_atomic_fetch_add_int(&named, 1) == 3);
		CHECK(internal_azoth_atomic_load_int(&named) == 4);
		internal_azoth_atomic_destroy_int(&named);

		return failures;
	}

	int check_bool()
	{
		int failures			   = 0;
		azo_atomic_t(bool) storage = {};
		bool expected			   = true;
		internal_azoth_atomic_init_bool(&storage, false);
		CHECK(!TEST_ATOMIC_LOAD(&storage));
		TEST_ATOMIC_STORE(&storage, true);
		CHECK(internal_azoth_atomic_load_bool(&storage)); // NOLINT(*-pro-type-reinterpret-cast)
		CHECK(TEST_ATOMIC_EXCHANGE(&storage, false));
		CHECK(!TEST_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, true) && !expected);
		CHECK(TEST_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, true) && !expected);
		CHECK(store_then_load(&storage, false) == false);
		internal_azoth_atomic_destroy_bool(&storage);

		return failures;
	}

	int check_pointer()
	{
		int failures				 = 0;
		int elements[4]				 = {};
		const ptrdiff_t stride		 = static_cast<ptrdiff_t>(sizeof(elements[0]));
		azo_atomic_t(void *) storage = {};
		void * expected				 = &elements[1];
		internal_azoth_atomic_init_ptr(&storage, nullptr);
		CHECK(TEST_ATOMIC_LOAD(&storage) == nullptr);
		TEST_ATOMIC_STORE(&storage, &elements[0]);
		CHECK(TEST_ATOMIC_EXCHANGE(&storage, &elements[2]) == &elements[0]);
		CHECK(!TEST_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, &elements[3]) && expected == &elements[2]);
		CHECK(TEST_ATOMIC_COMPARE_EXCHANGE_WEAK(&storage, &expected, &elements[0]) && expected == &elements[2]);
		CHECK(TEST_ATOMIC_FETCH_ADD(&storage, stride) == &elements[0]);
		CHECK(TEST_ATOMIC_FETCH_SUB(&storage, stride) == &elements[1]);
		TEST_ATOMIC_ADD(&storage, 3 * stride);
		CHECK(TEST_ATOMIC_LOAD(&storage) == &elements[3]);
		TEST_ATOMIC_SUB(&storage, 2 * stride);
		CHECK(TEST_ATOMIC_LOAD(&storage) == &elements[1]);
		TEST_ATOMIC_ADD(&storage, -stride);
		CHECK(TEST_ATOMIC_LOAD(&storage) == &elements[0]);
		internal_azoth_atomic_destroy_ptr(&storage);

		return failures;
	}

	int check_flag()
	{
		int failures = 0;
		azo_atomic_flag_t flag{};
		azoth_atomic_flag_init(&flag);
		CHECK(!azoth_atomic_flag_test(&flag));
		CHECK(!azoth_atomic_flag_test_and_set(&flag));
		CHECK(azoth_atomic_flag_test_and_set(&flag));
		CHECK(azoth_atomic_flag_test(&flag));
		azoth_atomic_flag_clear(&flag);
		CHECK(!azoth_atomic_flag_test(&flag));
		azoth_atomic_flag_destroy(&flag);

		return failures;
	}

	int check_linkage()
	{
		int failures = 0;
		azo_atomic_t(int32_t) storage{};
		internal_azoth_atomic_init_int(&storage, 0);
		CHECK(azoth_test_atomic_increment(&storage) == 0);
		CHECK(azoth_test_atomic_c(&storage) == 1);
		CHECK(azoth_test_atomic_cxx(&storage) == 2);
		CHECK(internal_azoth_atomic_fetch_add_int(&storage, 1) == 3);
		CHECK(internal_azoth_atomic_load_int(&storage) == 4);
		CHECK(azoth_test_atomic_c(&storage) == 4);
		CHECK(internal_azoth_atomic_load_int(&storage) == 5);
		CHECK(azoth_test_atomic_c_load_address() == &internal_azoth_atomic_load_int);
		CHECK(azoth_test_atomic_cxx_load_address() == &internal_azoth_atomic_load_int);
		internal_azoth_atomic_destroy_int(&storage);

		return failures;
	}
} // namespace

int main()
{
	int failures = check_integers() + check_bool() + check_pointer() + check_flag() + check_linkage();
	azoth_atomic_thread_fence();
	azoth_atomic_signal_fence();

	return failures == 0 ? 0 : 1;
}
