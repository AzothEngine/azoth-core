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
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/memory/arena_block.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/memory_resource.hpp"
#include "azoth/core/stl/scope_exit.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <vector>

namespace azo
{
	class AZO_CORE_API arena final : public memory_resource
	{
	public:
		/**
		 * \brief Reports allocations to profilePool unless it is null. No other live allocator may share the name.
		 */
		AZO_CORE_API explicit arena(std::size_t blockSize = 4096, const char * profilePool = nullptr);

		arena(const arena &)			 = delete;
		arena & operator=(const arena &) = delete;
		arena(arena &&)					 = delete;
		arena & operator=(arena &&)		 = delete;

		AZO_CORE_API ~arena();

		[[nodiscard]] static constexpr std::size_t get_max_size() AZO_NOEXCEPT
		{
			return detail_memory::arena_block::get_max_size();
		}

		[[nodiscard]] void * allocate(std::size_t bytes, std::size_t alignment = alignof(std::max_align_t)) AZO_NOEXCEPT override
		{
			AZO_ENFORCE(std::has_single_bit(alignment), "Arena::allocate alignment must be a power of two", alignment);
			AZO_ENFORCE(bytes <= get_max_size() && alignment <= get_max_size(), "Arena::allocate request too large", bytes, alignment, get_max_size());

			for (; m_currentBlock < m_blocks.size(); ++m_currentBlock)
			{
				if (void * allocation = at(m_blocks, m_currentBlock).try_allocate(bytes, alignment))
				{
					traceAllocation(allocation, bytes);

					return allocation;
				}
			}

			void * const allocation =
				m_blocks.emplace_back((std::max)(m_blockSize, bytes), (std::max)(alignment, alignof(std::max_align_t))).try_allocate(bytes, alignment);
			traceAllocation(allocation, bytes);

			return allocation;
		}

		void deallocate(void * /*pointer*/, std::size_t /*size*/, std::size_t /*alignment*/) AZO_NOEXCEPT override {}

		template <class T>
		[[nodiscard]] T * allocate(std::size_t count = 1)
		{
			static_assert(std::is_object_v<T> && !std::is_const_v<T> && !std::is_volatile_v<T>);
			AZO_ENFORCE(count <= get_max_size() / sizeof(T), "Arena element count too large", count, sizeof(T));

			return static_cast<T *>(allocate(count * sizeof(T), alignof(T)));
		}

		template <class T, class... Args>
		[[nodiscard]] T * make(Args &&... args)
		{
			static_assert(std::is_nothrow_destructible_v<T>);
			if constexpr (!std::is_trivially_destructible_v<T>)
			{
				if (m_destructors.size() == m_destructors.capacity())
				{
					m_destructors.reserve(std::max<std::size_t>(8, m_destructors.capacity() * 2));
				}
			}

			T * object = std::construct_at(allocate<T>(), AZO_FWD(args)...);
			if constexpr (!std::is_trivially_destructible_v<T>)
			{
				auto destroyOnFailure = make_scope_exit(
					[object] AZO_NOEXCEPT
					{
						std::destroy_at(object);
					});

				m_destructors.push_back({
					object,
					[](void * address) AZO_NOEXCEPT
					{
						std::destroy_at(static_cast<T *>(address));
					},
				});

				destroyOnFailure.release();
			}

			return object;
		}

		AZO_CORE_API void reset() AZO_NOEXCEPT;

		AZO_CORE_API void release() AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t get_block_count() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t get_bytes_allocated() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t get_bytes_used() const AZO_NOEXCEPT;

	private:
		struct destructor_entry
		{
			void * object;
			void (*destroy)(void *) AZO_NOEXCEPT;
		};

		void destroyObjects() AZO_NOEXCEPT;

		void traceAllocation([[maybe_unused]] const void * allocation, [[maybe_unused]] std::size_t bytes) const AZO_NOEXCEPT
		{
			if (m_profilePool != nullptr)
			{
				AZO_PROFILE_ALLOC_S(allocation, bytes, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, m_profilePool);
			}
		}

		void discardProfilePool() const AZO_NOEXCEPT;

		std::size_t m_blockSize;
		std::vector<detail_memory::arena_block> m_blocks;
		std::vector<destructor_entry> m_destructors;
		std::size_t m_currentBlock = 0;
		const char * m_profilePool = nullptr;
	};
} // namespace azo
