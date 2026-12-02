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

#include "azoth/base/pp/noexcept.hpp"

#include <atomic>
#include <cmath>
#include <concepts>
#include <type_traits>

namespace azo
{
	namespace detail_atomic
	{
		template <typename T>
		concept min_max_value = std::integral<T> || std::floating_point<T>;

		// The load half of an order for the first load and the failed exchanges.
		[[nodiscard]] constexpr std::memory_order load_part(const std::memory_order order) AZO_NOEXCEPT
		{
			switch (order)
			{
			case std::memory_order_release: return std::memory_order_relaxed;
			case std::memory_order_acq_rel: return std::memory_order_acquire;
			default:						return order;
			}
		}

		// NaN never replaces a value. Negative zero orders below positive zero.
		template <typename T>
		[[nodiscard]] bool replaces_min(const T value, const T current) AZO_NOEXCEPT
		{
			if constexpr (std::floating_point<T>)
			{
				return value < current || (value == current && std::signbit(value) && !std::signbit(current));
			}
			else
			{
				return value < current;
			}
		}

		template <typename T>
		[[nodiscard]] bool replaces_max(const T value, const T current) AZO_NOEXCEPT
		{
			if constexpr (std::floating_point<T>)
			{
				return value > current || (value == current && !std::signbit(value) && std::signbit(current));
			}
			else
			{
				return value > current;
			}
		}

		template <bool Max, typename Atomic, typename T>
		T fetch_replace(Atomic & object, const T value, const std::memory_order order) AZO_NOEXCEPT
		{
			const std::memory_order failure = load_part(order);
			T current						= object.load(failure);
			while ((Max ? replaces_max(value, current) : replaces_min(value, current)) && !object.compare_exchange_weak(current, value, order, failure))
			{
			}

			return current;
		}

		template <bool Max, typename Atomic, typename T>
		T fetch_min_max(Atomic & object, const T value, const std::memory_order order) AZO_NOEXCEPT
		{
#ifdef __cpp_lib_atomic_min_max
			if constexpr (std::integral<T>)
			{
				return Max ? object.fetch_max(value, order) : object.fetch_min(value, order);
			}
#endif

			return fetch_replace<Max>(object, value, order);
		}
	} // namespace detail_atomic

	template <detail_atomic::min_max_value T>
	T atomic_fetch_min_explicit(std::atomic<T> * object, const std::type_identity_t<T> value, const std::memory_order order) AZO_NOEXCEPT
	{
		return detail_atomic::fetch_min_max<false>(*object, value, order);
	}

	template <detail_atomic::min_max_value T>
	T atomic_fetch_max_explicit(std::atomic<T> * object, const std::type_identity_t<T> value, const std::memory_order order) AZO_NOEXCEPT
	{
		return detail_atomic::fetch_min_max<true>(*object, value, order);
	}

	template <detail_atomic::min_max_value T>
	T atomic_fetch_min(std::atomic<T> * object, const std::type_identity_t<T> value) AZO_NOEXCEPT
	{
		return atomic_fetch_min_explicit(object, value, std::memory_order_seq_cst);
	}

	template <detail_atomic::min_max_value T>
	T atomic_fetch_max(std::atomic<T> * object, const std::type_identity_t<T> value) AZO_NOEXCEPT
	{
		return atomic_fetch_max_explicit(object, value, std::memory_order_seq_cst);
	}

	template <detail_atomic::min_max_value T>
	T atomic_fetch_min(
		const std::atomic_ref<T> object, const std::type_identity_t<T> value, const std::memory_order order = std::memory_order_seq_cst) AZO_NOEXCEPT
	{
		return detail_atomic::fetch_min_max<false>(object, value, order);
	}

	template <detail_atomic::min_max_value T>
	T atomic_fetch_max(
		const std::atomic_ref<T> object, const std::type_identity_t<T> value, const std::memory_order order = std::memory_order_seq_cst) AZO_NOEXCEPT
	{
		return detail_atomic::fetch_min_max<true>(object, value, order);
	}
} // namespace azo
