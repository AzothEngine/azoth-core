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

#include "azoth/base/pp/noexcept.hpp"

#include <atomic>
#include <memory>
#include <new>
#include <type_traits>

namespace azo::detail_atomic
{
	template <typename Atomic, typename Storage>
	Atomic * atomic_address(Storage * storage) AZO_NOEXCEPT
	{
		static_assert(Atomic::is_always_lock_free);

		static_assert(sizeof(Atomic) <= sizeof(Storage));
		static_assert(alignof(Atomic) <= alignof(Storage));

		return reinterpret_cast<Atomic *>(storage->opaque);
	}

	template <typename Atomic, typename Storage>
	Atomic & atomic_object(Storage * storage) AZO_NOEXCEPT
	{
		return *std::launder(atomic_address<Atomic>(storage));
	}

	[[nodiscard]] constexpr std::memory_order rmw_order(const azo_memory_order order) AZO_NOEXCEPT
	{
		switch (order)
		{
		case AZO_MEMORY_ORDER_RELAXED: return std::memory_order_relaxed;
		case AZO_MEMORY_ORDER_ACQUIRE: return std::memory_order_acquire;
		case AZO_MEMORY_ORDER_RELEASE: return std::memory_order_release;
		case AZO_MEMORY_ORDER_ACQ_REL: return std::memory_order_acq_rel;
		case AZO_MEMORY_ORDER_SEQ_CST: break;
		}

		return std::memory_order_seq_cst;
	}

	[[nodiscard]] constexpr std::memory_order load_order(const azo_memory_order order) AZO_NOEXCEPT
	{
		const std::memory_order mapped = rmw_order(order);

		return mapped == std::memory_order_release || mapped == std::memory_order_acq_rel ? std::memory_order_seq_cst : mapped;
	}

	[[nodiscard]] constexpr std::memory_order store_order(const azo_memory_order order) AZO_NOEXCEPT
	{
		const std::memory_order mapped = rmw_order(order);

		return mapped == std::memory_order_acquire || mapped == std::memory_order_acq_rel ? std::memory_order_seq_cst : mapped;
	}

	static_assert(rmw_order(AZO_MEMORY_ORDER_RELAXED) == std::memory_order_relaxed && rmw_order(AZO_MEMORY_ORDER_ACQUIRE) == std::memory_order_acquire &&
				  rmw_order(AZO_MEMORY_ORDER_RELEASE) == std::memory_order_release && rmw_order(AZO_MEMORY_ORDER_ACQ_REL) == std::memory_order_acq_rel &&
				  rmw_order(AZO_MEMORY_ORDER_SEQ_CST) == std::memory_order_seq_cst && rmw_order(static_cast<azo_memory_order>(7)) == std::memory_order_seq_cst);
	static_assert(load_order(AZO_MEMORY_ORDER_RELAXED) == std::memory_order_relaxed && load_order(AZO_MEMORY_ORDER_ACQUIRE) == std::memory_order_acquire &&
				  load_order(AZO_MEMORY_ORDER_RELEASE) == std::memory_order_seq_cst && load_order(AZO_MEMORY_ORDER_ACQ_REL) == std::memory_order_seq_cst &&
				  load_order(AZO_MEMORY_ORDER_SEQ_CST) == std::memory_order_seq_cst &&
				  load_order(static_cast<azo_memory_order>(7)) == std::memory_order_seq_cst);
	static_assert(store_order(AZO_MEMORY_ORDER_RELAXED) == std::memory_order_relaxed && store_order(AZO_MEMORY_ORDER_ACQUIRE) == std::memory_order_seq_cst &&
				  store_order(AZO_MEMORY_ORDER_RELEASE) == std::memory_order_release && store_order(AZO_MEMORY_ORDER_ACQ_REL) == std::memory_order_seq_cst &&
				  store_order(AZO_MEMORY_ORDER_SEQ_CST) == std::memory_order_seq_cst &&
				  store_order(static_cast<azo_memory_order>(7)) == std::memory_order_seq_cst);
} // namespace azo::detail_atomic
