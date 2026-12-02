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

#include "azoth/core/stl/memory_resource.hpp"

#include "azoth/base/pp/noexcept.hpp"

#include <cstddef>
#include <limits>
#include <type_traits>

namespace azo
{
	/**
	 * \brief Stateless byte allocator over global operator new and delete. All instances compare equal.
	 */
	struct heap_allocator
	{
		// Each block is its own operator new allocation and never shares storage with its owner.
		static constexpr bool SeparateStorage = true;

		// NOLINTNEXTLINE(readability-convert-member-functions-to-static)
		[[nodiscard]] void * allocate(std::size_t size, std::size_t alignment) const AZO_NOEXCEPT
		{
			return heap_allocate(size, alignment);
		}

		// NOLINTNEXTLINE(readability-convert-member-functions-to-static)
		void deallocate(void * pointer, std::size_t size, std::size_t alignment) const AZO_NOEXCEPT
		{
			heap_deallocate(pointer, size, alignment);
		}

		// NOLINTNEXTLINE(readability-convert-member-functions-to-static)
		[[nodiscard]] std::size_t preferred_size(std::size_t size, std::size_t alignment) const AZO_NOEXCEPT
		{
			return heap_preferred_size(size, alignment);
		}

		[[nodiscard]] friend constexpr bool operator==(const heap_allocator &, const heap_allocator &) AZO_NOEXCEPT = default;
	};

	template <class T>
	class std_allocator
	{
	public:
		using value_type	  = T;
		using is_always_equal = std::true_type;

		std_allocator() AZO_NOEXCEPT = default;

		template <class U>
		std_allocator(const std_allocator<U> &) AZO_NOEXCEPT
		{
		}

		[[nodiscard]] T * allocate(std::size_t count) const AZO_NOEXCEPT
		{
			AZO_ENFORCE(count <= (std::numeric_limits<std::size_t>::max)() / sizeof(T), "allocator size overflow", count);

			return static_cast<T *>(heap_allocator{}.allocate(count * sizeof(T), alignof(T)));
		}

		void deallocate(T * pointer, std::size_t count) const AZO_NOEXCEPT
		{
			heap_allocator{}.deallocate(pointer, count * sizeof(T), alignof(T));
		}

		template <class U>
		[[nodiscard]] friend constexpr bool operator==(const std_allocator &, const std_allocator<U> &) AZO_NOEXCEPT
		{
			return true;
		}
	};
} // namespace azo
