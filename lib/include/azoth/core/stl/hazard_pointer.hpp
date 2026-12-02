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

#include "azoth/base/attr/no_unique_address.hpp"
#include "azoth/base/config/interference.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/export/api.hpp"

#include <atomic>
#include <concepts>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace azo
{
	template <typename T, typename D = std::default_delete<T>>
	class hazard_pointer_obj_base;

	class hazard_pointer;

	namespace detail_hazard_pointer
	{
		struct retired_object
		{
			retired_object() AZO_NOEXCEPT = default;

			AZO_CORE_API retired_object(const retired_object & other) AZO_NOEXCEPT;

			AZO_CORE_API retired_object(retired_object && other) AZO_NOEXCEPT;

			AZO_CORE_API retired_object & operator=(const retired_object & other) AZO_NOEXCEPT;

			AZO_CORE_API retired_object & operator=(retired_object && other) AZO_NOEXCEPT;

			~retired_object() = default;

			retired_object * retired_next			  = nullptr;
			void (*retired_reclaim)(retired_object *) = nullptr;
		};

		struct alignas(DestructiveInterferenceSize) record
		{
			std::atomic<const retired_object *> hazard{ nullptr };
			std::atomic<bool> active{ false };
			record * next = nullptr;
		};

		template <typename T, typename D>
		struct base_info
		{
			using object  = T;
			using deleter = D;
			using base	  = hazard_pointer_obj_base<T, D>;
		};

		template <typename T, typename D>
		base_info<T, D> base_of(const volatile hazard_pointer_obj_base<T, D> * object);

		template <typename T>
		using base_info_t = decltype(detail_hazard_pointer::base_of(static_cast<T *>(nullptr)));

		template <typename T>
		concept hazard_protectable = std::is_class_v<T> && requires(T * object)
		{
			typename base_info_t<T>;
			requires std::same_as<typename base_info_t<T>::object, T>;
			requires std::is_convertible_v<T *, typename base_info_t<T>::base *>;
			static_cast<T *>(static_cast<base_info_t<T>::base *>(object));
		};

		[[nodiscard]] AZO_CORE_API record * acquire_record();
		AZO_CORE_API void release_record(record * owned) AZO_NOEXCEPT;
		AZO_CORE_API void retire(retired_object * object) AZO_NOEXCEPT;
	} // namespace detail_hazard_pointer

	template <typename T, typename D>
	class hazard_pointer_obj_base : private detail_hazard_pointer::retired_object
	{
		friend class hazard_pointer;

	public:
		void retire(D d = D()) AZO_NOEXCEPT
		{
			static_assert(
				detail_hazard_pointer::hazard_protectable<T>, "T must derive publicly and non-virtually from exactly one hazard_pointer_obj_base<T, D>");

			m_deleter		= std::move(d);
			retired_reclaim = &reclaimObject;
			detail_hazard_pointer::retire(this);
		}

	protected:
		// NOLINTBEGIN(bugprone-crtp-constructor-accessibility): [saferecl.hp.base] declares them protected.
		hazard_pointer_obj_base()											 = default;
		hazard_pointer_obj_base(const hazard_pointer_obj_base &)			 = default;
		hazard_pointer_obj_base(hazard_pointer_obj_base &&)					 = default;
		hazard_pointer_obj_base & operator=(const hazard_pointer_obj_base &) = default;
		hazard_pointer_obj_base & operator=(hazard_pointer_obj_base &&)		 = default;
		~hazard_pointer_obj_base()											 = default;
		// NOLINTEND(bugprone-crtp-constructor-accessibility)

	private:
		static void reclaimObject(detail_hazard_pointer::retired_object * object) AZO_NOEXCEPT
		{
			auto * base = static_cast<hazard_pointer_obj_base *>(object);
			D deleter{};
			deleter = std::move(base->m_deleter);
			deleter(static_cast<T *>(base));
		}

		AZO_ATTR_NO_UNIQUE_ADDRESS D m_deleter;
	};

	class hazard_pointer
	{
	public:
		hazard_pointer() AZO_NOEXCEPT = default;

		AZO_CORE_API hazard_pointer(hazard_pointer && other) AZO_NOEXCEPT;

		hazard_pointer(const hazard_pointer &)			   = delete;
		hazard_pointer & operator=(const hazard_pointer &) = delete;

		AZO_CORE_API hazard_pointer & operator=(hazard_pointer && other) AZO_NOEXCEPT;

		AZO_CORE_API ~hazard_pointer();

		[[nodiscard]] AZO_CORE_API bool empty() const AZO_NOEXCEPT;

		template <typename T>
		T * protect(const std::atomic<T *> & src) AZO_NOEXCEPT
		{
			T * ptr = src.load(std::memory_order_relaxed);
			while (!try_protect(ptr, src))
			{
			}

			return ptr;
		}

		template <typename T>
		bool try_protect(T *& ptr, const std::atomic<T *> & src) AZO_NOEXCEPT
		{
			static_assert(detail_hazard_pointer::hazard_protectable<T>, "T must be hazard-protectable");
			AZO_ASSERT(m_record != nullptr, "try_protect on an empty hazard_pointer");

			T * old = ptr;
			reset_protection(old);
			// Pairs with the reclaimer's fence so either this reload sees the unlink or the scan sees the hazard.
			std::atomic_thread_fence(std::memory_order_seq_cst);
			ptr = src.load(std::memory_order_acquire);
			if (old != ptr)
			{
				reset_protection();

				return false;
			}

			return true;
		}

		template <typename T>
		void reset_protection(const T * ptr) AZO_NOEXCEPT
		{
			static_assert(detail_hazard_pointer::hazard_protectable<T>, "T must be hazard-protectable");
			AZO_ASSERT(m_record != nullptr, "reset_protection on an empty hazard_pointer");

			using Base										  = detail_hazard_pointer::base_info_t<T>::base;
			const detail_hazard_pointer::retired_object * key = static_cast<const Base *>(ptr);
			m_record->hazard.store(key, std::memory_order_release);
		}

		void reset_protection(std::nullptr_t = nullptr) AZO_NOEXCEPT
		{
			AZO_ASSERT(m_record != nullptr, "reset_protection on an empty hazard_pointer");
			m_record->hazard.store(nullptr, std::memory_order_release);
		}

		AZO_CORE_API void swap(hazard_pointer & other) AZO_NOEXCEPT;

	private:
		friend AZO_CORE_API hazard_pointer make_hazard_pointer();

		explicit hazard_pointer(detail_hazard_pointer::record * owned) AZO_NOEXCEPT;

		detail_hazard_pointer::record * m_record = nullptr;
	};

	[[nodiscard]] AZO_CORE_API hazard_pointer make_hazard_pointer();

	AZO_CORE_API void swap(hazard_pointer & a, hazard_pointer & b) AZO_NOEXCEPT;

	/**
	 * \brief Not in C++26. Runs reclamation passes until one reclaims nothing. Inside a deleter it leaves them to the running pass.
	 */
	AZO_CORE_API void hazard_pointer_reclaim() AZO_NOEXCEPT;
} // namespace azo
