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
#include "azoth/core/export/api.hpp"
#include "azoth/core/delegates/delegate.hpp"
#include "azoth/core/stl/hash.hpp"
#include "azoth/core/stl/vector.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace azo
{
	/**
	 * \brief Service identities determine startup ordering only.
	 */
	using subsystem_service = std::uint64_t;

	[[nodiscard]] constexpr subsystem_service make_subsystem_service(std::string_view name) AZO_NOEXCEPT
	{
		return hash::fnv1a64_hash(name);
	}

	/**
	 * \brief Both callbacks are optional, and a start callback returning false aborts startup.
	 */
	struct subsystem_desc
	{
		const char * name = nullptr;
		azo::vector<subsystem_service> providedServices;
		azo::vector<subsystem_service> requiredServices;
		func<bool> start;
		action<> stop;
	};

	/**
	 * \brief Starts dependencies first, breaks ties by registration order, and stops started subsystems in reverse start order.
	 */
	class subsystem_host
	{
	public:
		AZO_CORE_API void add(subsystem_desc desc);

		/**
		 * \brief Missing services, cycles, or start failures return false after stopping started subsystems in reverse order.
		 */
		[[nodiscard]] AZO_CORE_API bool start_all();

		AZO_CORE_API void shut_down_all();

		[[nodiscard]] AZO_CORE_API std::size_t registered_count() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t started_count() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API const char * last_error() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::span<const std::size_t> start_order() const AZO_NOEXCEPT;

		/**
		 * \brief Returns the registered count without locking, requiring registration to finish before start_all and subsequent reads.
		 */
		[[nodiscard]] AZO_CORE_API std::size_t count() const AZO_NOEXCEPT;

		/**
		 * \brief Returns an empty view for an unnamed subsystem or an out-of-range index.
		 */
		[[nodiscard]] AZO_CORE_API std::string_view name_at(std::size_t index) const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API bool is_started(std::size_t index) const AZO_NOEXCEPT;

	private:
		// Missing services or cycles set m_error and leave startup unresolved.
		bool resolve(azo::vector<std::size_t> & order);

		azo::vector<subsystem_desc> m_registered;
		azo::vector<std::size_t> m_started;
		const char * m_error = nullptr;
	};
} // namespace azo
