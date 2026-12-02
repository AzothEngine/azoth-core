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

#include "azoth/core/platform/arguments.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/platform/command_line.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/vector.hpp"

#include <cstddef>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"
#elif AZOTH_OS_APPLE
	#include <crt_externs.h>
#elif AZOTH_OS_LINUX || AZOTH_OS_FREEBSD
	#include "azoth/base/attr/ide/rs_used_implicitly.hpp"
#endif

namespace azo
{

	namespace detail_platform
	{
		struct argument_builder
		{
			static argument make(argument::string_type value)
			{
				return argument(std::move(value));
			}
		};
	} // namespace detail_platform

	namespace
	{

		constexpr char32_t Replacement = 0xFFFD;

		void append_utf8(std::u8string & out, char32_t cp)
		{
			if (cp <= 0x7F)
			{
				out.push_back(static_cast<char8_t>(cp));
			}
			else if (cp <= 0x7FF)
			{
				out.push_back(static_cast<char8_t>(0xC0 | (cp >> 6)));
				out.push_back(static_cast<char8_t>(0x80 | (cp & 0x3F)));
			}
			else if (cp <= 0xFFFF)
			{
				out.push_back(static_cast<char8_t>(0xE0 | (cp >> 12)));
				out.push_back(static_cast<char8_t>(0x80 | ((cp >> 6) & 0x3F)));
				out.push_back(static_cast<char8_t>(0x80 | (cp & 0x3F)));
			}
			else
			{
				out.push_back(static_cast<char8_t>(0xF0 | (cp >> 18)));
				out.push_back(static_cast<char8_t>(0x80 | ((cp >> 12) & 0x3F)));
				out.push_back(static_cast<char8_t>(0x80 | ((cp >> 6) & 0x3F)));
				out.push_back(static_cast<char8_t>(0x80 | (cp & 0x3F)));
			}
		}

		void append_utf16(std::u16string & out, char32_t cp)
		{
			if (cp <= 0xFFFF)
			{
				out.push_back(static_cast<char16_t>(cp));
			}
			else
			{
				cp -= 0x10000;
				out.push_back(static_cast<char16_t>(0xD800 | (cp >> 10)));
				out.push_back(static_cast<char16_t>(0xDC00 | (cp & 0x3FF)));
			}
		}

		// lo and hi bound the first continuation byte. Later ones accept 0x80..0xBF.
		struct utf8_lead
		{
			std::size_t length;
			unsigned char lo;
			unsigned char hi;
			char32_t cp;
		};

		std::optional<utf8_lead> classify_utf8_lead(unsigned char b0)
		{
			if (b0 >= 0xC2 && b0 <= 0xDF)
			{
				return utf8_lead{
					.length = 2,
					.lo		= 0x80,
					.hi		= 0xBF,
					.cp		= static_cast<char32_t>(b0 & 0x1F),
				};
			}

			if (b0 == 0xE0) // reject overlong three-byte forms
			{
				return utf8_lead{
					.length = 3,
					.lo		= 0xA0,
					.hi		= 0xBF,
					.cp		= static_cast<char32_t>(b0 & 0x0F),
				};
			}

			if ((b0 >= 0xE1 && b0 <= 0xEC) || b0 == 0xEE || b0 == 0xEF)
			{
				return utf8_lead{
					.length = 3,
					.lo		= 0x80,
					.hi		= 0xBF,
					.cp		= static_cast<char32_t>(b0 & 0x0F),
				};
			}

			if (b0 == 0xED) // reject UTF-16 surrogates
			{
				return utf8_lead{
					.length = 3,
					.lo		= 0x80,
					.hi		= 0x9F,
					.cp		= static_cast<char32_t>(b0 & 0x0F),
				};
			}

			if (b0 == 0xF0) // reject overlong four-byte forms
			{
				return utf8_lead{
					.length = 4,
					.lo		= 0x90,
					.hi		= 0xBF,
					.cp		= static_cast<char32_t>(b0 & 0x07),
				};
			}

			if (b0 >= 0xF1 && b0 <= 0xF3)
			{
				return utf8_lead{
					.length = 4,
					.lo		= 0x80,
					.hi		= 0xBF,
					.cp		= static_cast<char32_t>(b0 & 0x07),
				};
			}

			if (b0 == 0xF4) // cap at U+10FFFF
			{
				return utf8_lead{
					.length = 4,
					.lo		= 0x80,
					.hi		= 0x8F,
					.cp		= static_cast<char32_t>(b0 & 0x07),
				};
			}

			return std::nullopt;
		}

