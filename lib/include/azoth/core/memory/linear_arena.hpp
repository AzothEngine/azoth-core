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
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/memory/arena_block.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/memory_resource.hpp"

#include <cstddef>
#include <memory>
#include <type_traits>

namespace azo
{
	class AZO_CORE_API linear_arena final : public memory_resource
	{
	public:
		linear_arena() = default;

		AZO_CORE_API explicit linear_arena(
			std::size_t capacityBytes, std::size_t baseAlignment = alignof(std::max_align_t), const char * profilePool = nullptr);

		linear_arena(const linear_arena &)			   = delete;
		linear_arena & operator=(const linear_arena &) = delete;
		linear_arena(linear_arena &&)				   = delete;
		linear_arena & operator=(linear_arena &&)	   = delete;

		AZO_CORE_API ~linear_arena();

		[[nodiscard]] void * allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) AZO_NOEXCEPT override
		{
			void * allocation = m_block.try_allocate(size, alignment);
			AZO_ENFORCE(allocation != nullptr, "linear_arena allocation failed", size, alignment, capacity(), used());
			if (m_profilePool != nullptr)
			{
				AZO_PROFILE_ALLOC_S(allocation, size, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, m_profilePool);
			}

			return allocation;
		}

		void deallocate(void * /*pointer*/, std::size_t /*size*/, std::size_t /*alignment*/) AZO_NOEXCEPT override {}

		template <typename T, typename... Args>
		[[nodiscard]] T * make(Args &&... args)
		{
			static_assert(!std::is_array_v<T>, "Use allocate_array for arrays");
			void * memory = allocate(sizeof(T), alignof(T));

			return memory != nullptr ? std::construct_at(static_cast<T *>(memory), AZO_FWD(args)...) : nullptr;
		}

		template <typename T>
		[[nodiscard]] T * allocate_array(std::size_t count)
		{
			const bool validCount = count != 0 && count <= detail_memory::arena_block::get_max_size() / sizeof(T);
			AZO_ENFORCE(validCount, "linear_arena::allocate_array invalid count", count, sizeof(T));
			if (!validCount)
			{
				return nullptr;
			}

			return static_cast<T *>(allocate(count * sizeof(T), alignof(T)));
		}

		AZO_CORE_API void reset() AZO_NOEXCEPT;

		AZO_CORE_API void release() AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t capacity() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t used() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t remaining() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API bool owns(const void * pointer) const AZO_NOEXCEPT;

		AZO_CORE_API void trace_usage(const char * name) const AZO_NOEXCEPT;

	private:
		void discardProfilePool() const AZO_NOEXCEPT;

		detail_memory::arena_block m_block;
		const char * m_profilePool = nullptr;
	};
} // namespace azo
