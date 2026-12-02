/* Copyright (c) 2026 Ian Pike.
 * SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
 *
 * Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
 * not use this file except in compliance with the License. You may obtain a copy
 * of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
 * file at the root of the repository or package that contains this file.
 *
 * Unless a Commercial License covers it, copying, modifying, distributing,
 * deploying, installing, or running this file, or Training an AI System on it,
 * with notice of the License accepts the License as its Section 8 provides. The
 * License allows noncommercial use only, requires everything built from this
 * file, including trained models and their weights, to be shared under the
 * License with its source, and forbids Military Use and License Washing. Text
 * and data mining of this file is reserved under Section 11.5 of the License.
 *
 * This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
 * for the terms governing it.
 *
 * Commercial licensing: ianpike98cs@gmail.com. */

#include "azoth/core/atomic/cc/atomic.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define CHECK(condition) failures += report((condition), #condition, __LINE__)

#define CHECK_LAYOUT(type, width)                                                                                                                              \
	_Static_assert(sizeof(azo_atomic_t(type)) == (width), "atomic storage width");                                                                             \
	_Static_assert(_Alignof(azo_atomic_t(type)) == (width), "atomic storage alignment");                                                                       \
	_Static_assert(offsetof(azo_atomic_t(type), opaque) == 0, "atomic storage offset");                                                                        \
	_Static_assert(_Generic((azo_atomic_t(type) *)0, type *: 0, default: 1), "storage type is distinct")

#define CHECK_RESULT(type, expression) _Static_assert(_Generic((expression), type: 1, default: 0), "generic result type")

CHECK_LAYOUT(int8_t, 1);
CHECK_LAYOUT(int16_t, 2);
CHECK_LAYOUT(int32_t, 4);
CHECK_LAYOUT(int64_t, 8);
CHECK_LAYOUT(size_t, 8);
CHECK_LAYOUT(ptrdiff_t, 8);
CHECK_LAYOUT(intptr_t, 8);
CHECK_LAYOUT(uintptr_t, 8);
_Static_assert(sizeof(azo_atomic_t(bool)) == 1 && _Alignof(azo_atomic_t(bool)) == 1, "bool storage layout");
_Static_assert(_Generic((azo_atomic_t(bool) *)0, azo_atomic_t(uint8_t) *: 0, _Bool *: 0, default: 1), "bool storage is distinct");
_Static_assert(sizeof(azo_atomic_t(void *)) == 8 && _Alignof(azo_atomic_t(void *)) == 8, "pointer storage layout");
_Static_assert(sizeof(azo_atomic_flag_t) == 1 && _Alignof(azo_atomic_flag_t) == 1, "flag storage layout");
_Static_assert(_Generic((azo_atomic_t(const uint32_t) *)0, azo_atomic_t(uint32_t) *: 1, default: 0), "qualifiers do not select storage");
_Static_assert(_Generic((azo_atomic_t(size_t) *)0, azo_atomic_t(uintptr_t) *: 1, default: 0), "one fundamental type has one storage");

enum atomic_color
{
	eAtomicRed,
	eAtomicGreen
};

/* MSVC C matches no integer type to an enum in _Generic (C7702). azo_atomic_t takes no enum there. */
#if !defined(_MSC_VER) || defined(__clang__)
_Static_assert(sizeof(azo_atomic_t(enum atomic_color)) == sizeof(enum atomic_color), "enum storage width");
#endif

