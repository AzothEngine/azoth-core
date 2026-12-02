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
#include "azoth/base/config/sanitizers.hpp"
#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/stl/bits.hpp"

#include <bit>
#include <cstddef>
#include <new>

#if AZOTH_OS_APPLE
	#include <malloc/malloc.h>
#endif

namespace azo
{
	/**
	 * \brief Runtime memory source for containers. Equality is object identity.
	 */
	class AZO_CORE_API memory_resource
	{
	public:
		[[nodiscard]] virtual void * allocate(std::size_t size, std::size_t alignment) AZO_NOEXCEPT	  = 0;
		virtual void deallocate(void * pointer, std::size_t size, std::size_t alignment) AZO_NOEXCEPT = 0;

		/**
		 * \brief Block size a request would get. Growing containers use the slack.
		 */
		[[nodiscard]] virtual std::size_t preferred_size(std::size_t size, std::size_t /*alignment*/) const AZO_NOEXCEPT
		{
			return size;
		}

	protected:
		memory_resource()									 = default;
		memory_resource(const memory_resource &)			 = default;
		memory_resource(memory_resource &&)					 = default;
		memory_resource & operator=(const memory_resource &) = default;
		memory_resource & operator=(memory_resource &&)		 = default;
		~memory_resource()									 = default;
	};

	[[nodiscard]] inline void * heap_allocate(std::size_t size, std::size_t alignment) AZO_NOEXCEPT
	{
		AZO_ENFORCE(std::has_single_bit(alignment), "heap_allocate alignment must be a power of two", alignment);
#if AZOTH_COMPILER_EXCEPTIONS

		// The nothrow overloads add a call around these. A failure here terminates through noexcept.
		return alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__ ? operator new(size, std::align_val_t{ alignment }) : operator new(size);

#else

		void * allocation = alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__ ? ::operator new(size, std::align_val_t{ alignment }, std::nothrow)
																		 : ::operator new(size, std::nothrow);
		AZO_ENFORCE(allocation != nullptr, "heap_allocate failed", size, alignment);

		return allocation;

#endif
	}

	[[nodiscard]] inline std::size_t heap_preferred_size(std::size_t size, std::size_t alignment) AZO_NOEXCEPT
	{
// Sanitizers replace malloc so libmalloc's size classes no longer apply.
#if AZOTH_OS_APPLE && !AZOTH_ASAN_ENABLED && !AZOTH_TSAN_ENABLED
		// Unaligned operator new is malloc here so malloc_good_size reports its size classes.
		if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
		{
			return size;
		}

		// Every reallocation asks so classes up to 32 KiB are computed without calling malloc.
		if (size <= 128)
		{
			return align_up(size, 16);
		}

		if (size <= 32768)
		{
			const std::size_t step = std::bit_floor(size - 1) / 4;
			return align_up(size, step);
		}

		return malloc_good_size(size);

#else

		AZO_DISCARD(alignment);
		return size;

#endif
	}

	inline void heap_deallocate(void * pointer, std::size_t size, std::size_t alignment) AZO_NOEXCEPT
	{
		if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
		{
			operator delete(pointer, size, std::align_val_t{ alignment });
		}
		else
		{
			operator delete(pointer, size);
		}
	}

	class AZO_CORE_API heap_resource final : public memory_resource
	{
	public:
		static constexpr bool SeparateStorage = true;

		[[nodiscard]] void * allocate(std::size_t size, std::size_t alignment) AZO_NOEXCEPT override
		{
			return heap_allocate(size, alignment);
		}

		void deallocate(void * pointer, std::size_t size, std::size_t alignment) AZO_NOEXCEPT override
		{
			heap_deallocate(pointer, size, alignment);
		}

		[[nodiscard]] std::size_t preferred_size(std::size_t size, std::size_t alignment) const AZO_NOEXCEPT override
		{
			return heap_preferred_size(size, alignment);
		}
	};
} // namespace azo
