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

#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <memory>
#include <span>

namespace azo::detail_memory
{
	class arena_block
	{
	public:
		arena_block() = default;

		AZO_CORE_API arena_block(std::size_t capacity, std::size_t alignment);

		arena_block(const arena_block &)			 = delete;
		arena_block & operator=(const arena_block &) = delete;

		AZO_CORE_API arena_block(arena_block && other) AZO_NOEXCEPT;

		AZO_CORE_API arena_block & operator=(arena_block && other) AZO_NOEXCEPT;

		AZO_CORE_API ~arena_block();

		[[nodiscard]] static constexpr std::size_t get_max_size() AZO_NOEXCEPT
		{
			return static_cast<std::size_t>((std::numeric_limits<std::ptrdiff_t>::max)());
		}

		[[nodiscard]] void * try_allocate(std::size_t bytes, std::size_t alignment) AZO_NOEXCEPT
		{
			if (m_bytes == nullptr || !std::has_single_bit(alignment) || alignment > m_alignment)
			{
				return nullptr;
			}

			bytes = (std::max)(bytes, std::size_t{ 1 });
			std::span const block{ m_bytes, m_capacity };
			void * cursor		  = block.subspan(m_used).data();
			std::size_t available = m_capacity - m_used;
			if (std::align(alignment, bytes, cursor, available) == nullptr)
			{
				return nullptr;
			}

			m_used = m_capacity - available + bytes;

			return cursor;
		}

		AZO_CORE_API void reset() AZO_NOEXCEPT;

		AZO_CORE_API void release() AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t get_capacity() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t get_used() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API std::size_t get_remaining() const AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API bool owns(const void * pointer) const AZO_NOEXCEPT;

	private:
		std::byte * m_bytes		= nullptr;
		std::size_t m_capacity	= 0;
		std::size_t m_alignment = alignof(std::max_align_t);
		std::size_t m_used		= 0;
	};
} // namespace azo::detail_memory
