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

#include "log.h"

#include "../apple_signpost_test_support.hpp"

using os_signpost_id_t = azo::test::apple_signpost::signpost_id; // NOLINT(readability-identifier-naming): the SDK type name

#define OS_SIGNPOST_ID_NULL		 ::azo::test::apple_signpost::NullId
#define OS_SIGNPOST_ID_INVALID	 ::azo::test::apple_signpost::InvalidId
#define OS_SIGNPOST_ID_EXCLUSIVE ::azo::test::apple_signpost::ExclusiveId

inline os_signpost_id_t os_signpost_id_generate(os_log_t /*unused*/) AZO_NOEXCEPT
{
	return azo::test::apple_signpost::next_id()++;
}

inline bool os_signpost_enabled(os_log_t /*unused*/) AZO_NOEXCEPT
{
	return azo::test::apple_signpost::enabled_flag();
}

template <class... Args>
inline void os_signpost_interval_begin(os_log_t log, os_signpost_id_t id, const char * name, const char * format, Args... args) AZO_NOEXCEPT
{
	if (!azo::test::apple_signpost::emits(id))
	{
		return;
	}

	azo::test::apple_signpost::Nothrow(
		[&]
		{
			azo::test::apple_signpost::add_formatted_record(azo::test::apple_signpost::record_kind::eIntervalBegin, log, id, name, format, args...);
		});
}

template <class... Args>
inline void os_signpost_interval_end(os_log_t log, os_signpost_id_t id, const char * name, const char * format, Args... args) AZO_NOEXCEPT
{
	if (!azo::test::apple_signpost::emits(id))
	{
		return;
	}

	azo::test::apple_signpost::Nothrow(
		[&]
		{
			azo::test::apple_signpost::add_formatted_record(azo::test::apple_signpost::record_kind::eIntervalEnd, log, id, name, format, args...);
		});
}

inline void os_signpost_event_emit(os_log_t log, os_signpost_id_t id, const char * name) AZO_NOEXCEPT
{
	if (!azo::test::apple_signpost::emits(id))
	{
		return;
	}

	azo::test::apple_signpost::Nothrow(
		[&]
		{
			azo::test::apple_signpost::add_record(azo::test::apple_signpost::record_kind::eEvent, log, id, name);
		});
}

template <class... Args>
inline void os_signpost_event_emit(os_log_t log, os_signpost_id_t id, const char * name, const char * format, Args... args) AZO_NOEXCEPT
{
	if (!azo::test::apple_signpost::emits(id))
	{
		return;
	}

	azo::test::apple_signpost::Nothrow(
		[&]
		{
			azo::test::apple_signpost::add_formatted_record(azo::test::apple_signpost::record_kind::eEvent, log, id, name, format, args...);
		});
}
