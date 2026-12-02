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

#include "azoth/core/platform/env.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/discard.hpp"

#include <array>
#include <cstddef>
#include <cstdlib>
#include <expected>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifndef AZOTH_DEV_BUILD
	#define AZOTH_DEV_BUILD 0
#endif

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"

	#include <cerrno>
	#include <cwchar>

	// NOLINTNEXTLINE(modernize-deprecated-headers)
	#include <stdlib.h>
#else
	// NOLINTNEXTLINE(modernize-deprecated-headers)
	#include <stdlib.h>
	#if AZOTH_OS_APPLE
		#include <crt_externs.h>
	#else
// NOLINTNEXTLINE(azoth-extern-api): POSIX has the program declare environ. At file scope it names the global.
extern "C" char ** environ;
	#endif
#endif

namespace azo
{
	namespace
	{
		constexpr bool DevBuild = AZOTH_DEV_BUILD != 0;

		// libc and the CRT leave every environment read and write unsynchronized.
		constinit std::mutex g_EnvMutex;

		[[nodiscard]] bool valid_name(std::string_view name)
		{
			return !name.empty() && name.find('=') == std::string_view::npos && name.find('\0') == std::string_view::npos;
		}

		[[nodiscard]] bool equals_ascii_lower(std::string_view text, std::string_view lower)
		{
			if (text.size() != lower.size())
			{
				return false;
			}

			for (std::size_t index = 0; index < text.size(); ++index)
			{
				char letter = text[index];
				if (letter >= 'A' && letter <= 'Z')
				{
					letter = static_cast<char>(letter - 'A' + 'a');
				}

				if (letter != lower[index])
				{
					return false;
				}
			}

			return true;
		}

		[[nodiscard]] bool flag_value(const std::optional<std::string> & text, bool fallback)
		{
			if (!text || text->empty())
			{
				return fallback;
			}

			for (const std::string_view off : { "0", "false", "off", "no" })
			{
				if (equals_ascii_lower(*text, off))
				{
					return false;
				}
			}

			return true;
		}

#if AZOTH_OS_WINDOWS
		[[nodiscard]] std::optional<std::wstring> widen(std::string_view utf8)
		{
			if (utf8.empty())
			{
				return std::wstring();
			}

			const int needed = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
			if (needed <= 0)
			{
				return std::nullopt;
			}

			std::wstring wide(static_cast<std::size_t>(needed), L'\0');
			if (::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), wide.data(), needed) != needed)
			{
				return std::nullopt;
			}

			return wide;
		}

		[[nodiscard]] std::optional<std::string> narrow(std::wstring_view wide)
		{
			if (wide.empty())
			{
				return std::string();
			}

			const int needed = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
			if (needed <= 0)
			{
				return std::nullopt;
			}

			std::string utf8(static_cast<std::size_t>(needed), '\0');
			if (::WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), utf8.data(), needed, nullptr, nullptr) != needed)
			{
				return std::nullopt;
			}

			return utf8;
		}

		// nullopt when the variable is unset. The error when the read itself failed.
		[[nodiscard]] std::expected<std::optional<std::wstring>, DWORD> read_block(const std::wstring & wideName)
		{
			::SetLastError(ERROR_SUCCESS);
			DWORD capacity = ::GetEnvironmentVariableW(wideName.c_str(), nullptr, 0);
			std::wstring value;
			while (capacity != 0)
			{
				value.assign(capacity, L'\0');
				::SetLastError(ERROR_SUCCESS);
				const DWORD written = ::GetEnvironmentVariableW(wideName.c_str(), value.data(), capacity);
				if (written == 0 && ::GetLastError() != ERROR_SUCCESS)
				{
					break;
				}

				if (written < capacity)
				{
					value.resize(written);
					return std::optional<std::wstring>(std::move(value));
				}

				capacity = written;
			}

			const DWORD error = ::GetLastError();
			if (error == ERROR_ENVVAR_NOT_FOUND)
			{
				return std::optional<std::wstring>();
			}

			return std::unexpected(error);
		}

		// nullopt when unset. Learn says _wgetenv_s builds a missing wide copy and is silent on _wdupenv_s.
		[[nodiscard]] std::expected<std::optional<std::wstring>, errno_t> read_crt(const std::wstring & wideName)
		{
			std::size_t needed = 0;
			errno_t error	   = ::_wgetenv_s(&needed, nullptr, 0, wideName.c_str());
			std::wstring value;
			while (error == 0 || error == ERANGE)
			{
				if (needed == 0)
				{
					return std::optional<std::wstring>();
				}

				if (error == 0 && !value.empty())
				{
					value.resize(std::wcslen(value.c_str()));
					return std::optional<std::wstring>(std::move(value));
				}

				value.assign(needed, L'\0');
				error = ::_wgetenv_s(&needed, value.data(), value.size(), wideName.c_str());
			}

			return std::unexpected(error);
		}

		[[nodiscard]] std::optional<std::string> read_variable(std::string_view name)
		{
			const std::optional<std::wstring> wideName = widen(name);
			if (!wideName)
			{
				return std::nullopt;
			}

			const std::expected<std::optional<std::wstring>, DWORD> value = read_block(*wideName);
			if (!value || !*value)
			{
				return std::nullopt;
			}

			return narrow(**value);
		}

		[[nodiscard]] bool write_block(const std::wstring & wideName, const wchar_t * value)
		{
			if (::SetEnvironmentVariableW(wideName.c_str(), value) != 0)
			{
				return true;
			}

			return value == nullptr && ::GetLastError() == ERROR_ENVVAR_NOT_FOUND;
		}

		// The process block goes after the CRT copy so it ends right even if _wputenv_s also writes it.
		[[nodiscard]] bool write_variable(std::string_view name, const wchar_t * value)
		{
			const std::optional<std::wstring> wideName = widen(name);
			if (!wideName)
			{
				return false;
			}

			const std::expected<std::optional<std::wstring>, DWORD> previousBlock = read_block(*wideName);
			const std::expected<std::optional<std::wstring>, errno_t> previousCrt = read_crt(*wideName);
			if (!previousBlock || !previousCrt)
			{
				return false;
			}

			if (::_wputenv_s(wideName->c_str(), value != nullptr ? value : L"") == 0 && write_block(*wideName, value))
			{
				return true;
			}

			AZO_DISCARD(::_wputenv_s(wideName->c_str(), *previousCrt ? (*previousCrt)->c_str() : L""));
			AZO_DISCARD(write_block(*wideName, *previousBlock ? (*previousBlock)->c_str() : nullptr));

			return false;
		}

		struct block_free final
		{
			void operator()(wchar_t * block) const
			{
				AZO_DISCARD(::FreeEnvironmentStringsW(block));
			}
		};

		[[nodiscard]] std::optional<std::vector<env_string>> read_entries()
		{
			const std::unique_ptr<wchar_t, block_free> block(::GetEnvironmentStringsW());
			if (!block)
			{
				return std::nullopt;
			}

			std::vector<env_string> entries;
			for (const wchar_t * entry = block.get(); *entry != L'\0'; entry += entries.back().size() + 1)
			{
				entries.emplace_back(entry);
			}

			return entries;
		}

		[[nodiscard]] bool assign_variable(std::string_view name, std::string_view value)
		{
			const std::optional<std::wstring> wideValue = widen(value);

			return wideValue && write_variable(name, wideValue->c_str());
		}

		[[nodiscard]] bool remove_variable(std::string_view name)
		{
			return write_variable(name, nullptr);
		}