CHECK_RESULT(uint8_t, AZOTH_ATOMIC_LOAD((azo_atomic_t(uint8_t) *)0));
CHECK_RESULT(uint16_t, AZOTH_ATOMIC_LOAD((azo_atomic_t(uint16_t) *)0));
CHECK_RESULT(uint32_t, AZOTH_ATOMIC_LOAD((azo_atomic_t(uint32_t) *)0));
CHECK_RESULT(uint64_t, AZOTH_ATOMIC_LOAD((azo_atomic_t(uint64_t) *)0));
CHECK_RESULT(int8_t, AZOTH_ATOMIC_LOAD((azo_atomic_t(int8_t) *)0));
CHECK_RESULT(int32_t, AZOTH_ATOMIC_LOAD((azo_atomic_t(int32_t) *)0));
CHECK_RESULT(int64_t, AZOTH_ATOMIC_LOAD((azo_atomic_t(int64_t) *)0));
CHECK_RESULT(intptr_t, AZOTH_ATOMIC_LOAD((azo_atomic_t(intptr_t) *)0));
CHECK_RESULT(uintptr_t, AZOTH_ATOMIC_LOAD((azo_atomic_t(uintptr_t) *)0));
CHECK_RESULT(int16_t, AZOTH_ATOMIC_FETCH_ADD((azo_atomic_t(int16_t) *)0, 1));
CHECK_RESULT(size_t, AZOTH_ATOMIC_EXCHANGE((azo_atomic_t(size_t) *)0, 1));
CHECK_RESULT(ptrdiff_t, AZOTH_ATOMIC_FETCH_XOR((azo_atomic_t(ptrdiff_t) *)0, 1));
CHECK_RESULT(_Bool, AZOTH_ATOMIC_LOAD((azo_atomic_t(bool) *)0));
CHECK_RESULT(void *, AZOTH_ATOMIC_FETCH_SUB((azo_atomic_t(void *) *)0, 1));
CHECK_RESULT(int, AZOTH_ATOMIC_COMPARE_EXCHANGE_WEAK((azo_atomic_t(intptr_t) *)0, (intptr_t *)0, 1));

static int report(int passed, const char * what, int line)
{
	if (passed)
	{
		return 0;
	}

	fprintf(stderr, "FAILED line %d: %s\n", line, what);

	return 1;
}

#define CHECK_UNSIGNED(type, maximum)                                                                                                                          \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		azo_atomic_t(type) storage = { 0 };                                                                                                                    \
		type expected			   = 3;                                                                                                                        \
		AZOTH_ATOMIC_INIT(&storage, (maximum));                                                                                                                \
		CHECK(AZOTH_ATOMIC_FETCH_ADD(&storage, 1) == (maximum));                                                                                               \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == 0);                                                                                                               \
		CHECK(AZOTH_ATOMIC_FETCH_SUB(&storage, 1) == 0);                                                                                                       \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == (maximum));                                                                                                       \
		CHECK(AZOTH_ATOMIC_FETCH_AND(&storage, 0xf0) == (maximum));                                                                                            \
		CHECK(AZOTH_ATOMIC_FETCH_OR(&storage, 0x0f) == 0xf0);                                                                                                  \
		CHECK(AZOTH_ATOMIC_FETCH_XOR(&storage, 0x3c) == 0xff);                                                                                                 \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == 0xc3);                                                                                                            \
		AZOTH_ATOMIC_ADD(&storage, 2);                                                                                                                         \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == 0xc5);                                                                                                            \
		AZOTH_ATOMIC_SUB(&storage, 0xc6);                                                                                                                      \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == (maximum));                                                                                                       \
		AZOTH_ATOMIC_AND(&storage, 0x81);                                                                                                                      \
		AZOTH_ATOMIC_OR(&storage, 0x02);                                                                                                                       \
		AZOTH_ATOMIC_XOR(&storage, 0x80);                                                                                                                      \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == 3);                                                                                                               \
		CHECK(AZOTH_ATOMIC_EXCHANGE(&storage, 5) == 3);                                                                                                        \
		CHECK(!AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, 7) && expected == 5);                                                                 \
		CHECK(AZOTH_ATOMIC_COMPARE_EXCHANGE_WEAK(&storage, &expected, 7) && expected == 5);                                                                    \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == 7);                                                                                                               \
		AZOTH_ATOMIC_DESTROY(&storage);                                                                                                                        \
	} while (0)

