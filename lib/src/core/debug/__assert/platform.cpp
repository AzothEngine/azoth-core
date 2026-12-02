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

// Copyright (c) 2021-2025 Jeremy Rifkin under the MIT license
// https://github.com/jeremy-rifkin/libassert

#include "platform.hpp"

#include "common.hpp"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <system_error>

#if IS_WINDOWS
	#include "utils.hpp"

	#include <io.h>
	#include "azoth/core/platform/win32/windows.hpp"
	#undef min
	#undef max
#elif IS_LINUX
	#include "utils.hpp"

	#include <fcntl.h>
	#include <sys/ioctl.h>
	#include <unistd.h>

	#include <azoth/base/attr/ide/rs_guard.hpp>

	#include <charconv>
	#include <cstdio>
	#include <memory>
	#include <span>
	#include <string_view>
#elif IS_APPLE
	#include <sys/ioctl.h>
	#include <sys/proc.h>
	#include <sys/sysctl.h>
	#include <sys/ttycom.h>
	#include <unistd.h>
#endif

#include <azoth/base/pp/noexcept.hpp>
#include <azoth/core/debug/assert.hpp>
#include <azoth/core/debug/__assert/platform.hpp>


namespace azo::debug
{

	// https://stackoverflow.com/questions/23369503/get-size-of-terminal-window-rows-columns
	int terminal_width(int fd)
	{
		if (fd < 0)
		{
			return 0;
		}
#if IS_WINDOWS
		DWORD windowsHandle = detail_assert::needle(fd).lookup(StdinFileno, STD_INPUT_HANDLE, StdoutFileno, STD_OUTPUT_HANDLE, StderrFileno, STD_ERROR_HANDLE);
		CONSOLE_SCREEN_BUFFER_INFO csbi{};
		HANDLE h = GetStdHandle(windowsHandle);
		if (h == INVALID_HANDLE_VALUE)
		{
			return 0;
		}

		if (!GetConsoleScreenBufferInfo(h, &csbi))
		{
			return 0;
		}

		return csbi.srWindow.Right - csbi.srWindow.Left + 1;
#else
		struct winsize w{};
		if (ioctl(fd, TIOCGWINSZ, &w) == -1)
		{
			return 0;
		}

		return w.ws_col;
#endif
	}

	namespace
	{
#if IS_LINUX
		class AZO_IDE_ATTR_GUARD file_closer
		{
			int m_fd;

		public:
			explicit file_closer(int fd) : m_fd(fd) {}

			file_closer(const file_closer &)			 = delete;
			file_closer(file_closer &&)					 = delete;
			file_closer & operator=(const file_closer &) = delete;
			file_closer & operator=(file_closer &&)		 = delete;

			~file_closer()
			{
				if (close(m_fd) == -1)
				{
					std::fputs("azo::debug assert: failed to close a file descriptor.\n", stderr);
				}
			}
		};
#endif

		bool is_debugger_present_internal() AZO_NOEXCEPT
		{
#if IS_WINDOWS
			return IsDebuggerPresent() != 0;
#elif IS_LINUX
			// Debugger detection is best effort when the status prefix omits TracerPid.
			constexpr std::size_t readGoal = 256;
			int fd						   = open("/proc/self/status", O_RDONLY);
			if (fd == -1)
			{
				return false;
			}

			file_closer closer(fd);
			std::array<char, readGoal> buffer{};
			auto size = read(fd, buffer.data(), buffer.size());
			if (size == -1)
			{
				return false;
			}

			std::string_view status{ buffer.data(), static_cast<std::size_t>(size) };
			constexpr std::string_view key = "TracerPid:";
			auto pos					   = status.find(key);
			if (pos == std::string_view::npos)
			{
				return false;
			}

			auto pidStart = status.find_first_not_of(detail_assert::WhitespaceChars, pos + key.size());
			if (pidStart == std::string_view::npos)
			{
				return false;
			}

			auto pidEnd = status.find_first_of(detail_assert::WhitespaceChars, pidStart);
			if (pidEnd == std::string_view::npos)
			{
				return false;
			}

			// Trailing whitespace proves that the pid was read whole.
			auto tracerPid = status.substr(pidStart, pidEnd - pidStart);
			int value{};
			const std::span<const char> pidChars{ tracerPid };
			const auto parsed = std::from_chars(pidChars.data(), std::to_address(pidChars.end()), value);
			return parsed.ec == std::errc{} && parsed.ptr == std::to_address(pidChars.end()) && value != 0;
#else
			// https://developer.apple.com/library/archive/qa/qa1361/_index.html
			std::array mib{ CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid() };
			struct kinfo_proc info{};
			std::size_t size = sizeof(info);
			int res			 = sysctl(mib.data(), static_cast<unsigned int>(mib.size()), &info, &size, nullptr, 0);
			if (res != 0)
			{
				return false;
			}

			return (static_cast<unsigned int>(info.kp_proc.p_flag) & static_cast<unsigned int>(P_TRACED)) != 0;
#endif
		}

		struct debugger_configuration
		{
			std::atomic<debugger_check_mode> mode{ debugger_check_mode::eCheckOnce };
			// std::mutex blocks only the failing OS thread.
			std::mutex mutex;
			std::optional<bool> cached;
		};

		debugger_configuration & get_debugger_configuration()
		{
			static debugger_configuration s_Configuration;

			return s_Configuration;
		}
	} // namespace

	bool is_debugger_present() AZO_NOEXCEPT
	{
		auto & configuration = get_debugger_configuration();
		if (configuration.mode.load() == debugger_check_mode::eCheckEveryTime)
		{
			return is_debugger_present_internal();
		}

		std::scoped_lock lock(configuration.mutex);

		if (!configuration.cached)
		{
			configuration.cached = is_debugger_present_internal();
		}

		return *configuration.cached;
	}

	AZO_CORE_API
	void set_debugger_check_mode(debugger_check_mode mode) AZO_NOEXCEPT
	{
		get_debugger_configuration().mode = mode;
	}

	AZO_CORE_API void enable_virtual_terminal_processing_if_needed()
	{
#if IS_WINDOWS
	// https://docs.microsoft.com/en-us/windows/console/console-virtual-terminal-sequences#example-of-enabling-virtual-terminal-processing
	#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
		// NOLINTNEXTLINE(readability-identifier-naming): Stands in for the SDK macro of the same name.
		constexpr DWORD ENABLE_VIRTUAL_TERMINAL_PROCESSING = 0x4;
	#endif
		HANDLE hOut	 = GetStdHandle(STD_OUTPUT_HANDLE);
		DWORD dwMode = 0;

		if (hOut == INVALID_HANDLE_VALUE)
			return;

		if (!GetConsoleMode(hOut, &dwMode))
			return;

		if (dwMode != (dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
			if (!SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
				return;
#endif
	}

	bool isatty(int fd)
	{
#if IS_WINDOWS
		// The CRT fails fast on a bad descriptor unless a handler lets _isatty return.
		const _invalid_parameter_handler previous =
			_set_thread_local_invalid_parameter_handler([](const wchar_t *, const wchar_t *, const wchar_t *, unsigned int, std::uintptr_t) {});
		const bool terminal = _isatty(fd) != 0;
		_set_thread_local_invalid_parameter_handler(previous);
		return terminal;
#else
		return ::isatty(fd) != 0;
#endif
	}

} // namespace azo::debug

namespace azo::debug::detail_assert
{
	std::string strerror_wrapper(int e)
	{
		return std::generic_category().message(e);
	}
} // namespace azo::debug::detail_assert
