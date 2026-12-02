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

#include "azoth/base/attr/force_inline.hpp"
#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/has_builtin.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <atomic>

#if defined(_MSC_VER) && !defined(__clang__)
	#if AZOTH_CPU_X64
extern "C" void _mm_pause(void);
		#pragma intrinsic(_mm_pause)
	#elif AZOTH_CPU_ARM
extern "C" void __isb(unsigned int);
		#pragma intrinsic(__isb)
	#endif
#endif

namespace azo
{
	// ISB stalls ARM cores briefly where YIELD may be a NOP. It also stops the compiler coalescing the spin.
	AZO_FORCE_INLINE void cpu_spin_hint() AZO_NOEXCEPT
	{
#if AZOTH_CPU_X64
	#if defined(_MSC_VER) && !defined(__clang__)
		_mm_pause();
	#else
		__builtin_ia32_pause();
	#endif
#elif AZOTH_CPU_ARM
	#if defined(_MSC_VER) && !defined(__clang__)
		__isb(0xF);
	#elif AZOTH_HAS_BUILTIN(__builtin_arm_isb)
		std::atomic_signal_fence(std::memory_order_seq_cst);
		__builtin_arm_isb(0xf);
		std::atomic_signal_fence(std::memory_order_seq_cst);
	#else
		__asm__ __volatile__("isb" ::: "memory");
	#endif
#endif
	}

	/**
	 * \brief Non-recursive Lockable spin lock.
	 */
	class spin_lock
	{
	public:
		void lock() AZO_NOEXCEPT
		{
			while (m_locked.exchange(true, std::memory_order_acquire))
			{
				while (m_locked.load(std::memory_order_relaxed))
				{
					cpu_spin_hint();
				}
			}
		}

		[[nodiscard]] bool try_lock() AZO_NOEXCEPT
		{
			return !m_locked.load(std::memory_order_relaxed) && !m_locked.exchange(true, std::memory_order_acquire);
		}

		void unlock() AZO_NOEXCEPT
		{
			m_locked.store(false, std::memory_order_release);
		}

	private:
		std::atomic<bool> m_locked{ false };
	};
} // namespace azo
