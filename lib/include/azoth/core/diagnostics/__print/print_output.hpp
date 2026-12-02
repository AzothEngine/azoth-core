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
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"

#include <cerrno>
#include <climits>
#include <cstddef>
#include <cstdio>
#include <string_view>

namespace azo::detail_print
{
	class print_stream
	{
	public:
		AZO_CORE_API explicit print_stream(std::FILE * stream) AZO_NOEXCEPT;
		AZO_CORE_API ~print_stream();

		print_stream(const print_stream &)			   = delete;
		print_stream & operator=(const print_stream &) = delete;

		[[nodiscard]] static constexpr bool failed() AZO_NOEXCEPT { return false; }

		[[noreturn]] AZO_CORE_API static void fail(int error);

		template <typename... Args>
		void conversion(const char * format, Args... args)
		{
			const int written = m_stream == stdout ? std::printf(format, args...) : std::fprintf(m_stream, format, args...);
			if (written < 0)
			{
				fail(errno != 0 ? errno : EIO);
			}
		}

		AZO_CORE_API void bytes(std::string_view text);
		AZO_CORE_API void repeat(char fill, std::size_t count);
		AZO_CORE_API void newline();

	private:
		static void check(int error);

		int write_bytes(std::string_view text);
		int write_fill(char fill, std::size_t count);
		int write_newline();

		std::FILE * m_stream;
	};

	class print_buffer
	{
	public:
		AZO_CORE_API print_buffer(char * buffer, std::size_t capacity) AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API bool failed() const AZO_NOEXCEPT;

		AZO_CORE_API void fail(int error) AZO_NOEXCEPT;

		template <typename... Args>
		void conversion(const char * format, Args... args)
		{
			if (m_error != 0)
			{
				return;
			}

			std::size_t remaining = m_size < m_capacity ? m_capacity - m_size : 0;
			if (remaining > INT_MAX)
			{
				const int needed = std::snprintf(nullptr, 0, format, args...);
				if (needed < 0)
				{
					fail(errno != 0 ? errno : EIO);
					return;
				}

				remaining = static_cast<std::size_t>(needed) + 1;
			}

			const int written = std::snprintf(remaining != 0 ? m_buffer + m_size : nullptr, remaining, format, args...);
			if (written < 0)
			{
				fail(errno != 0 ? errno : EIO);
				return;
			}

			advance(static_cast<std::size_t>(written));
		}

		AZO_CORE_API void bytes(std::string_view text) AZO_NOEXCEPT;
		AZO_CORE_API void repeat(char fill, std::size_t count) AZO_NOEXCEPT;
		[[nodiscard]] AZO_CORE_API int finish() const AZO_NOEXCEPT;

	private:
		[[nodiscard]] std::size_t writable(std::size_t count) const AZO_NOEXCEPT;
		AZO_CORE_API void advance(std::size_t count) AZO_NOEXCEPT;

		char * m_buffer;
		std::size_t m_capacity;
		std::size_t m_size = 0;
		int m_error		   = 0;
	};
} // namespace azo::detail_print
