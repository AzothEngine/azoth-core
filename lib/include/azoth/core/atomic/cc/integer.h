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

#pragma once

#include "azoth/core/atomic/cc/order.h"
#include "azoth/core/atomic/cc/types.h"

#include "azoth/core/export/api.hpp"

#ifdef __cplusplus
extern "C"
{
#endif

#define INTERNAL_AZOTH_ATOMIC_INTEGER_RMW(suffix, type, operation)                                                                                             \
	AZO_CORE_API type internal_azoth_atomic_fetch_##operation##_##suffix(azo_atomic_##suffix * storage, type value);                                           \
	AZO_CORE_API void internal_azoth_atomic_##operation##_##suffix(azo_atomic_##suffix * storage, type value);                                                 \
	AZO_CORE_API type internal_azoth_atomic_fetch_##operation##_explicit_##suffix(azo_atomic_##suffix * storage, type value, azo_memory_order order);          \
	AZO_CORE_API void internal_azoth_atomic_##operation##_explicit_##suffix(azo_atomic_##suffix * storage, type value, azo_memory_order order);

#define INTERNAL_AZOTH_ATOMIC_INTEGER(suffix, type, context)                                                                                                   \
	AZO_CORE_API void internal_azoth_atomic_init_##suffix(azo_atomic_##suffix * storage, type value);                                                          \
	AZO_CORE_API void internal_azoth_atomic_destroy_##suffix(azo_atomic_##suffix * storage);                                                                   \
	AZO_CORE_API type internal_azoth_atomic_load_##suffix(azo_atomic_##suffix * storage);                                                                      \
	AZO_CORE_API void internal_azoth_atomic_store_##suffix(azo_atomic_##suffix * storage, type value);                                                         \
	AZO_CORE_API type internal_azoth_atomic_exchange_##suffix(azo_atomic_##suffix * storage, type value);                                                      \
	AZO_CORE_API int internal_azoth_atomic_compare_exchange_##suffix(azo_atomic_##suffix * storage, type * expected, type desired);                            \
	AZO_CORE_API type internal_azoth_atomic_load_explicit_##suffix(azo_atomic_##suffix * storage, azo_memory_order order);                                     \
	AZO_CORE_API void internal_azoth_atomic_store_explicit_##suffix(azo_atomic_##suffix * storage, type value, azo_memory_order order);                        \
	AZO_CORE_API type internal_azoth_atomic_exchange_explicit_##suffix(azo_atomic_##suffix * storage, type value, azo_memory_order order);                     \
	AZO_CORE_API int internal_azoth_atomic_compare_exchange_explicit_##suffix(                                                                                 \
		azo_atomic_##suffix * storage, type * expected, type desired, azo_memory_order success, azo_memory_order failure);                                     \
	INTERNAL_AZOTH_ATOMIC_INTEGER_RMW(suffix, type, add)                                                                                                       \
	INTERNAL_AZOTH_ATOMIC_INTEGER_RMW(suffix, type, sub)                                                                                                       \
	INTERNAL_AZOTH_ATOMIC_INTEGER_RMW(suffix, type, and)                                                                                                       \
	INTERNAL_AZOTH_ATOMIC_INTEGER_RMW(suffix, type, or)                                                                                                        \
	INTERNAL_AZOTH_ATOMIC_INTEGER_RMW(suffix, type, xor)                                                                                                       \
	INTERNAL_AZOTH_ATOMIC_INTEGER_RMW(suffix, type, min)                                                                                                       \
	INTERNAL_AZOTH_ATOMIC_INTEGER_RMW(suffix, type, max)

	INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(INTERNAL_AZOTH_ATOMIC_INTEGER, 0)

#undef INTERNAL_AZOTH_ATOMIC_INTEGER
#undef INTERNAL_AZOTH_ATOMIC_INTEGER_RMW

#ifdef __cplusplus
}
#endif