		// Each maximal malformed subpart becomes U+FFFD (Unicode 16.0 section 3.9.6).
		std::u32string decode_utf8(std::string_view bytes)
		{
			std::u32string out;
			out.reserve(bytes.size());
			const std::size_t n = bytes.size();
			std::size_t i		= 0;
			while (i < n)
			{
				const auto b0 = static_cast<unsigned char>(bytes.at(i));
				if (b0 < 0x80)
				{
					out.push_back(b0);
					++i;
					continue;
				}

				const std::optional<utf8_lead> lead = classify_utf8_lead(b0);
				if (!lead)
				{
					out.push_back(Replacement);
					++i;
					continue;
				}

				char32_t cp			 = lead->cp;
				std::size_t consumed = 1;
				bool valid			 = true;
				for (std::size_t k = 1; k < lead->length; ++k)
				{
					const unsigned char expectedLo = (k == 1) ? lead->lo : static_cast<unsigned char>(0x80);
					const unsigned char expectedHi = (k == 1) ? lead->hi : static_cast<unsigned char>(0xBF);

					if (i + k >= n)
					{
						valid = false; // truncated
						break;
					}

					const auto bk = static_cast<unsigned char>(bytes.at(i + k));
					if (bk < expectedLo || bk > expectedHi)
					{
						valid = false;
						break;
					}

					cp = (cp << 6) | static_cast<char32_t>(bk & 0x3F);
					++consumed;
				}

				if (!valid)
				{
					out.push_back(Replacement);
					i += consumed; // re-examine the offending byte
					continue;
				}

				out.push_back(cp);
				i += lead->length;
			}

			return out;
		}

		// Unpaired surrogates become U+FFFD. Unit avoids copying Windows wchar_t storage.
		template <class Unit>
		std::u32string decode_utf16(std::basic_string_view<Unit> units)
		{
			std::u32string out;
			out.reserve(units.size());
			std::size_t i = 0;
			while (i < units.size())
			{
				const auto u = static_cast<char32_t>(units[i]);
				if (u >= 0xD800 && u <= 0xDBFF)
				{
					if (i + 1 < units.size())
					{
						const char16_t lo = units[i + 1];
						if (lo >= 0xDC00 && lo <= 0xDFFF)
						{
							out.push_back(0x10000 + ((static_cast<char32_t>(u - 0xD800) << 10) | static_cast<char32_t>(lo - 0xDC00)));
							i += 2;
							continue;
						}
					}

					out.push_back(Replacement);
					++i;
					continue;
				}

				if (u >= 0xDC00 && u <= 0xDFFF)
				{
					out.push_back(Replacement);
					++i;
					continue;
				}

				out.push_back(u);
				++i;
			}

			return out;
		}

		std::u32string to_codepoints(argument::string_view_type native)
		{
#if AZOTH_OS_WINDOWS
			return decode_utf16(native);
#else
			return decode_utf8(native);
#endif
		}

		struct argument_source
		{
			int argc	 = 0;
			char ** argv = nullptr;
		};

		// The view never changes after its first build. The source is written before other threads exist.
		struct argument_store
		{
			azo::vector<argument> args;
			std::once_flag built;
			argument_source source;
		};

		argument_store & store() AZO_NOEXCEPT
		{
			static argument_store s_Store;

			return s_Store;
		}

