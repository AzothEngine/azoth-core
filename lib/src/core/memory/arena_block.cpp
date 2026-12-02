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

#include "azoth/core/memory/arena_block.hpp"

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/profiling.hpp"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <new>
#include <utility>

namespace azo::detail_memory
{
	arena_block::arena_block(std::size_t capacity, std::size_t alignment) : m_capacity(capacity), m_alignment(alignment)
	{
		AZO_ENFORCE(capacity != 0 && capacity <= get_max_size(), "Arena block invalid capacity", capacity);
		AZO_ENFORCE(std::has_single_bit(alignment) && alignment >= alignof(void *) && alignment <= get_max_size(), "Arena block invalid alignment", alignment);
		m_bytes = static_cast<std::byte *>(operator new(capacity, std::align_val_t{ alignment }, std::nothrow));
		AZO_ENFORCE(m_bytes != nullptr, "Arena block allocation failed", capacity, alignment);
		AZO_PROFILE_ALLOC_S(m_bytes, m_capacity, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, "Arena");
	}

	arena_block::arena_block(arena_block && other) AZO_NOEXCEPT : m_bytes(std::exchange(other.m_bytes, nullptr)),
																  m_capacity(std::exchange(other.m_capacity, 0)),
																  m_alignment(std::exchange(other.m_alignment, alignof(std::max_align_t))),
																  m_used(std::exchange(other.m_used, 0))
	{
	}

	arena_block & arena_block::operator=(arena_block && other) AZO_NOEXCEPT
	{
		if (this != &other)
		{
			release();
			m_bytes		= std::exchange(other.m_bytes, nullptr);
			m_capacity	= std::exchange(other.m_capacity, 0);
			m_alignment = std::exchange(other.m_alignment, alignof(std::max_align_t));
			m_used		= std::exchange(other.m_used, 0);
		}

		return *this;
	}

	arena_block::~arena_block()
	{
		release();
	}

	void arena_block::reset() AZO_NOEXCEPT
	{
		m_used = 0;
	}

	void arena_block::release() AZO_NOEXCEPT
	{
		if (m_bytes != nullptr)
		{
			AZO_PROFILE_FREE_S(m_bytes, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, "Arena");
			operator delete(m_bytes, std::align_val_t{ m_alignment });
		}

		m_bytes		= nullptr;
		m_capacity	= 0;
		m_used		= 0;
		m_alignment = alignof(std::max_align_t);
	}

	std::size_t arena_block::get_capacity() const AZO_NOEXCEPT
	{
		return m_capacity;
	}

	std::size_t arena_block::get_used() const AZO_NOEXCEPT
	{
		return m_used;
	}

	std::size_t arena_block::get_remaining() const AZO_NOEXCEPT
	{
		return m_capacity - m_used;
	}

	bool arena_block::owns(const void * pointer) const AZO_NOEXCEPT
	{
		if (m_bytes == nullptr || pointer == nullptr)
		{
			return false;
		}

		const auto base	   = std::bit_cast<std::uintptr_t>(m_bytes);
		const auto address = std::bit_cast<std::uintptr_t>(pointer);

		return address >= base && address - base < m_capacity;
	}
} // namespace azo::detail_memory
