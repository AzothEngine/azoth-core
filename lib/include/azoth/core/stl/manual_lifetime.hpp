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

#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/aligned_storage.hpp"

#include <memory>
#include <new>
#include <type_traits>

namespace azo
{
	/**
	 * \brief Uninitialized storage for one T whose lifetime the caller controls.
	 */
	template <typename T>
	class manual_lifetime
	{
		static_assert(std::is_object_v<T>, "manual_lifetime<T> requires an object type.");
		static_assert(!std::is_array_v<T>, "manual_lifetime<T> does not support array types.");

	public:
		manual_lifetime() = default;

		manual_lifetime(manual_lifetime const &)			 = delete;
		manual_lifetime & operator=(manual_lifetime const &) = delete;

		manual_lifetime(manual_lifetime &&)				= delete;
		manual_lifetime & operator=(manual_lifetime &&) = delete;

		~manual_lifetime() = default;

		/**
		 * \brief Requires any previous object's lifetime to have ended.
		 */
		template <typename... Args>
		T & construct(Args &&... args) AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<T, Args...>)
		{
			// NOLINTNEXTLINE(*-pro-type-reinterpret-cast). Construct T in its aligned byte storage.
			return *std::construct_at(reinterpret_cast<T *>(m_storage.data), AZO_FWD(args)...);
		}

		/**
		 * \brief Requires a live object in the buffer.
		 */
		void destroy() AZO_NOEXCEPT
		{
			std::destroy_at(ptr());
		}

		/**
		 * \brief Both get overloads are valid only between construct and destroy.
		 */
		[[nodiscard]] T & get() AZO_NOEXCEPT
		{
			return *ptr();
		}

		[[nodiscard]] T const & get() const AZO_NOEXCEPT
		{
			return *ptr();
		}

	private:
		[[nodiscard]] T * ptr() AZO_NOEXCEPT
		{
			return std::launder(reinterpret_cast<T *>(m_storage.data)); // NOLINT(*-pro-type-reinterpret-cast). Recover the live T after storage reuse.
		}

		[[nodiscard]] T const * ptr() const AZO_NOEXCEPT
		{
			return std::launder(reinterpret_cast<T const *>(m_storage.data)); // NOLINT(*-pro-type-reinterpret-cast). Recover the live T after storage reuse.
		}

		aligned_storage_for<T> m_storage;
	};
} // namespace azo