#define CHECK_SIGNED(type, minimum, maximum)                                                                                                                   \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		azo_atomic_t(type) storage = { 0 };                                                                                                                    \
		type expected			   = 0;                                                                                                                        \
		AZOTH_ATOMIC_INIT(&storage, (maximum));                                                                                                                \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == (maximum));                                                                                                       \
		CHECK(AZOTH_ATOMIC_FETCH_ADD(&storage, 1) == (maximum));                                                                                               \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == (minimum));                                                                                                       \
		CHECK(AZOTH_ATOMIC_FETCH_SUB(&storage, 1) == (minimum));                                                                                               \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == (maximum));                                                                                                       \
		AZOTH_ATOMIC_STORE(&storage, -1);                                                                                                                      \
		CHECK(AZOTH_ATOMIC_EXCHANGE(&storage, (minimum)) == -1);                                                                                               \
		CHECK(!AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, 5) && expected == (minimum));                                                         \
		CHECK(AZOTH_ATOMIC_COMPARE_EXCHANGE_WEAK(&storage, &expected, -5) && expected == (minimum));                                                           \
		CHECK(AZOTH_ATOMIC_FETCH_AND(&storage, 0x0f) == -5);                                                                                                   \
		CHECK(AZOTH_ATOMIC_FETCH_OR(&storage, -16) == 11);                                                                                                     \
		CHECK(AZOTH_ATOMIC_FETCH_XOR(&storage, -1) == -5);                                                                                                     \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == 4);                                                                                                               \
		AZOTH_ATOMIC_ADD(&storage, -10);                                                                                                                       \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == -6);                                                                                                              \
		AZOTH_ATOMIC_SUB(&storage, -3);                                                                                                                        \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == -3);                                                                                                              \
		AZOTH_ATOMIC_AND(&storage, -2);                                                                                                                        \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == -4);                                                                                                              \
		AZOTH_ATOMIC_OR(&storage, 1);                                                                                                                          \
		AZOTH_ATOMIC_XOR(&storage, 2);                                                                                                                         \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == -1);                                                                                                              \
		AZOTH_ATOMIC_DESTROY(&storage);                                                                                                                        \
	} while (0)

static int check_integers(void)
{
	int failures = 0;
	CHECK_UNSIGNED(uint8_t, UINT8_MAX);
	CHECK_UNSIGNED(uint16_t, UINT16_MAX);
	CHECK_UNSIGNED(uint32_t, UINT32_MAX);
	CHECK_UNSIGNED(uint64_t, UINT64_MAX);
	CHECK_UNSIGNED(size_t, SIZE_MAX);
	CHECK_UNSIGNED(uintptr_t, UINTPTR_MAX);
	CHECK_SIGNED(int8_t, INT8_MIN, INT8_MAX);
	CHECK_SIGNED(int16_t, INT16_MIN, INT16_MAX);
	CHECK_SIGNED(int32_t, INT32_MIN, INT32_MAX);
	CHECK_SIGNED(int64_t, INT64_MIN, INT64_MAX);
	CHECK_SIGNED(ptrdiff_t, PTRDIFF_MIN, PTRDIFF_MAX);
	CHECK_SIGNED(intptr_t, INTPTR_MIN, INTPTR_MAX);

	azo_atomic_t(int32_t) named = { 0 };
	AZOTH_ATOMIC_INIT(&named, -2);
	CHECK(AZOTH_ATOMIC_FETCH_ADD(&named, 5) == -2);
	CHECK(AZOTH_ATOMIC_LOAD(&named) == 3);
	AZOTH_ATOMIC_DESTROY(&named);

	return failures;
}

static int check_bool(void)
{
	int failures			   = 0;
	azo_atomic_t(bool) storage = { 0 };
	_Bool expected			   = 1;
	AZOTH_ATOMIC_INIT(&storage, 0);
	CHECK(!AZOTH_ATOMIC_LOAD(&storage));
	AZOTH_ATOMIC_STORE(&storage, 7);
	CHECK(AZOTH_ATOMIC_LOAD(&storage) == 1);
	CHECK(AZOTH_ATOMIC_EXCHANGE(&storage, 0) == 1);
	CHECK(!AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, 1) && expected == 0);
	CHECK(AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, 1) && expected == 0);
	CHECK(AZOTH_ATOMIC_LOAD(&storage));
	AZOTH_ATOMIC_DESTROY(&storage);

	return failures;
}

