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
#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/vector.hpp"

#if AZOTH_OS_APPLE
	#include <fcntl.h>
	#include <gtest/gtest.h>
	#include <sys/param.h>

	#include <algorithm>
	#include <atomic>
	#include <cerrno>
	#include <cstdarg>
	#include <filesystem>
	#include <mutex>
	#include <string>
	#include <string_view>
	#include <system_error>
	#include <utility>

namespace azo::test::sync_order
{
	struct recorder
	{
		std::atomic<bool> Recording{ false };
		std::mutex Lock;
		azo::vector<std::string> Events;
		std::string FailSyncUnder;
		std::string FailFullSyncUnder;
		int FullSyncError = ENOTSUP;
	};

	inline recorder & state()
	{
		static recorder s_State;

		return s_State;
	}

	inline void start()
	{
		const std::scoped_lock lock(state().Lock);
		state().Events.clear();
		state().Recording.store(true);
	}

	inline azo::vector<std::string> stop()
	{
		state().Recording.store(false);
		const std::scoped_lock lock(state().Lock);

		return std::exchange(state().Events, {});
	}

	// F_GETPATH reports real paths. Renames must be recorded with real paths too.
	inline std::string real_path(const std::filesystem::path & path)
	{
		std::error_code error;
		const std::filesystem::path folder = std::filesystem::canonical(path.parent_path().empty() ? "." : path.parent_path(), error);

		return error ? path.string() : (folder / path.filename()).string();
	}

	// The next sync under folder fails with EIO. Its fsync fallback fails too.
	inline void fail_next_sync_under(const std::filesystem::path & folder)
	{
		const std::scoped_lock lock(state().Lock);
		state().FailSyncUnder = std::filesystem::canonical(folder).string() + "/";
	}

	// The next F_FULLFSYNC under folder fails with error. fsync still works.
	inline void fail_next_full_sync_under(const std::filesystem::path & folder, int error = ENOTSUP)
	{
		const std::scoped_lock lock(state().Lock);
		state().FailFullSyncUnder = std::filesystem::canonical(folder).string() + "/";
		state().FullSyncError	  = error;
	}

	[[nodiscard]] inline bool sync_failure_pending()
	{
		const std::scoped_lock lock(state().Lock);

		return !state().FailSyncUnder.empty() || !state().FailFullSyncUnder.empty();
	}

	[[nodiscard]] inline bool fd_under(int fd, const std::string & folder)
	{
		azo::array<char, MAXPATHLEN> path{};

		return !folder.empty() && fcntl(fd, F_GETPATH, path.data()) == 0 && std::string(path.data()).starts_with(folder);
	}

	[[nodiscard]] inline bool take_sync_failure(int fd)
	{
		const std::scoped_lock lock(state().Lock);

		if (!fd_under(fd, state().FailSyncUnder))
		{
			return false;
		}

		state().FailSyncUnder.clear();

		return true;
	}

	// Returns the errno for this F_FULLFSYNC or zero. A whole-sync failure returns ENOTSUP and stays armed for fsync.
	[[nodiscard]] inline int take_full_sync_failure(int fd)
	{
		const std::scoped_lock lock(state().Lock);

		if (fd_under(fd, state().FailFullSyncUnder))
		{
			state().FailFullSyncUnder.clear();

			return std::exchange(state().FullSyncError, ENOTSUP);
		}

		return fd_under(fd, state().FailSyncUnder) ? ENOTSUP : 0;
	}

	// The type of the third fcntl argument depends on the command.
	inline int forward_fcntl(int (*real)(int, int, ...), int fd, int cmd, std::va_list arguments)
	{
		switch (cmd)
		{
		case F_GETFD:
		case F_GETFL:
		case F_GETOWN:
		case F_FULLFSYNC:
		case F_BARRIERFSYNC:
		case F_GETNOSIGPIPE:  return real(fd, cmd);
		case F_DUPFD:
		case F_DUPFD_CLOEXEC:
		case F_SETFD:
		case F_SETFL:
		case F_SETOWN:
		case F_NOCACHE:
		case F_RDAHEAD:
		case F_SETNOSIGPIPE:  return real(fd, cmd, va_arg(arguments, int));
		default:			  return real(fd, cmd, va_arg(arguments, void *));
		}
	}

	inline void note(std::string_view kind, int fd)
	{
		azo::array<char, MAXPATHLEN> path{};
		if (state().Recording.load() && fcntl(fd, F_GETPATH, path.data()) == 0)
		{
			const std::scoped_lock lock(state().Lock);
			state().Events.push_back(std::string(kind) + " " + path.data());
		}
	}

	inline void note_sync(int fd)
	{
		note("fsync", fd);
	}

	inline void note_full_sync(int fd)
	{
		note("fullfsync", fd);
	}

	inline void note_rename(const char * from, const char * to)
	{
		if (state().Recording.load())
		{
			std::string event = "rename " + real_path(from) + " " + real_path(to);
			const std::scoped_lock lock(state().Lock);
			state().Events.push_back(std::move(event));
		}
	}

	inline std::string listing(const azo::vector<std::string> & events)
	{
		std::string all;
		for (const std::string & event : events)
		{
			all += event + "\n";
		}

		return all;
	}

	inline azo::vector<std::string>::const_iterator rename_onto(const azo::vector<std::string> & events, const std::string & target)
	{
		return std::ranges::find_if(events,
			[&target](const std::string & event)
			{
				return event.starts_with("rename ") && event.ends_with(" " + target);
			});
	}

	// Checks a crash-safe publish: F_FULLFSYNC the temporary then rename it then F_FULLFSYNC the folder.
	inline testing::AssertionResult synced_then_renamed(const azo::vector<std::string> & events, const std::filesystem::path & target)
	{
		const std::string to	 = real_path(target);
		const std::string folder = std::filesystem::path(to).parent_path().string();
		const auto renamed		 = rename_onto(events, to);
		if (renamed == events.end())
		{
			return testing::AssertionFailure() << "nothing was renamed onto " << to << " in\n" << listing(events);
		}

		const std::string from = renamed->substr(7, renamed->size() - 8 - to.size());
		if (std::find(events.begin(), renamed, "fullfsync " + from) == renamed)
		{
			return testing::AssertionFailure() << from << " was not synced before it was renamed onto " << to << " in\n" << listing(events);
		}

		if (std::find(renamed, events.end(), "fullfsync " + folder) == events.end())
		{
			return testing::AssertionFailure() << "the folder was not synced after the rename onto " << to << " in\n" << listing(events);
		}

		return testing::AssertionSuccess();
	}

	// Checks that the rename onto target is durable before the next rename.
	inline testing::AssertionResult renamed_then_synced_first(const azo::vector<std::string> & events, const std::filesystem::path & target)
	{
		const std::string to	 = real_path(target);
		const std::string folder = std::filesystem::path(to).parent_path().string();
		const auto renamed		 = rename_onto(events, to);
		if (renamed == events.end())
		{
			return testing::AssertionFailure() << "nothing was renamed onto " << to << " in\n" << listing(events);
		}

		const auto next = std::find_if(std::next(renamed),
			events.end(),
			[](const std::string & event)
			{
				return event.starts_with("rename ");
			});
		if (std::find(renamed, next, "fullfsync " + folder) == next)
		{
			return testing::AssertionFailure() << "the folder was not synced between the rename onto " << to << " and the next rename in\n" << listing(events);
		}

		return testing::AssertionSuccess();
	}
} // namespace azo::test::sync_order
#endif
