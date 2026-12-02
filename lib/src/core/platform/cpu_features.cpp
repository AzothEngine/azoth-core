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

#include "azoth/core/platform/cpu_features.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/profiling.hpp"

#include <cerrno>

#if AZOTH_CPU_X64
	#include "cpu_features_x86.hpp"

	#include <cstdint>

	#if defined(_MSC_VER) && !defined(__clang__)
		#include <intrin.h>
	#else
		#include <immintrin.h>
	#endif
#elif AZOTH_CPU_ARM
	#include "cpu_features_arm.hpp"

	#include <cstdint>

	#if AZOTH_OS_APPLE
		#include "azoth/core/stl/array.hpp"

		#include <sys/sysctl.h>

		#include <cstddef>
		#include <span>
	#elif AZOTH_OS_LINUX
		#include <sys/auxv.h>
	#elif AZOTH_OS_FREEBSD
		#include <sys/auxv.h>
		#include <sys/elf_common.h>
	#elif AZOTH_OS_WINDOWS
		#include "azoth/core/platform/win32/windows.hpp"
	#endif
#endif

namespace azo
{
	namespace
	{
#if AZOTH_CPU_X64
		std::uint64_t read_xcr0() AZO_NOEXCEPT
		{
			return _xgetbv(0);
		}

		cpu_feature detect() AZO_NOEXCEPT
		{
			// Checked here so get() without init() is covered.
			detail_platform::require_x86_baseline(detail_platform::read_cpuid, read_xcr0);

			return detail_platform::decode_x86_features(detail_platform::read_cpuid, read_xcr0, AZOTH_OS_APPLE != 0);
		}

#elif AZOTH_CPU_ARM && AZOTH_OS_APPLE
		cpu_feature detect() AZO_NOEXCEPT
		{
			azo::array<std::uint8_t, 32> caps{};
			std::size_t size = caps.size();
			if (sysctlbyname("hw.optional.arm.caps", caps.data(), &size, nullptr, 0) != 0 || size > caps.size())
			{
				size = 0;
			}

			cpu_feature out = detail_platform::decode_apple_caps(std::span<std::uint8_t const>(caps.data(), size), detail_platform::apple_cap_sysctl);

			int amxVersion = 0;
			if (detail_platform::apple_sysctl_int("hw.optional.amx_version", amxVersion) && amxVersion >= 0)
			{
				if (amxVersion > 0)
				{
					out |= cpu_feature::eAppleAMX;
				}
			}

	#if AZOTH_OS_MAC
			else if (detail_platform::probe_apple_amx())
			{
				out |= cpu_feature::eAppleAMX;
			}
	#endif

			return out;
		}

#elif AZOTH_CPU_ARM && (AZOTH_OS_LINUX || AZOTH_OS_FREEBSD)
		std::uint64_t read_auxv(int const key) AZO_NOEXCEPT
		{
	#if AZOTH_OS_FREEBSD
			unsigned long value = 0;
			if (elf_aux_info(key, &value, static_cast<int>(sizeof(value))) != 0)
			{
				return 0;
			}

			return value;
	#else
			return getauxval(static_cast<unsigned long>(key));
	#endif
		}

		cpu_feature detect() AZO_NOEXCEPT
		{
			std::uint64_t const hwcap = read_auxv(AT_HWCAP);
			std::uint64_t hwcap2	  = 0;

	#ifdef AT_HWCAP2
			hwcap2 = read_auxv(AT_HWCAP2);
	#endif

			return detail_platform::decode_arm64_hwcap(hwcap, hwcap2);
		}

#elif AZOTH_CPU_ARM && AZOTH_OS_WINDOWS
		cpu_feature detect() AZO_NOEXCEPT
		{
			return detail_platform::decode_windows_arm64(
				[](std::uint32_t const id) AZO_NOEXCEPT
				{
					return IsProcessorFeaturePresent(id) != 0;
				});
		}
#endif

		cpu_feature detect_keeping_errno() AZO_NOEXCEPT
		{
			int const savedErrno = errno;
			cpu_feature out{};
			{
				AZO_PROFILE_ZONE("platform::detect_cpu_features");
				out = detect();
			}

			errno = savedErrno;

			return out;
		}
	} // namespace

	cpu_features::cpu_features() AZO_NOEXCEPT : m_flags(detect_keeping_errno()) {}

	cpu_features const & cpu_features::get() AZO_NOEXCEPT
	{
		static cpu_features const instance;

		return instance;
	}

	void cpu_features::init() AZO_NOEXCEPT
	{
		AZO_DISCARD(get());
	}
} // namespace azo
