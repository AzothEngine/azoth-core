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

#include "azoth/base/attr/ide/rs_guard.hpp"
#include "azoth/base/config/sanitizers.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <cstddef>

#if AZOTH_TSAN_ENABLED
	#include <sanitizer/tsan_interface.h>

extern "C"
{
	void __tsan_ignore_thread_begin(void);
	void __tsan_ignore_thread_end(void);
}
#endif

#if AZOTH_ASAN_ENABLED
	#include <sanitizer/asan_interface.h>
#endif

namespace azo::sanitizer
{
	/**
	 * \brief TSan release edge. Publishes earlier work to happens_after on the same address.
	 */
	inline void happens_before([[maybe_unused]] void * addr)
	{
#if AZOTH_TSAN_ENABLED
		__tsan_release(addr);
#endif
	}

	/**
	 * \brief TSan acquire edge. Observes work published by happens_before on the same address.
	 */
	inline void happens_after([[maybe_unused]] void * addr)
	{
#if AZOTH_TSAN_ENABLED
		__tsan_acquire(addr);
#endif
	}

	inline void acquire([[maybe_unused]] void * addr)
	{
#if AZOTH_TSAN_ENABLED
		__tsan_acquire(addr);
#endif
	}

	inline void release([[maybe_unused]] void * addr)
	{
#if AZOTH_TSAN_ENABLED
		__tsan_release(addr);
#endif
	}

	inline void poison_memory([[maybe_unused]] const void * addr, [[maybe_unused]] std::size_t size)
	{
#if AZOTH_ASAN_ENABLED
		__asan_poison_memory_region(addr, size);
#endif
	}

	inline void unpoison_memory([[maybe_unused]] const void * addr, [[maybe_unused]] std::size_t size)
	{
#if AZOTH_ASAN_ENABLED
		__asan_unpoison_memory_region(addr, size);
#endif
	}

	/**
	 * \brief Suppresses this thread's TSan reports while in scope. Annotate real synchronization instead.
	 */
	class AZO_IDE_ATTR_GUARD scoped_ignore_thread
	{
	public:
		scoped_ignore_thread() AZO_NOEXCEPT
		{
#if AZOTH_TSAN_ENABLED
			__tsan_ignore_thread_begin();
#endif
		}

		~scoped_ignore_thread()
		{
#if AZOTH_TSAN_ENABLED
			__tsan_ignore_thread_end();
#endif
		}

		scoped_ignore_thread(const scoped_ignore_thread &)			   = delete;
		scoped_ignore_thread & operator=(const scoped_ignore_thread &) = delete;
		scoped_ignore_thread(scoped_ignore_thread &&)				   = delete;
		scoped_ignore_thread & operator=(scoped_ignore_thread &&)	   = delete;
	};
} // namespace azo::sanitizer
