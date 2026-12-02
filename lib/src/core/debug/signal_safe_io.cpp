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

#include "azoth/core/debug/signal_safe_io.hpp"

#include "azoth/core/ascii.hpp"
#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/discard.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"

	#include <fcntl.h>
	#include <io.h>
	#include <share.h>
	#include <sys/stat.h>

	#include <string>
#else
	#include <fcntl.h>
	#include <unistd.h>
#endif

namespace azo::debug
{
	int safe_open_truncate(const char * path)
	{
#if AZOTH_OS_WINDOWS
		const std::string_view utf8(path);
		std::wstring wide(utf8.size(), L'\0');
		const int length =
			::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), wide.data(), static_cast<int>(wide.size()));
		if (length <= 0)
		{
			return -1;
		}

		wide.resize(static_cast<std::size_t>(length));
		return safe_open_truncate(wide.c_str());
#else
		return open(path, O_CREAT | O_WRONLY | O_TRUNC, 0644);
#endif
	}

#if AZOTH_OS_WINDOWS
	int safe_open_truncate(const wchar_t * path)
	{
		int fd = -1;
		::_wsopen_s(&fd, path, _O_CREAT | _O_WRONLY | _O_TRUNC | _O_BINARY, _SH_DENYNO, _S_IREAD | _S_IWRITE);

		return fd;
	}
#endif

	void safe_close(int fd)
	{
		if (fd < 0)
		{
			return;
		}

#if AZOTH_OS_WINDOWS
		::_close(fd);
#else
		close(fd);
#endif
	}

	void safe_write_bytes(int fd, std::span<const char> bytes)
	{
#if AZOTH_OS_WINDOWS
		const int written = ::_write(fd, bytes.data(), static_cast<unsigned int>(bytes.size()));
#else
		const ssize_t written = write(fd, bytes.data(), bytes.size());
#endif
		AZO_DISCARD(written);
	}

	void safe_write(int fd, const char * text)
	{
		safe_write_bytes(fd, std::string_view(text));
	}

	void safe_write_uint(int fd, std::uint64_t value)
	{
		std::array<char, 20> digits{};
		auto cursor = digits.rbegin();

		do
		{
			*cursor++ = static_cast<char>('0' + (value % 10));
			value /= 10;
		} while (value != 0 && cursor != digits.rend());

		const auto written = static_cast<std::size_t>(cursor - digits.rbegin());
		safe_write_bytes(fd, std::span<const char>(digits).last(written));
	}

	void safe_write_hex(int fd, std::uint64_t value)
	{
		std::array<char, 18> buf{ '0', 'x' };
		auto cursor = std::span(buf).subspan(2).begin();

		for (unsigned int shift = 64U; shift != 0U; shift -= 4U)
		{
			*cursor++ = ascii::low_hex_digit(value >> (shift - 4U));
		}

		safe_write_bytes(fd, buf);
	}
} // namespace azo::debug