static int check_pointer(void)
{
	int failures				 = 0;
	int elements[4]				 = { 0 };
	const ptrdiff_t stride		 = (ptrdiff_t)sizeof(elements[0]);
	azo_atomic_t(void *) storage = { 0 };
	void * expected				 = &elements[1];
	AZOTH_ATOMIC_INIT(&storage, NULL);
	CHECK(AZOTH_ATOMIC_LOAD(&storage) == NULL);
	AZOTH_ATOMIC_STORE(&storage, &elements[0]);
	CHECK(AZOTH_ATOMIC_EXCHANGE(&storage, &elements[2]) == &elements[0]);
	CHECK(!AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, &elements[3]) && expected == &elements[2]);
	CHECK(AZOTH_ATOMIC_COMPARE_EXCHANGE_WEAK(&storage, &expected, &elements[0]) && expected == &elements[2]);
	CHECK(AZOTH_ATOMIC_FETCH_ADD(&storage, stride) == &elements[0]);
	CHECK(AZOTH_ATOMIC_FETCH_SUB(&storage, stride) == &elements[1]);
	AZOTH_ATOMIC_ADD(&storage, 3 * stride);
	CHECK(AZOTH_ATOMIC_LOAD(&storage) == &elements[3]);
	AZOTH_ATOMIC_SUB(&storage, 2 * stride);
	CHECK(AZOTH_ATOMIC_LOAD(&storage) == &elements[1]);
	AZOTH_ATOMIC_ADD(&storage, -stride);
	CHECK(AZOTH_ATOMIC_LOAD(&storage) == &elements[0]);
	AZOTH_ATOMIC_DESTROY(&storage);

	return failures;
}

static int check_flag(void)
{
	int failures		   = 0;
	azo_atomic_flag_t flag = { 0 };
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

#define CHECK_MIN_MAX(type, minimum, maximum)                                                                                                                  \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		azo_atomic_t(type) storage = { 0 };                                                                                                                    \
		AZOTH_ATOMIC_INIT(&storage, 0);                                                                                                                        \
		CHECK(AZOTH_ATOMIC_FETCH_MAX(&storage, (maximum)) == 0);                                                                                               \
		CHECK(AZOTH_ATOMIC_FETCH_MAX(&storage, 1) == (maximum));                                                                                               \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == (maximum));                                                                                                       \
		CHECK(AZOTH_ATOMIC_FETCH_MIN(&storage, (minimum)) == (maximum));                                                                                       \
		CHECK(AZOTH_ATOMIC_FETCH_MIN(&storage, 0) == (minimum));                                                                                               \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == (minimum));                                                                                                       \
		AZOTH_ATOMIC_MAX(&storage, 5);                                                                                                                         \
		AZOTH_ATOMIC_MIN(&storage, 3);                                                                                                                         \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == 3);                                                                                                               \
		CHECK(AZOTH_ATOMIC_FETCH_MAX_EXPLICIT(&storage, 9, AZO_MEMORY_ORDER_ACQ_REL) == 3);                                                                    \
		CHECK(AZOTH_ATOMIC_FETCH_MIN_EXPLICIT(&storage, 2, AZO_MEMORY_ORDER_RELAXED) == 9);                                                                    \
		AZOTH_ATOMIC_MAX_EXPLICIT(&storage, 4, AZO_MEMORY_ORDER_RELEASE);                                                                                      \
		AZOTH_ATOMIC_MIN_EXPLICIT(&storage, 1, AZO_MEMORY_ORDER_ACQUIRE);                                                                                      \
		CHECK(AZOTH_ATOMIC_LOAD(&storage) == 1);                                                                                                               \
		AZOTH_ATOMIC_DESTROY(&storage);                                                                                                                        \
	} while (0)

