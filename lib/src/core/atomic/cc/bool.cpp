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

#include "azoth/core/atomic/cc/bool.h"

#include "storage.hpp"

void internal_azoth_atomic_init_bool(azo_atomic_t(bool) * storage, bool value)
{
	std::construct_at(azo::detail_atomic::atomic_address<std::atomic<bool>>(storage), value);
}

void internal_azoth_atomic_destroy_bool(azo_atomic_t(bool) * storage)
{
	std::destroy_at(&azo::detail_atomic::atomic_object<std::atomic<bool>>(storage));
}

bool internal_azoth_atomic_load_bool(azo_atomic_t(bool) * storage)
{
	return azo::detail_atomic::atomic_object<std::atomic<bool>>(storage).load(std::memory_order_seq_cst);
}

void internal_azoth_atomic_store_bool(azo_atomic_t(bool) * storage, bool value)
{
	azo::detail_atomic::atomic_object<std::atomic<bool>>(storage).store(value, std::memory_order_seq_cst);
}

bool internal_azoth_atomic_exchange_bool(azo_atomic_t(bool) * storage, bool value)
{
	return azo::detail_atomic::atomic_object<std::atomic<bool>>(storage).exchange(value, std::memory_order_seq_cst);
}

int internal_azoth_atomic_compare_exchange_bool(azo_atomic_t(bool) * storage, bool * expected, bool desired)
{
	return azo::detail_atomic::atomic_object<std::atomic<bool>>(storage).compare_exchange_strong(*expected, desired, std::memory_order_seq_cst);
}

bool internal_azoth_atomic_load_explicit_bool(azo_atomic_t(bool) * storage, azo_memory_order order)
{
	return azo::detail_atomic::atomic_object<std::atomic<bool>>(storage).load(azo::detail_atomic::load_order(order));
}

void internal_azoth_atomic_store_explicit_bool(azo_atomic_t(bool) * storage, bool value, azo_memory_order order)
{
	azo::detail_atomic::atomic_object<std::atomic<bool>>(storage).store(value, azo::detail_atomic::store_order(order));
}

bool internal_azoth_atomic_exchange_explicit_bool(azo_atomic_t(bool) * storage, bool value, azo_memory_order order)
{
	return azo::detail_atomic::atomic_object<std::atomic<bool>>(storage).exchange(value, azo::detail_atomic::rmw_order(order));
}

int internal_azoth_atomic_compare_exchange_explicit_bool(
	azo_atomic_t(bool) * storage, bool * expected, bool desired, azo_memory_order success, azo_memory_order failure)
{
	return azo::detail_atomic::atomic_object<std::atomic<bool>>(storage).compare_exchange_strong(
		*expected, desired, azo::detail_atomic::rmw_order(success), azo::detail_atomic::load_order(failure));
}
