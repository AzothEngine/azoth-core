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

#include "azoth/core/platform/secure_random.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/profiling.hpp"

#include <algorithm>
#include <cstddef>
#include <span>

#if AZOTH_OS_WINDOWS
#ifndef WIN32_LEAN_AND_MEAN
		#define WIN32_LEAN_AND_MEAN
	#endif
	#ifndef NOMINMAX
		#define NOMINMAX
	#endif
// clang-format off
	#include "azoth/core/platform/win32/windows.hpp" // bcrypt.h relies on its types
	#include <bcrypt.h>
	// clang-format on
#elif AZOTH_OS_APPLE
	#include <sys/random.h>
#else
	#include <unistd.h>
#endif

namespace azo
{
	bool secure_random(std::span<std::byte> out) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("platform::secure_random");
		AZO_PROFILE_ZONE_VALUE(out.size());
#if AZOTH_OS_WINDOWS
		while (!out.empty())
		{
			const auto chunk = static_cast<ULONG>(std::min<std::size_t>(out.size(), 1U << 20U));
			if (!BCRYPT_SUCCESS(BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(out.data()), chunk, BCRYPT_USE_SYSTEM_PREFERRED_RNG)))
			{
				return false;
			}

			out = out.subspan(chunk);
		}

		return true;
#else
		// POSIX guarantees that the getentropy request limit is at least 256 bytes.
		// https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/limits.h.html#tag_14_26_03_07
		constexpr std::size_t maxChunk = 256;
		while (!out.empty())
		{
			const std::size_t chunk = std::min(out.size(), maxChunk);
			if (getentropy(out.data(), chunk) != 0)
			{
				return false;
			}

			out = out.subspan(chunk);
		}

		return true;
#endif
	}
} // namespace azo