#else
		// Copies a view into a null-terminated string. Short text stays on the stack.
		class terminated_text final
		{
		public:
			explicit terminated_text(std::string_view text)
			{
				if (text.size() < m_inline.size())
				{
					text.copy(m_inline.data(), text.size());
					m_inline[text.size()] = '\0';
					m_text				  = m_inline.data();
				}
				else
				{
					m_heap.assign(text);
					m_text = m_heap.c_str();
				}
			}

			terminated_text(const terminated_text &)			 = delete;
			terminated_text & operator=(const terminated_text &) = delete;

			[[nodiscard]] const char * c_str() const
			{
				return m_text;
			}

		private:
			std::array<char, 256> m_inline{};
			std::string m_heap;
			const char * m_text = nullptr;
		};

		[[nodiscard]] std::optional<std::string> read_variable(std::string_view name)
		{
			const terminated_text terminated(name);
			const char * value = std::getenv(terminated.c_str()); // NOLINT(concurrency-mt-unsafe): the value is copied before returning.
			if (value == nullptr)
			{
				return std::nullopt;
			}

			return std::string(value);
		}

		[[nodiscard]] bool assign_variable(std::string_view name, std::string_view value)
		{
			const terminated_text terminatedName(name);
			const terminated_text terminatedValue(value);

			return ::setenv(terminatedName.c_str(), terminatedValue.c_str(), 1) == 0; // NOLINT(concurrency-mt-unsafe)
		}

		[[nodiscard]] bool remove_variable(std::string_view name)
		{
			const terminated_text terminated(name);

			return ::unsetenv(terminated.c_str()) == 0; // NOLINT(concurrency-mt-unsafe)
		}

		[[nodiscard]] std::optional<std::vector<env_string>> read_entries()
		{
	#if AZOTH_OS_APPLE
			// A shared library cannot reach environ on Apple.
			const char * const * const table = *::_NSGetEnviron();
	#else
			const char * const * const table = ::environ;
	#endif
			std::vector<env_string> entries;
			for (const char * const * entry = table; entry != nullptr && *entry != nullptr; ++entry)
			{
				entries.emplace_back(*entry);
			}

			return entries;
		}
#endif
	} // namespace

	std::optional<std::string> getenv(std::string_view name)
	{
		if (!valid_name(name))
		{
			return std::nullopt;
		}

		const std::scoped_lock lock(g_EnvMutex);
		return read_variable(name);
	}

	std::optional<std::string> getdevenv(std::string_view name)
	{
		if constexpr (DevBuild)
		{
			return azo::getenv(name);
		}
		else
		{
			return std::nullopt;
		}
	}

	bool getenv_flag(std::string_view name, bool fallback)
	{
		return flag_value(azo::getenv(name), fallback);
	}

	bool getdevenv_flag(std::string_view name, bool fallback)
	{
		return flag_value(azo::getdevenv(name), fallback);
	}

	bool setenv(std::string_view name, std::string_view value)
	{
		if (!valid_name(name) || value.find('\0') != std::string_view::npos)
		{
			return false;
		}

		const std::scoped_lock lock(g_EnvMutex);

		return assign_variable(name, value);
	}

	bool unsetenv(std::string_view name)
	{
		if (!valid_name(name))
		{
			return false;
		}

		const std::scoped_lock lock(g_EnvMutex);

		return remove_variable(name);
	}

	std::optional<std::vector<env_string>> copy_environment()
	{
		const std::scoped_lock lock(g_EnvMutex);

		return read_entries();
	}

	bool setdevenv(std::string_view name, std::string_view value)
	{
		if constexpr (DevBuild)
		{
			return azo::setenv(name, value);
		}
		else
		{
			return false;
		}
	}

	bool unsetdevenv(std::string_view name)
	{
		if constexpr (DevBuild)
		{
			return azo::unsetenv(name);
		}
		else
		{
			return false;
		}
	}
} // namespace azo
