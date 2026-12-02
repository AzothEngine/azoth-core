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

#include "azoth/base/config/platform.hpp"

#if AZOTH_OS_APPLE
	#include "sync_order.hpp"

	#include <dlfcn.h>
	#include <fcntl.h>
	#include <stdio.h>
	#include <unistd.h>

	#include <bit>
	#include <cerrno>
	#include <cstdarg>

// A statically linked test binds the library's calls to these recorders.
extern "C" int fsync(int fd)
{
	using sync_fn		   = int (*)(int);
	static const auto real = std::bit_cast<sync_fn>(dlsym(RTLD_NEXT, "fsync"));

	if (azo::test::sync_order::take_sync_failure(fd))
	{
		errno = EIO;
		return -1;
	}

	azo::test::sync_order::note_sync(fd);

	return real(fd);
}

// Other commands pass straight through. sync_order calls F_GETPATH while holding its lock.
extern "C" int fcntl(int fd, int cmd, ...)
{
	using fcntl_fn		   = int (*)(int, int, ...);
	static const auto real = std::bit_cast<fcntl_fn>(dlsym(RTLD_NEXT, "fcntl"));
	if (cmd != F_FULLFSYNC)
	{
		va_list arguments;
		va_start(arguments, cmd);
		const int answer = azo::test::sync_order::forward_fcntl(real, fd, cmd, arguments);
		va_end(arguments);

		return answer;
	}

	if (const int error = azo::test::sync_order::take_full_sync_failure(fd); error != 0)
	{
		errno = error;
		return -1;
	}

	const int synced = real(fd, cmd);
	if (synced != -1)
	{
		azo::test::sync_order::note_full_sync(fd);
	}

	return synced;
}

extern "C" int rename(const char * from, const char * to)
{
	using rename_fn		   = int (*)(const char *, const char *);
	static const auto real = std::bit_cast<rename_fn>(dlsym(RTLD_NEXT, "rename"));
	azo::test::sync_order::note_rename(from, to);

	return real(from, to);
}

extern "C" int renamex_np(const char * from, const char * to, unsigned int flags)
{
	using rename_fn		   = int (*)(const char *, const char *, unsigned int);
	static const auto real = std::bit_cast<rename_fn>(dlsym(RTLD_NEXT, "renamex_np"));
	azo::test::sync_order::note_rename(from, to);

	return real(from, to, flags);
}
#endif
