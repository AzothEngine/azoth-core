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

#include "azoth/core/platform/sync_to_storage.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/profiling.hpp"

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"
#else
	#include <fcntl.h>
	#include <unistd.h>

	#include <cerrno>
#endif

#include <cstdint>
#include <system_error>

namespace azo
{
	std::error_code sync_to_storage(std::intptr_t native) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("platform::sync_to_storage");
#if AZOTH_OS_WINDOWS
		if (::FlushFileBuffers(reinterpret_cast<HANDLE>(native)) == 0)
		{
			return { static_cast<int>(::GetLastError()), std::system_category() };
		}

		return {};
#else
		const int fd = static_cast<int>(native);
	#if AZOTH_OS_APPLE
		// F_FULLFSYNC also asks the drive to flush its cache to permanent storage.
		// https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/fcntl.2.html
		int full = 0;
		do
		{
			full = fcntl(fd, F_FULLFSYNC);
		} while (full == -1 && errno == EINTR);

		if (full != -1)
		{
			return {};
		}

		if (errno != ENOTSUP && errno != ENOTTY && errno != EINVAL)
		{
			return { errno, std::generic_category() };
		}
	#endif

		int synced = 0;
		do
		{
			synced = fsync(fd);
		} while (synced != 0 && errno == EINTR);

		if (synced != 0)
		{
			return { errno, std::generic_category() };
		}

		return {};
#endif
	}
} // namespace azo