		void build_arguments()
		{
			AZO_PROFILE_ZONE("platform::build_arguments");
			argument_store & store = azo::store();
#if AZOTH_OS_WINDOWS
			// Windows converts argv to the code page. Read the UTF-16 command line.
			const wchar_t * const commandLine	   = ::GetCommandLineW();
			const std::vector<std::wstring> parsed = commandLine != nullptr ? split_windows_command_line(commandLine) : std::vector<std::wstring>();
			store.args.reserve(parsed.size());
			for (const std::wstring & w : parsed)
			{
				store.args.push_back(detail_platform::argument_builder::make(w));
			}

#else
			int argc	 = store.source.argc;
			char ** argv = store.source.argv;
	#if AZOTH_OS_APPLE
			if (argv == nullptr)
			{
				argc = *_NSGetArgc();
				argv = *_NSGetArgv();
			}

	#endif
			if (argv == nullptr || argc <= 0)
			{
				return;
			}

			store.args.reserve(static_cast<std::size_t>(argc));
			for (char * const arg : std::span<char * const>(argv, static_cast<std::size_t>(argc)))
			{
				// argv may hold a null entry. Stop at the first.
				if (arg == nullptr)
				{
					break;
				}

				store.args.push_back(detail_platform::argument_builder::make(argument::string_type(arg)));
			}
#endif
		}

#if AZOTH_OS_LINUX || AZOTH_OS_FREEBSD
		// glibc and BSD libc pass argc/argv/envp to .init_array. The priority is above the reserved range.
		[[maybe_unused]] AZO_IDE_ATTR_USED_IMPLICITLY __attribute__((constructor(101))) void capture_argv(int argc, char ** argv, char ** /*envp*/)
		{
			argument_source & source = store().source;
			source.argc				 = argc;
			source.argv				 = argv;
		}
#endif

	} // namespace

	std::span<const argument> arguments() AZO_NOEXCEPT
	{
		argument_store & store = azo::store();
		std::call_once(store.built, build_arguments);

		return store.args;
	}

	namespace detail_platform
	{

		void store_arguments([[maybe_unused]] int argc, [[maybe_unused]] char ** argv)
		{
#if !AZOTH_OS_WINDOWS
			argument_source & source = store().source;
			source.argc				 = argc;
			source.argv				 = argv;
#endif

			// Build the argument list during startup so arguments() can return its existing span.
			std::call_once(store().built, build_arguments);
		}

	} // namespace detail_platform

	argument::argument(string_type value) AZO_NOEXCEPT : m_value(std::move(value)) {}

	argument::string_view_type argument::native() const AZO_NOEXCEPT
	{
		return m_value;
	}

	argument::string_type argument::native_string() const
	{
		return m_value;
	}

	const argument::value_type * argument::c_str() const AZO_NOEXCEPT
	{
		return m_value.c_str();
	}

	argument::operator string_view_type() const AZO_NOEXCEPT
	{
		return m_value;
	}

	argument::operator string_type() const
	{
		return m_value;
	}

	std::filesystem::path argument::path() const
	{
		return { m_value };
	}

	bool operator==(const argument & lhs, const argument & rhs) AZO_NOEXCEPT
	{
		return lhs.native() == rhs.native();
	}

	std::strong_ordering operator<=>(const argument & lhs, const argument & rhs) AZO_NOEXCEPT
	{
		return lhs.native() <=> rhs.native();
	}

	std::string argument::string() const
	{
#if AZOTH_OS_WINDOWS
		const std::u8string utf8 = u8string();
		return { utf8.begin(), utf8.end() };
#else
		return m_value;
#endif
	}

	std::wstring argument::wstring() const
	{
#if AZOTH_OS_WINDOWS
		return m_value;
#else
		const std::u32string cps = to_codepoints(m_value);
		return { cps.begin(), cps.end() };
#endif
	}

	std::u8string argument::u8string() const
	{
#if AZOTH_OS_WINDOWS
		const std::u32string cps = to_codepoints(m_value);
		std::u8string out;
		out.reserve(cps.size());
		for (const char32_t cp : cps)
		{
			append_utf8(out, cp);
		}

		return out;
#else
		return { m_value.begin(), m_value.end() };
#endif
	}

	std::u16string argument::u16string() const
	{
#if AZOTH_OS_WINDOWS
		return { m_value.begin(), m_value.end() };
#else
		const std::u32string cps = to_codepoints(m_value);
		std::u16string out;
		out.reserve(cps.size());
		for (const char32_t cp : cps)
		{
			append_utf16(out, cp);
		}

		return out;
#endif
	}

	std::u32string argument::u32string() const
	{
		return to_codepoints(m_value);
	}

} // namespace azo
