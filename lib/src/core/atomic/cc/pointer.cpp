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

#include "azoth/core/atomic/cc/pointer.h"
#include "azoth/base/pp/discard.hpp"

#include "storage.hpp"

#include <cstddef>

void internal_azoth_atomic_init_ptr(azo_atomic_t(void *) * storage, void * value)
{
	std::construct_at(azo::detail_atomic::atomic_address<std::atomic<std::byte *>>(storage), static_cast<std::byte *>(value));
}

void internal_azoth_atomic_destroy_ptr(azo_atomic_t(void *) * storage)
{
	std::destroy_at(&azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage));
}

void * internal_azoth_atomic_load_ptr(azo_atomic_t(void *) * storage)
{
	return azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).load(std::memory_order_seq_cst);
}

void internal_azoth_atomic_store_ptr(azo_atomic_t(void *) * storage, void * value)
{
	azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).store(static_cast<std::byte *>(value), std::memory_order_seq_cst);
}

void * internal_azoth_atomic_exchange_ptr(azo_atomic_t(void *) * storage, void * value)
{
	return azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).exchange(static_cast<std::byte *>(value), std::memory_order_seq_cst);
}

int internal_azoth_atomic_compare_exchange_ptr(azo_atomic_t(void *) * storage, void ** expected, void * desired)
{
	std::byte * observed = static_cast<std::byte *>(*expected);
	const bool changed	 = azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).compare_exchange_strong(
		observed, static_cast<std::byte *>(desired), std::memory_order_seq_cst);
	if (!changed)
	{
		*expected = observed;
	}

	return changed;
}

void * internal_azoth_atomic_fetch_add_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes)
{
	return azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).fetch_add(bytes, std::memory_order_seq_cst);
}

void * internal_azoth_atomic_fetch_sub_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes)
{
	return azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).fetch_sub(bytes, std::memory_order_seq_cst);
}

void internal_azoth_atomic_add_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes)
{
	AZO_DISCARD(azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).fetch_add(bytes, std::memory_order_seq_cst));
}

void internal_azoth_atomic_sub_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes)
{
	AZO_DISCARD(azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).fetch_sub(bytes, std::memory_order_seq_cst));
}

void * internal_azoth_atomic_load_explicit_ptr(azo_atomic_t(void *) * storage, azo_memory_order order)
{
	return azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).load(azo::detail_atomic::load_order(order));
}

void internal_azoth_atomic_store_explicit_ptr(azo_atomic_t(void *) * storage, void * value, azo_memory_order order)
{
	azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).store(static_cast<std::byte *>(value), azo::detail_atomic::store_order(order));
}

void * internal_azoth_atomic_exchange_explicit_ptr(azo_atomic_t(void *) * storage, void * value, azo_memory_order order)
{
	return azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).exchange(static_cast<std::byte *>(value), azo::detail_atomic::rmw_order(order));
}

int internal_azoth_atomic_compare_exchange_explicit_ptr(
	azo_atomic_t(void *) * storage, void ** expected, void * desired, azo_memory_order success, azo_memory_order failure)
{
	std::byte * observed = static_cast<std::byte *>(*expected);
	const bool changed	 = azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).compare_exchange_strong(
		observed, static_cast<std::byte *>(desired), azo::detail_atomic::rmw_order(success), azo::detail_atomic::load_order(failure));
	if (!changed)
	{
		*expected = observed;
	}

	return changed;
}

void * internal_azoth_atomic_fetch_add_explicit_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes, azo_memory_order order)
{
	return azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).fetch_add(bytes, azo::detail_atomic::rmw_order(order));
}

void * internal_azoth_atomic_fetch_sub_explicit_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes, azo_memory_order order)
{
	return azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).fetch_sub(bytes, azo::detail_atomic::rmw_order(order));
}

void internal_azoth_atomic_add_explicit_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes, azo_memory_order order)
{
	AZO_DISCARD(azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).fetch_add(bytes, azo::detail_atomic::rmw_order(order)));
}

void internal_azoth_atomic_sub_explicit_ptr(azo_atomic_t(void *) * storage, ptrdiff_t bytes, azo_memory_order order)
{
	AZO_DISCARD(azo::detail_atomic::atomic_object<std::atomic<std::byte *>>(storage).fetch_sub(bytes, azo::detail_atomic::rmw_order(order)));
}
