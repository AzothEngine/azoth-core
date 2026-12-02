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

#define CHECK_WIDTH(bits, type)                                                                                                                                \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		_Static_assert(sizeof(azo_atomic_t(type)) == sizeof(type), "atomic storage width");                                                                    \
		_Static_assert(_Alignof(azo_atomic_t(type)) == sizeof(type), "atomic storage alignment");                                                              \
		_Static_assert(offsetof(azo_atomic_t(type), opaque) == 0, "atomic storage offset");                                                                    \
		_Static_assert(_Generic((azo_atomic_t(type) *)0, type *: 0, default: 1), "storage type is distinct");                                                  \
		azo_atomic_t(type) storage	   = { 0 };                                                                                                                \
		azo_atomic_t(type) elements[3] = { 0 };                                                                                                                \
		AZOTH_ATOMIC_INIT(&storage, 0);                                                                                                                        \
		AZOTH_ATOMIC_INIT(&elements[0], 1);                                                                                                                    \
		AZOTH_ATOMIC_INIT(&elements[1], 2);                                                                                                                    \
		AZOTH_ATOMIC_INIT(&elements[2], 3);                                                                                                                    \
		_Static_assert(sizeof(elements) == 3 * sizeof(type), "atomic array spacing");                                                                          \
		if (AZOTH_ATOMIC_EXCHANGE(&elements[1], 9) != 2)                                                                                                       \
			return 6;                                                                                                                                          \
		if (AZOTH_ATOMIC_LOAD(&elements[0]) != 1 || AZOTH_ATOMIC_LOAD(&elements[2]) != 3)                                                                      \
			return 7;                                                                                                                                          \
		type expected = 3;                                                                                                                                     \
		AZOTH_ATOMIC_STORE(&storage, 3);                                                                                                                       \
		if (AZOTH_ATOMIC_LOAD(&storage) != 3)                                                                                                                  \
			return 1;                                                                                                                                          \
		if (AZOTH_ATOMIC_EXCHANGE(&storage, 5) != 3)                                                                                                           \
			return 2;                                                                                                                                          \
		if (AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, 7) != 0 || expected != 5)                                                                \
			return 3;                                                                                                                                          \
		if (AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(&storage, &expected, 7) != 1 || expected != 5)                                                                \
			return 4;                                                                                                                                          \
		if (AZOTH_ATOMIC_LOAD(&storage) != 7)                                                                                                                  \
			return 5;                                                                                                                                          \
		AZOTH_ATOMIC_DESTROY(&storage);                                                                                                                        \
		AZOTH_ATOMIC_DESTROY(&elements[0]);                                                                                                                    \
		AZOTH_ATOMIC_DESTROY(&elements[1]);                                                                                                                    \
		AZOTH_ATOMIC_DESTROY(&elements[2]);                                                                                                                    \
	} while (0)

int main(void)
{
	CHECK_WIDTH(8, uint8_t);
	CHECK_WIDTH(16, uint16_t);
	CHECK_WIDTH(32, uint32_t);
	CHECK_WIDTH(64, uint64_t);

	return 0;
}
