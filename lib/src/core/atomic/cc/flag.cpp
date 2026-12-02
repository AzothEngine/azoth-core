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

#include "azoth/core/atomic/cc/flag.h"

#include "storage.hpp"

namespace
{
	using flag_atomic = std::atomic<unsigned char>;
} // namespace

void azoth_atomic_flag_init(azo_atomic_flag_t * flag)
{
	std::construct_at(azo::detail_atomic::atomic_address<flag_atomic>(flag));
}

void azoth_atomic_flag_destroy(azo_atomic_flag_t * flag)
{
	std::destroy_at(&azo::detail_atomic::atomic_object<flag_atomic>(flag));
}

bool azoth_atomic_flag_test_and_set(azo_atomic_flag_t * flag)
{
	return azo::detail_atomic::atomic_object<flag_atomic>(flag).exchange(1, std::memory_order_seq_cst) != 0;
}

bool azoth_atomic_flag_test(azo_atomic_flag_t * flag)
{
	return azo::detail_atomic::atomic_object<flag_atomic>(flag).load(std::memory_order_seq_cst) != 0;
}

void azoth_atomic_flag_clear(azo_atomic_flag_t * flag)
{
	azo::detail_atomic::atomic_object<flag_atomic>(flag).store(0, std::memory_order_seq_cst);
}

bool azoth_atomic_flag_test_and_set_explicit(azo_atomic_flag_t * flag, azo_memory_order order)
{
	return azo::detail_atomic::atomic_object<flag_atomic>(flag).exchange(1, azo::detail_atomic::rmw_order(order)) != 0;
}

bool azoth_atomic_flag_test_explicit(azo_atomic_flag_t * flag, azo_memory_order order)
{
	return azo::detail_atomic::atomic_object<flag_atomic>(flag).load(azo::detail_atomic::load_order(order)) != 0;
}

void azoth_atomic_flag_clear_explicit(azo_atomic_flag_t * flag, azo_memory_order order)
{
	azo::detail_atomic::atomic_object<flag_atomic>(flag).store(0, azo::detail_atomic::store_order(order));
}
