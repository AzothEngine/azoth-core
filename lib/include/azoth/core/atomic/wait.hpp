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

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"

#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <ratio>
#include <type_traits>

namespace azo
{
	namespace detail_atomic
	{
		// Sleeps only if the bytes at address equal expected. A negative timeout never expires.
		AZO_CORE_API void wait_on_address(const void * address, std::uint64_t expected, std::size_t size, std::int64_t timeoutNanoseconds) AZO_NOEXCEPT;
		AZO_CORE_API void wake_one(const void * address, std::size_t size) AZO_NOEXCEPT;
		AZO_CORE_API void wake_all(const void * address, std::size_t size) AZO_NOEXCEPT;

		// Linux futexes compare 32 bits. An 8-byte wait could miss a change to the other half.
		inline constexpr bool WaitsOnEightBytes = !AZOTH_OS_LINUX;

		template <typename T>
		concept timed_waitable =
			std::is_trivially_copyable_v<T> && (std::has_unique_object_representations_v<T> || std::floating_point<T>) &&
			(sizeof(T) == 4 || (sizeof(T) == 8 && WaitsOnEightBytes)) && std::atomic<T>::is_always_lock_free && sizeof(std::atomic<T>) == sizeof(T);

		template <typename T>
		[[nodiscard]] std::uint64_t bits_of(const T value) AZO_NOEXCEPT
		{
			if constexpr (sizeof(T) == 4)
			{
				return std::bit_cast<std::uint32_t>(value);
			}
			else
			{
				return std::bit_cast<std::uint64_t>(value);
			}
		}

		template <typename Rep, typename Period>
		[[nodiscard]] std::int64_t timeout_nanoseconds(const std::chrono::duration<Rep, Period> remaining) AZO_NOEXCEPT
		{
			constexpr double longest = 9.0e18;
			const double nanoseconds = std::chrono::duration<double, std::nano>(remaining).count();

			return nanoseconds >= longest ? static_cast<std::int64_t>(longest) : static_cast<std::int64_t>(std::ceil(nanoseconds));
		}
	} // namespace detail_atomic

	template <detail_atomic::timed_waitable T, typename Clock, typename Duration>
	bool atomic_wait_until(const std::atomic<T> * object, const std::type_identity_t<T> old, const std::chrono::time_point<Clock, Duration> & deadline,
		const std::memory_order order = std::memory_order_seq_cst) AZO_NOEXCEPT
	{
		const std::uint64_t expected = detail_atomic::bits_of(old);
		while (detail_atomic::bits_of(object->load(order)) == expected)
		{
			const auto remaining = deadline - Clock::now();
			if (remaining <= decltype(remaining)::zero())
			{
				return false;
			}

			detail_atomic::wait_on_address(object, expected, sizeof(T), detail_atomic::timeout_nanoseconds(remaining));
		}

		return true;
	}

	template <detail_atomic::timed_waitable T, typename Rep, typename Period>
	bool atomic_wait_for(const std::atomic<T> * object, const std::type_identity_t<T> old, const std::chrono::duration<Rep, Period> & timeout,
		const std::memory_order order = std::memory_order_seq_cst) AZO_NOEXCEPT
	{
		using Clock					= std::chrono::steady_clock;
		const Clock::time_point now = Clock::now();
		const auto headroom			= (Clock::time_point::max)() - now;
		if (std::chrono::duration<double>(timeout) >= std::chrono::duration<double>(headroom))
		{
			return atomic_wait_until(object, old, (Clock::time_point::max)(), order);
		}

		return atomic_wait_until(object, old, now + std::chrono::ceil<Clock::duration>(timeout), order);
	}

	template <detail_atomic::timed_waitable T>
	void atomic_notify_one(std::atomic<T> * object) AZO_NOEXCEPT
	{
		object->notify_one();
		detail_atomic::wake_one(object, sizeof(T));
	}

	template <detail_atomic::timed_waitable T>
	void atomic_notify_all(std::atomic<T> * object) AZO_NOEXCEPT
	{
		object->notify_all();
		detail_atomic::wake_all(object, sizeof(T));
	}
} // namespace azo
