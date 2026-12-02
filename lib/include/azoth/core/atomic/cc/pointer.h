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

	AZO_CORE_API void internal_azoth_atomic_init_ptr(azo_atomic_t(void *) * storage, void * value);
	AZO_CORE_API void internal_azoth_atomic_destroy_ptr(azo_atomic_t(void *) * storage);
	AZO_CORE_API void * internal_azoth_atomic_load_ptr(azo_atomic_t(void *) * storage);
	AZO_CORE_API void internal_azoth_atomic_store_ptr(azo_atomic_t(void *) * storage, void * value);
	AZO_CORE_API void * internal_azoth_atomic_exchange_ptr(azo_atomic_t(void *) * storage, void * value);
	AZO_CORE_API int internal_azoth_atomic_compare_exchange_ptr(azo_atomic_t(void *) * storage, void ** expected, void * desired);

	// Offsets on pointer storage count bytes.
	AZO_CORE_API void * internal_azoth_atomic_fetch_add_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes);
	AZO_CORE_API void * internal_azoth_atomic_fetch_sub_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes);
	AZO_CORE_API void internal_azoth_atomic_add_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes);
	AZO_CORE_API void internal_azoth_atomic_sub_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes);

	AZO_CORE_API void * internal_azoth_atomic_load_explicit_ptr(azo_atomic_t(void *) * storage, azo_memory_order order);
	AZO_CORE_API void internal_azoth_atomic_store_explicit_ptr(azo_atomic_t(void *) * storage, void * value, azo_memory_order order);
	AZO_CORE_API void * internal_azoth_atomic_exchange_explicit_ptr(azo_atomic_t(void *) * storage, void * value, azo_memory_order order);
	AZO_CORE_API int internal_azoth_atomic_compare_exchange_explicit_ptr(
		azo_atomic_t(void *) * storage, void ** expected, void * desired, azo_memory_order success, azo_memory_order failure);
	AZO_CORE_API void * internal_azoth_atomic_fetch_add_explicit_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes, azo_memory_order order);
	AZO_CORE_API void * internal_azoth_atomic_fetch_sub_explicit_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes, azo_memory_order order);
	AZO_CORE_API void internal_azoth_atomic_add_explicit_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes, azo_memory_order order);
	AZO_CORE_API void internal_azoth_atomic_sub_explicit_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes, azo_memory_order order);

#ifdef __cplusplus
}
#endif
