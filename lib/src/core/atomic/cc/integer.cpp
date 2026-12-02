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

#include "azoth/core/atomic/cc/integer.h"
#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include "azoth/core/atomic/min_max.hpp"

#include "storage.hpp"

namespace
{
	template <typename T>
	T fetch_add(std::atomic<T> & object, T value, std::memory_order order) AZO_NOEXCEPT
	{
		return object.fetch_add(value, order);
	}

	template <typename T>
	T fetch_sub(std::atomic<T> & object, T value, std::memory_order order) AZO_NOEXCEPT
	{
		return object.fetch_sub(value, order);
	}

	template <typename T>
	T fetch_and(std::atomic<T> & object, T value, std::memory_order order) AZO_NOEXCEPT
	{
		return object.fetch_and(value, order);
	}

	template <typename T>
	T fetch_or(std::atomic<T> & object, T value, std::memory_order order) AZO_NOEXCEPT
	{
		return object.fetch_or(value, order);
	}

	template <typename T>
	T fetch_xor(std::atomic<T> & object, T value, std::memory_order order) AZO_NOEXCEPT
	{
		return object.fetch_xor(value, order);
	}

	template <typename T>
	T fetch_min(std::atomic<T> & object, T value, std::memory_order order) AZO_NOEXCEPT
	{
		return azo::atomic_fetch_min_explicit(&object, value, order);
	}

	template <typename T>
	T fetch_max(std::atomic<T> & object, T value, std::memory_order order) AZO_NOEXCEPT
	{
		return azo::atomic_fetch_max_explicit(&object, value, order);
	}
} // namespace

#define INTERNAL_AZOTH_ATOMIC_OBJECT(type) azo::detail_atomic::atomic_object<std::atomic<type>>(storage)

#define INTERNAL_AZOTH_ATOMIC_INTEGER_RMW(suffix, type, operation)                                                                                             \
	type internal_azoth_atomic_fetch_##operation##_##suffix(azo_atomic_##suffix * storage, type value)                                                         \
	{                                                                                                                                                          \
		return fetch_##operation(INTERNAL_AZOTH_ATOMIC_OBJECT(type), value, std::memory_order_seq_cst);                                                        \
	}                                                                                                                                                          \
	void internal_azoth_atomic_##operation##_##suffix(azo_atomic_##suffix * storage, type value)                                                               \
	{                                                                                                                                                          \
		AZO_DISCARD(fetch_##operation(INTERNAL_AZOTH_ATOMIC_OBJECT(type), value, std::memory_order_seq_cst));                                            \
	}                                                                                                                                                          \
	type internal_azoth_atomic_fetch_##operation##_explicit_##suffix(azo_atomic_##suffix * storage, type value, azo_memory_order order)                        \
	{                                                                                                                                                          \
		return fetch_##operation(INTERNAL_AZOTH_ATOMIC_OBJECT(type), value, azo::detail_atomic::rmw_order(order));                                             \
	}                                                                                                                                                          \
	void internal_azoth_atomic_##operation##_explicit_##suffix(azo_atomic_##suffix * storage, type value, azo_memory_order order)                              \
	{                                                                                                                                                          \
		AZO_DISCARD(fetch_##operation(INTERNAL_AZOTH_ATOMIC_OBJECT(type), value, azo::detail_atomic::rmw_order(order)));                                 \
	}

#define INTERNAL_AZOTH_ATOMIC_INTEGER(suffix, type, context)                                                                                                   \
	void internal_azoth_atomic_init_##suffix(azo_atomic_##suffix * storage, type value)                                                                        \
	{                                                                                                                                                          \
		std::construct_at(azo::detail_atomic::atomic_address<std::atomic<type>>(storage), value);                                                              \
	}                                                                                                                                                          \
	void internal_azoth_atomic_destroy_##suffix(azo_atomic_##suffix * storage)                                                                                 \
	{                                                                                                                                                          \
		std::destroy_at(&INTERNAL_AZOTH_ATOMIC_OBJECT(type));                                                                                                  \
	}                                                                                                                                                          \
	type internal_azoth_atomic_load_##suffix(azo_atomic_##suffix * storage)                                                                                    \
	{                                                                                                                                                          \
		return INTERNAL_AZOTH_ATOMIC_OBJECT(type).load(std::memory_order_seq_cst);                                                                             \
	}                                                                                                                                                          \
	void internal_azoth_atomic_store_##suffix(azo_atomic_##suffix * storage, type value)                                                                       \
	{                                                                                                                                                          \
		INTERNAL_AZOTH_ATOMIC_OBJECT(type).store(value, std::memory_order_seq_cst);                                                                            \
	}                                                                                                                                                          \
	type internal_azoth_atomic_exchange_##suffix(azo_atomic_##suffix * storage, type value)                                                                    \
	{                                                                                                                                                          \
		return INTERNAL_AZOTH_ATOMIC_OBJECT(type).exchange(value, std::memory_order_seq_cst);                                                                  \
	}                                                                                                                                                          \
	int internal_azoth_atomic_compare_exchange_##suffix(azo_atomic_##suffix * storage, type * expected, type desired)                                          \
	{                                                                                                                                                          \
		return INTERNAL_AZOTH_ATOMIC_OBJECT(type).compare_exchange_strong(*expected, desired, std::memory_order_seq_cst);                                      \
	}                                                                                                                                                          \
	type internal_azoth_atomic_load_explicit_##suffix(azo_atomic_##suffix * storage, azo_memory_order order)                                                   \
	{                                                                                                                                                          \
		return INTERNAL_AZOTH_ATOMIC_OBJECT(type).load(azo::detail_atomic::load_order(order));                                                                 \
	}                                                                                                                                                          \
	void internal_azoth_atomic_store_explicit_##suffix(azo_atomic_##suffix * storage, type value, azo_memory_order order)                                      \
	{                                                                                                                                                          \
		INTERNAL_AZOTH_ATOMIC_OBJECT(type).store(value, azo::detail_atomic::store_order(order));                                                               \
	}                                                                                                                                                          \
	type internal_azoth_atomic_exchange_explicit_##suffix(azo_atomic_##suffix * storage, type value, azo_memory_order order)                                   \
	{                                                                                                                                                          \
		return INTERNAL_AZOTH_ATOMIC_OBJECT(type).exchange(value, azo::detail_atomic::rmw_order(order));                                                       \
	}                                                                                                                                                          \
	int internal_azoth_atomic_compare_exchange_explicit_##suffix(                                                                                              \
		azo_atomic_##suffix * storage, type * expected, type desired, azo_memory_order success, azo_memory_order failure)                                      \
	{                                                                                                                                                          \
		return INTERNAL_AZOTH_ATOMIC_OBJECT(type).compare_exchange_strong(                                                                                     \
			*expected, desired, azo::detail_atomic::rmw_order(success), azo::detail_atomic::load_order(failure));                                              \
	}                                                                                                                                                          \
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
#undef INTERNAL_AZOTH_ATOMIC_OBJECT
