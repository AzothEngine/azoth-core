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
#include "azoth/core/stl/memory_resource.hpp"

#include <concepts>
#include <cstddef>
#include <type_traits>

namespace azo
{
	// Out of line so all modules share one heap resource and default allocators compare equal.
	[[nodiscard]] AZO_CORE_API memory_resource * get_heap_resource() AZO_NOEXCEPT;

	/**
	 * \brief Byte allocator over a memory_resource. Calls a final concrete resource directly.
	 */
	template <class Resource = memory_resource>
	requires std::same_as<Resource, memory_resource> || (std::derived_from<Resource, memory_resource> && std::is_final_v<Resource>)
	class resource_allocator
	{
	public:
		static constexpr bool SeparateStorage = requires { requires Resource::SeparateStorage; };

		resource_allocator() AZO_NOEXCEPT
		requires std::same_as<Resource, memory_resource>
			: m_resource(get_heap_resource())
		{
		}

		// NOLINTNEXTLINE(*-explicit-conversions, *-explicit-constructor)
		resource_allocator(Resource & resource) AZO_NOEXCEPT : m_resource(&resource) {}

		[[nodiscard]] void * allocate(std::size_t size, std::size_t alignment) const AZO_NOEXCEPT
		{
			return m_resource->allocate(size, alignment);
		}

		void deallocate(void * pointer, std::size_t size, std::size_t alignment) const AZO_NOEXCEPT
		{
			m_resource->deallocate(pointer, size, alignment);
		}

		[[nodiscard]] std::size_t preferred_size(std::size_t size, std::size_t alignment) const AZO_NOEXCEPT
		{
			return m_resource->preferred_size(size, alignment);
		}

		[[nodiscard]] friend bool operator==(const resource_allocator &, const resource_allocator &) AZO_NOEXCEPT = default;

	private:
		Resource * m_resource;
	};
} // namespace azo