static int check_min_max(void)
{
	int failures = 0;
	CHECK_MIN_MAX(uint8_t, 0, UINT8_MAX);
	CHECK_MIN_MAX(uint16_t, 0, UINT16_MAX);
	CHECK_MIN_MAX(uint32_t, 0, UINT32_MAX);
	CHECK_MIN_MAX(uint64_t, 0, UINT64_MAX);
	CHECK_MIN_MAX(int8_t, INT8_MIN, INT8_MAX);
	CHECK_MIN_MAX(int16_t, INT16_MIN, INT16_MAX);
	CHECK_MIN_MAX(int32_t, INT32_MIN, INT32_MAX);
	CHECK_MIN_MAX(int64_t, INT64_MIN, INT64_MAX);
	CHECK_MIN_MAX(ptrdiff_t, PTRDIFF_MIN, PTRDIFF_MAX);
	CHECK_RESULT(int8_t, AZOTH_ATOMIC_FETCH_MIN((azo_atomic_t(int8_t) *)0, 1));
	CHECK_RESULT(uint64_t, AZOTH_ATOMIC_FETCH_MAX_EXPLICIT((azo_atomic_t(uint64_t) *)0, 1, AZO_MEMORY_ORDER_RELAXED));

	return failures;
}

static int check_explicit(void)
{
	int failures				   = 0;
	azo_atomic_t(uint32_t) storage = { 0 };
	uint32_t expected			   = 1;
	AZOTH_ATOMIC_INIT(&storage, 0);
	AZOTH_ATOMIC_STORE_EXPLICIT(&storage, 4, AZO_MEMORY_ORDER_RELEASE);
	CHECK(AZOTH_ATOMIC_LOAD_EXPLICIT(&storage, AZO_MEMORY_ORDER_ACQUIRE) == 4);
	CHECK(AZOTH_ATOMIC_EXCHANGE_EXPLICIT(&storage, 6, AZO_MEMORY_ORDER_ACQ_REL) == 4);
	CHECK(!AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG_EXPLICIT(&storage, &expected, 8, AZO_MEMORY_ORDER_SEQ_CST, AZO_MEMORY_ORDER_RELAXED) && expected == 6);
	CHECK(AZOTH_ATOMIC_COMPARE_EXCHANGE_WEAK_EXPLICIT(&storage, &expected, 8, AZO_MEMORY_ORDER_ACQ_REL, AZO_MEMORY_ORDER_ACQUIRE) && expected == 6);
	CHECK(AZOTH_ATOMIC_FETCH_ADD_EXPLICIT(&storage, 2, AZO_MEMORY_ORDER_RELAXED) == 8);
	CHECK(AZOTH_ATOMIC_FETCH_SUB_EXPLICIT(&storage, 1, AZO_MEMORY_ORDER_RELEASE) == 10);
	CHECK(AZOTH_ATOMIC_FETCH_AND_EXPLICIT(&storage, 0xc, AZO_MEMORY_ORDER_ACQUIRE) == 9);
	CHECK(AZOTH_ATOMIC_FETCH_OR_EXPLICIT(&storage, 3, AZO_MEMORY_ORDER_ACQ_REL) == 8);
	CHECK(AZOTH_ATOMIC_FETCH_XOR_EXPLICIT(&storage, 1, AZO_MEMORY_ORDER_SEQ_CST) == 11);
	AZOTH_ATOMIC_ADD_EXPLICIT(&storage, 5, AZO_MEMORY_ORDER_RELAXED);
	AZOTH_ATOMIC_SUB_EXPLICIT(&storage, 3, AZO_MEMORY_ORDER_RELEASE);
	AZOTH_ATOMIC_AND_EXPLICIT(&storage, 0x6, AZO_MEMORY_ORDER_ACQUIRE);
	AZOTH_ATOMIC_OR_EXPLICIT(&storage, 1, AZO_MEMORY_ORDER_ACQ_REL);
	AZOTH_ATOMIC_XOR_EXPLICIT(&storage, 4, AZO_MEMORY_ORDER_SEQ_CST);
	CHECK(AZOTH_ATOMIC_LOAD(&storage) == 1);

	// Invalid orders run as sequentially consistent.
	AZOTH_ATOMIC_STORE_EXPLICIT(&storage, 2, AZO_MEMORY_ORDER_ACQUIRE);
	CHECK(AZOTH_ATOMIC_LOAD_EXPLICIT(&storage, AZO_MEMORY_ORDER_RELEASE) == 2);
	CHECK(AZOTH_ATOMIC_LOAD_EXPLICIT(&storage, AZO_MEMORY_ORDER_ACQ_REL) == 2);
	expected = 2;
	CHECK(AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG_EXPLICIT(&storage, &expected, 3, AZO_MEMORY_ORDER_RELAXED, AZO_MEMORY_ORDER_RELEASE));
	AZOTH_ATOMIC_DESTROY(&storage);

	azo_atomic_t(bool) boolean = { 0 };
	_Bool boolExpected		   = 0;
	AZOTH_ATOMIC_INIT(&boolean, 0);
	AZOTH_ATOMIC_STORE_EXPLICIT(&boolean, 1, AZO_MEMORY_ORDER_RELEASE);
	CHECK(AZOTH_ATOMIC_LOAD_EXPLICIT(&boolean, AZO_MEMORY_ORDER_ACQUIRE));
	CHECK(AZOTH_ATOMIC_EXCHANGE_EXPLICIT(&boolean, 0, AZO_MEMORY_ORDER_ACQ_REL));
	CHECK(AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG_EXPLICIT(&boolean, &boolExpected, 1, AZO_MEMORY_ORDER_ACQ_REL, AZO_MEMORY_ORDER_ACQUIRE));
	CHECK(AZOTH_ATOMIC_LOAD(&boolean));
	AZOTH_ATOMIC_DESTROY(&boolean);

	int elements[3]				 = { 0 };
	const ptrdiff_t stride		 = (ptrdiff_t)sizeof(elements[0]);
	azo_atomic_t(void *) pointer = { 0 };
	void * pointerExpected		 = &elements[1];
	AZOTH_ATOMIC_INIT(&pointer, NULL);
	AZOTH_ATOMIC_STORE_EXPLICIT(&pointer, &elements[0], AZO_MEMORY_ORDER_RELEASE);
	CHECK(AZOTH_ATOMIC_LOAD_EXPLICIT(&pointer, AZO_MEMORY_ORDER_ACQUIRE) == &elements[0]);
	CHECK(AZOTH_ATOMIC_EXCHANGE_EXPLICIT(&pointer, &elements[2], AZO_MEMORY_ORDER_ACQ_REL) == &elements[0]);
	CHECK(!AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG_EXPLICIT(&pointer, &pointerExpected, &elements[0], AZO_MEMORY_ORDER_SEQ_CST, AZO_MEMORY_ORDER_RELAXED) &&
		  pointerExpected == &elements[2]);
	CHECK(AZOTH_ATOMIC_FETCH_SUB_EXPLICIT(&pointer, stride, AZO_MEMORY_ORDER_RELAXED) == &elements[2]);
	CHECK(AZOTH_ATOMIC_FETCH_ADD_EXPLICIT(&pointer, -stride, AZO_MEMORY_ORDER_RELEASE) == &elements[1]);
	AZOTH_ATOMIC_ADD_EXPLICIT(&pointer, 2 * stride, AZO_MEMORY_ORDER_ACQUIRE);
	AZOTH_ATOMIC_SUB_EXPLICIT(&pointer, stride, AZO_MEMORY_ORDER_ACQ_REL);
	CHECK(AZOTH_ATOMIC_LOAD(&pointer) == &elements[1]);
	AZOTH_ATOMIC_DESTROY(&pointer);

	azo_atomic_flag_t flag = { 0 };
	azoth_atomic_flag_init(&flag);
	CHECK(!azoth_atomic_flag_test_and_set_explicit(&flag, AZO_MEMORY_ORDER_ACQUIRE));
	CHECK(azoth_atomic_flag_test_explicit(&flag, AZO_MEMORY_ORDER_ACQUIRE));
	azoth_atomic_flag_clear_explicit(&flag, AZO_MEMORY_ORDER_RELEASE);
	CHECK(!azoth_atomic_flag_test_explicit(&flag, AZO_MEMORY_ORDER_RELAXED));
	azoth_atomic_flag_destroy(&flag);

	azoth_atomic_thread_fence_explicit(AZO_MEMORY_ORDER_ACQ_REL);
	azoth_atomic_signal_fence_explicit(AZO_MEMORY_ORDER_ACQUIRE);

	return failures;
}

