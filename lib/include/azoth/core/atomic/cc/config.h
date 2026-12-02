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

#if !defined(__cplusplus) && (!defined(__STDC_VERSION__) || __STDC_VERSION__ < 201710L)
	#error Azoth atomic C headers require C17 or later
#endif

#include "azoth/base/cc/config/std.h"

#ifdef __cplusplus
	#include <climits>
	#include <cstdint>
#else
	#include <limits.h>
	#include <stdint.h>
#endif

#if CHAR_BIT != 8 || UINT8_MAX != 255 || UINT16_MAX != 65535 || UINT32_MAX != 4294967295U || UINT64_MAX != 18446744073709551615ULL
	#error Azoth atomic storage requires exact 8, 16, 32, and 64 bit unsigned types
#endif

#if !defined(__cplusplus) && !AZOTH_CC_HAS_TYPEOF
	#error Azoth atomic storage selection requires typeof from C23 or the __typeof__ extension
#endif
