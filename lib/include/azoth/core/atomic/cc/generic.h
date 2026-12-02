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

#include "azoth/core/atomic/cc/bool.h"
#include "azoth/core/atomic/cc/integer.h"
#include "azoth/core/atomic/cc/pointer.h"

#ifndef __cplusplus

	// Each row starts with a comma so the list can directly follow the controlling expression.
	#define INTERNAL_AZOTH_ATOMIC_DISPATCH(suffix, type, operation) , azo_atomic_##suffix * : internal_azoth_##operation##_##suffix

	#define INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, operation)                                                                                           \
		_Generic((object)INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(INTERNAL_AZOTH_ATOMIC_DISPATCH, operation))

	#define INTERNAL_AZOTH_ATOMIC_SELECT_OFFSETS(object, operation)                                                                                            \
		_Generic((object)INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(INTERNAL_AZOTH_ATOMIC_DISPATCH, operation), azo_atomic_ptr *: internal_azoth_##operation##_ptr)

	#define INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, operation)                                                                                             \
		_Generic((object)INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(INTERNAL_AZOTH_ATOMIC_DISPATCH, operation),                                                       \
			azo_atomic_bool *: internal_azoth_##operation##_bool,                                                                                              \
			azo_atomic_ptr *: internal_azoth_##operation##_ptr)

	#define AZOTH_ATOMIC_INIT(object, value)	 INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_init)(object, value)
	#define AZOTH_ATOMIC_DESTROY(object)		 INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_destroy)(object)
	#define AZOTH_ATOMIC_LOAD(object)			 INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_load)(object)
	#define AZOTH_ATOMIC_STORE(object, value)	 INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_store)(object, value)
	#define AZOTH_ATOMIC_EXCHANGE(object, value) INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_exchange)(object, value)
	#define AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(object, expected, desired)                                                                                    \
		INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_compare_exchange)(object, expected, desired)
	#define AZOTH_ATOMIC_FETCH_ADD(object, value) INTERNAL_AZOTH_ATOMIC_SELECT_OFFSETS(object, atomic_fetch_add)(object, value)
	#define AZOTH_ATOMIC_FETCH_SUB(object, value) INTERNAL_AZOTH_ATOMIC_SELECT_OFFSETS(object, atomic_fetch_sub)(object, value)
	#define AZOTH_ATOMIC_FETCH_AND(object, value) INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_and)(object, value)
	#define AZOTH_ATOMIC_FETCH_OR(object, value)  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_or)(object, value)
	#define AZOTH_ATOMIC_FETCH_XOR(object, value) INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_xor)(object, value)
	#define AZOTH_ATOMIC_ADD(object, value)		  INTERNAL_AZOTH_ATOMIC_SELECT_OFFSETS(object, atomic_add)(object, value)
	#define AZOTH_ATOMIC_SUB(object, value)		  INTERNAL_AZOTH_ATOMIC_SELECT_OFFSETS(object, atomic_sub)(object, value)
	#define AZOTH_ATOMIC_AND(object, value)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_and)(object, value)
	#define AZOTH_ATOMIC_OR(object, value)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_or)(object, value)
	#define AZOTH_ATOMIC_XOR(object, value)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_xor)(object, value)

	#define AZOTH_ATOMIC_COMPARE_EXCHANGE_WEAK(object, expected, desired) AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG(object, expected, desired)

	#define AZOTH_ATOMIC_FETCH_MIN(object, value) INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_min)(object, value)
	#define AZOTH_ATOMIC_FETCH_MAX(object, value) INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_max)(object, value)
	#define AZOTH_ATOMIC_MIN(object, value)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_min)(object, value)
	#define AZOTH_ATOMIC_MAX(object, value)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_max)(object, value)

	#define AZOTH_ATOMIC_LOAD_EXPLICIT(object, order)			 INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_load_explicit)(object, order)
	#define AZOTH_ATOMIC_STORE_EXPLICIT(object, value, order)	 INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_store_explicit)(object, value, order)
	#define AZOTH_ATOMIC_EXCHANGE_EXPLICIT(object, value, order) INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_exchange_explicit)(object, value, order)
	#define AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG_EXPLICIT(object, expected, desired, success, failure)                                                         \
		INTERNAL_AZOTH_ATOMIC_SELECT_VALUES(object, atomic_compare_exchange_explicit)(object, expected, desired, success, failure)
	#define AZOTH_ATOMIC_COMPARE_EXCHANGE_WEAK_EXPLICIT(object, expected, desired, success, failure)                                                           \
		AZOTH_ATOMIC_COMPARE_EXCHANGE_STRONG_EXPLICIT(object, expected, desired, success, failure)
	#define AZOTH_ATOMIC_FETCH_ADD_EXPLICIT(object, value, order) INTERNAL_AZOTH_ATOMIC_SELECT_OFFSETS(object, atomic_fetch_add_explicit)(object, value, order)
	#define AZOTH_ATOMIC_FETCH_SUB_EXPLICIT(object, value, order) INTERNAL_AZOTH_ATOMIC_SELECT_OFFSETS(object, atomic_fetch_sub_explicit)(object, value, order)
	#define AZOTH_ATOMIC_FETCH_AND_EXPLICIT(object, value, order) INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_and_explicit)(object, value, order)
	#define AZOTH_ATOMIC_FETCH_OR_EXPLICIT(object, value, order)  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_or_explicit)(object, value, order)
	#define AZOTH_ATOMIC_FETCH_XOR_EXPLICIT(object, value, order) INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_xor_explicit)(object, value, order)
	#define AZOTH_ATOMIC_FETCH_MIN_EXPLICIT(object, value, order) INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_min_explicit)(object, value, order)
	#define AZOTH_ATOMIC_FETCH_MAX_EXPLICIT(object, value, order) INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_fetch_max_explicit)(object, value, order)
	#define AZOTH_ATOMIC_ADD_EXPLICIT(object, value, order)		  INTERNAL_AZOTH_ATOMIC_SELECT_OFFSETS(object, atomic_add_explicit)(object, value, order)
	#define AZOTH_ATOMIC_SUB_EXPLICIT(object, value, order)		  INTERNAL_AZOTH_ATOMIC_SELECT_OFFSETS(object, atomic_sub_explicit)(object, value, order)
	#define AZOTH_ATOMIC_AND_EXPLICIT(object, value, order)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_and_explicit)(object, value, order)
	#define AZOTH_ATOMIC_OR_EXPLICIT(object, value, order)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_or_explicit)(object, value, order)
	#define AZOTH_ATOMIC_XOR_EXPLICIT(object, value, order)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_xor_explicit)(object, value, order)
	#define AZOTH_ATOMIC_MIN_EXPLICIT(object, value, order)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_min_explicit)(object, value, order)
	#define AZOTH_ATOMIC_MAX_EXPLICIT(object, value, order)		  INTERNAL_AZOTH_ATOMIC_SELECT_INTEGERS(object, atomic_max_explicit)(object, value, order)

#endif