typedef struct atomic_evaluation
{
	azo_atomic_t(int32_t) storage;
	int objectCalls;
	int operandCalls;
	int expectedCalls;
	int32_t expected;
} atomic_evaluation;

static azo_atomic_t(int32_t) * evaluate_object(atomic_evaluation * evaluation)
{
	++evaluation->objectCalls;

	return &evaluation->storage;
}

static int32_t evaluate_operand(atomic_evaluation * evaluation, int32_t operand)
{
	++evaluation->operandCalls;

	return operand;
}

static int32_t * evaluate_expected(atomic_evaluation * evaluation)
{
	++evaluation->expectedCalls;

	return &evaluation->expected;
}

#define CHECK_BINARY_EVALUATION(operation)                                                                                                                     \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		int objectCalls	 = evaluation.objectCalls;                                                                                                             \
		int operandCalls = evaluation.operandCalls;                                                                                                            \
		operation(evaluate_object(&evaluation), evaluate_operand(&evaluation, 1));                                                                             \
		CHECK(evaluation.objectCalls == objectCalls + 1 && evaluation.operandCalls == operandCalls + 1);                                                       \
	} while (0)

static int check_single_evaluation(void)
{
	int failures				 = 0;
	atomic_evaluation evaluation = { 0 };
	AZOTH_ATOMIC_INIT(evaluate_object(&evaluation), evaluate_operand(&evaluation, 0));
	CHECK(evaluation.objectCalls == 1 && evaluation.operandCalls == 1);
	CHECK(AZOTH_ATOMIC_LOAD(evaluate_object(&evaluation)) == 0);
	CHECK(evaluation.objectCalls == 2 && evaluation.operandCalls == 1);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_STORE);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_EXCHANGE);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_FETCH_ADD);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_FETCH_SUB);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_FETCH_AND);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_FETCH_OR);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_FETCH_XOR);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_ADD);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_SUB);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_AND);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_OR);
	CHECK_BINARY_EVALUATION(AZOTH_ATOMIC_XOR);
	CHECK(AZOTH_ATOMIC_LOAD(&evaluation.storage) == 0);
	int objectCalls	 = evaluation.objectCalls;
	int operandCalls = evaluation.operandCalls;
	CHECK(AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(evaluate_object(&evaluation), evaluate_expected(&evaluation), evaluate_operand(&evaluation, 1)));
	CHECK(evaluation.objectCalls == objectCalls + 1 && evaluation.operandCalls == operandCalls + 1 && evaluation.expectedCalls == 1);
	CHECK(!AZOTH_ATOMIC_COMPARE_EXCHANGE_WEAK(evaluate_object(&evaluation), evaluate_expected(&evaluation), evaluate_operand(&evaluation, 2)));
	CHECK(evaluation.objectCalls == objectCalls + 2 && evaluation.operandCalls == operandCalls + 2 && evaluation.expectedCalls == 2);
	CHECK(evaluation.expected == 1);
	AZOTH_ATOMIC_DESTROY(evaluate_object(&evaluation));
	CHECK(evaluation.objectCalls == objectCalls + 3);

	return failures;
}

int main(void)
{
	int failures = check_integers() + check_bool() + check_pointer() + check_flag() + check_single_evaluation() + check_min_max() + check_explicit();
	azoth_atomic_thread_fence();
	azoth_atomic_signal_fence();

	return failures == 0 ? 0 : 1;
}
