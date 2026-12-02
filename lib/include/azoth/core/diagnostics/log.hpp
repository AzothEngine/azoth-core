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

#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/platform/tsc_clock.hpp"
#include "azoth/core/stl/bytes.hpp"
#include "azoth/core/stl/c_string.hpp"
#include "azoth/core/stl/spsc_ring.hpp"
#include "azoth/core/stl/vector.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/diagnostics/log_sink.hpp"

#include <fmt/base.h>
#include <fmt/format.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <memory>
#include <source_location>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

namespace azo
{
	namespace detail_log
	{
		// Severity floor on top of each category's own level.
		// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables): any thread may move the floor at runtime.
		AZO_CORE_API extern std::atomic<log_level> g_GlobalLevel;

		[[nodiscard]] inline std::atomic<log_level> & global_level() AZO_NOEXCEPT
		{
			return g_GlobalLevel;
		}
	} // namespace detail_log

	struct log_category
	{
		c_string name;
		std::atomic<log_level> level;

		[[nodiscard]] bool is_enabled(log_level statement) const AZO_NOEXCEPT
		{
			const auto value = std::to_underlying(statement);

			return value >= std::to_underlying(level.load(std::memory_order_relaxed)) &&
				   value >= std::to_underlying(detail_log::global_level().load(std::memory_order_relaxed));
		}
	};

	namespace detail_log
	{
		/**
		 * \brief Lists a category in log::categories while the registrar lives.
		 */
		class AZO_CORE_API log_category_registrar
		{
		public:
			explicit log_category_registrar(log_category & category) AZO_NOEXCEPT;
			~log_category_registrar();

			log_category_registrar(const log_category_registrar &)			   = delete;
			log_category_registrar & operator=(const log_category_registrar &) = delete;
			log_category_registrar(log_category_registrar &&)				   = delete;
			log_category_registrar & operator=(log_category_registrar &&)	   = delete;

			[[nodiscard]] log_category & get_category() const AZO_NOEXCEPT;

			[[nodiscard]] const log_category_registrar * get_next() const AZO_NOEXCEPT;

		private:
			log_category * m_category;
			log_category_registrar * m_previous = nullptr;
			log_category_registrar * m_next		= nullptr;
		};
	} // namespace detail_log

	// Macro records point to static call-site metadata.
	struct log_metadata
	{
		c_string fmt;
		c_string file;
		std::uint32_t line;
		log_level level;
		const log_category * category;
	};

	namespace detail_log
	{
		// Decoded before formatting so a format error keeps its source.
		struct record_info
		{
			log_level level;
			c_string category;
			c_string file;
			std::uint32_t line;
		};

		using decode_fn = void (*)(std::span<const std::byte> payload, std::string & out, record_info & info);

		// Both record layouts start with this header.
		struct record_header
		{
			std::uint64_t tsc;
			decode_fn decode;
		};

		struct macro_record
		{
			std::uint64_t tsc;
			decode_fn decode;
			const log_metadata * meta;
		};

		// Function calls copy their metadata into the record.
		struct inline_meta
		{
			const log_category * category;
			c_string file;
			c_string fmt;
			std::uint32_t line;
			log_level level;
		};

		struct func_record
		{
			std::uint64_t tsc;
			decode_fn decode;
			inline_meta meta;
		};

		template <typename>
		inline constexpr bool is_std_span_v = false;

		template <typename T, std::size_t Extent>
		inline constexpr bool is_std_span_v<std::span<T, Extent>> = true;

		// write_arg copies string views into the queue during this call.
		template <typename T>
		[[nodiscard]] decltype(auto) promote(T && value) AZO_NOEXCEPT_COND(std::is_convertible_v<T &&, std::string_view>
																	  ? std::is_nothrow_convertible_v<T &&, std::string_view>
																	  : std::is_nothrow_constructible_v<std::remove_cvref_t<T>, T &&>)
		{
			using d = std::remove_cvref_t<T>;
			if constexpr (std::is_array_v<d> && std::is_convertible_v<T &&, std::string_view>)
			{
				return std::string_view(std::data(value));
			}
			else if constexpr (std::is_convertible_v<T &&, std::string_view>)
			{
				if constexpr (std::is_pointer_v<d>)
				{
					// string_view from a null pointer is undefined behavior.
					return value == nullptr ? std::string_view("(null)") : std::string_view(value);
				}
				else
				{
					return static_cast<std::string_view>(AZO_FWD(value));
				}
			}
			else
			{
				// A copied span can dangle before decoding.
				static_assert(!is_std_span_v<d>,
					"azoth log: a std::span argument is stored by shallow copy and can dangle when the backend "
					"formats it later. Format it to a std::string at the call site.");

				return static_cast<d>(AZO_FWD(value));
			}
		}

		[[nodiscard]] constexpr std::size_t encoded_string_size(std::size_t length) AZO_NOEXCEPT
		{
			constexpr auto maximum = (std::numeric_limits<std::size_t>::max)();

			return length > maximum - sizeof(std::uint32_t) ? maximum : sizeof(std::uint32_t) + length;
		}

		template <typename P>
		[[nodiscard]] std::size_t encoded_size(const P & value) AZO_NOEXCEPT
		{
			if constexpr (std::is_same_v<P, std::string_view>)
			{
				return encoded_string_size(value.size());
			}
			else
			{
				return sizeof(P);
			}
		}

		template <typename P>
		std::span<std::byte> write_arg(std::span<std::byte> cursor, const P & value) AZO_NOEXCEPT
		{
			if constexpr (std::is_same_v<P, std::string_view>)
			{
				const auto length = static_cast<std::uint32_t>(value.size());
				std::memcpy(cursor.data(), &length, sizeof(length));
				cursor = cursor.subspan(sizeof(length));
				if (length != 0)
				{
					std::memcpy(cursor.data(), value.data(), length);
				}

				cursor = cursor.subspan(length);
			}
			else
			{
				static_assert(std::is_trivially_copyable_v<P>, "azoth log arguments must be trivially copyable or strings");
				std::memcpy(cursor.data(), &value, sizeof(P));
				cursor = cursor.subspan(sizeof(P));
			}

			return cursor;
		}

		template <typename P>
		std::span<const std::byte> read_arg(std::span<const std::byte> cursor, P & slot) AZO_NOEXCEPT
		{
			if constexpr (std::is_same_v<P, std::string_view>)
			{
				std::uint32_t length = 0;
				std::memcpy(&length, cursor.data(), sizeof(length));
				cursor = cursor.subspan(sizeof(length));

				slot   = std::string_view(azo::as_chars(cursor.first(length)));
				cursor = cursor.subspan(length);
			}
			else
			{
				std::memcpy(&slot, cursor.data(), sizeof(P));
				cursor = cursor.subspan(sizeof(P));
			}

			return cursor;
		}

		// PascalCase because format_args is a standard library name.
		template <typename... P>
		void FormatArgs(std::span<const std::byte> cursor, c_string fmt, std::string & out)
		{
			std::tuple<P...> values;
			std::apply(
				[&](auto &... slot)
				{
					((cursor = read_arg(cursor, slot)), ...);
				},
				values);

			std::apply(
				[&](auto &... slot)
				{
					fmt::vformat_to(std::back_inserter(out), fmt::string_view(fmt), fmt::make_format_args(slot...));
				},
				values);
		}

		template <typename... P>
		void decode_macro(std::span<const std::byte> payload, std::string & out, record_info & info)
		{
			const log_metadata * meta = nullptr;
			std::memcpy(static_cast<void *>(&meta), payload.data(), sizeof(const log_metadata *));
			payload = payload.subspan(sizeof(const log_metadata *));
			info	= record_info{
				.level	  = meta->level,
				.category = meta->category->name,
				.file	  = meta->file,
				.line	  = meta->line,
			};

			FormatArgs<P...>(payload, meta->fmt, out);
		}

		template <typename... P>
		void decode_func(std::span<const std::byte> payload, std::string & out, record_info & info)
		{
			inline_meta meta{};
			std::memcpy(&meta, payload.data(), sizeof(meta));
			payload = payload.subspan(sizeof(meta));
			info	= record_info{
				.level	  = meta.level,
				.category = meta.category->name,
				.file	  = meta.file,
				.line	  = meta.line,
			};

			FormatArgs<P...>(payload, meta.fmt, out);
		}

		// Registers a queue on this thread's first log call.
		AZO_CORE_API spsc_byte_ring * get_thread_ring();
		AZO_CORE_API void note_dropped() AZO_NOEXCEPT;

		template <typename... P>
		[[nodiscard]] std::uint32_t encoded_record_size(std::size_t headerBytes, std::size_t capacity, const P &... promoted) AZO_NOEXCEPT
		{
			std::size_t total = headerBytes;
			if (total > capacity)
			{
				return 0;
			}

			const auto appendSize = [&](const auto & value)
			{
				const std::size_t bytes = encoded_size(value);
				if (bytes > capacity - total)
				{
					return false;
				}

				total += bytes;
				return true;
			};

			if (!(appendSize(promoted) && ...) || total >= (std::numeric_limits<std::uint32_t>::max)())
			{
				return 0;
			}

			return static_cast<std::uint32_t>(total);
		}

		template <typename Record, typename... P>
		[[nodiscard]] std::span<std::byte> reserve_record(spsc_byte_ring & ring, const P &... promoted) AZO_NOEXCEPT
		{
			const std::uint32_t total = encoded_record_size(sizeof(Record), ring.capacity(), promoted...);
			if (total == 0)
			{
				return {};
			}

			std::byte * base = ring.reserve(total);
			if (base == nullptr)
			{
				return {};
			}

			return { base, total };
		}

		template <typename... P>
		void encode_promoted(const log_metadata & meta, const P &... promoted)
		{
			spsc_byte_ring * ring = get_thread_ring();
			const auto bytes	  = reserve_record<macro_record>(*ring, promoted...);
			if (bytes.empty())
			{
				note_dropped();
				return;
			}

			const macro_record record{ read_tsc(), &decode_macro<P...>, &meta };
			std::memcpy(bytes.data(), &record, sizeof(record));
			std::span<std::byte> cursor = bytes.subspan(sizeof(record));
			((cursor = write_arg(cursor, promoted)), ...);

			ring->commit();
		}

		// The unnamed format checks the literal against the types decode formats.
		template <typename... Args>
		void encode(const log_metadata & meta, fmt::format_string<std::remove_cvref_t<decltype(promote(std::declval<Args>()))>...> /*format*/, Args &&... args)
		{
			encode_promoted(meta, promote(AZO_FWD(args))...);
		}

		template <typename... P>
		void encode_func_promoted(const log_category & category, log_level level, c_string fmt, const std::source_location & loc, const P &... promoted)
		{
			spsc_byte_ring * ring = get_thread_ring();
			const auto bytes	  = reserve_record<func_record>(*ring, promoted...);
			if (bytes.empty())
			{
				note_dropped();
				return;
			}

			const func_record record
			{
				.tsc	= read_tsc(),
				.decode = &decode_func<P...>,
				.meta =
					inline_meta{
						.category = &category,
						.file	  = loc.file_name(),
						.fmt	  = fmt,
						.line	  = static_cast<std::uint32_t>(loc.line()),
						.level	  = level,
					},
			};

			std::memcpy(bytes.data(), &record, sizeof(record));
			std::span<std::byte> cursor = bytes.subspan(sizeof(record));
			((cursor = write_arg(cursor, promoted)), ...);

			ring->commit();
		}

		template <typename... Args>
		void encode_func(const log_category & category, log_level level, c_string fmt, const std::source_location & loc, Args &&... args)
		{
			encode_func_promoted(category, level, fmt, loc, promote(AZO_FWD(args))...);
		}

		// Args come from the log arguments. The literal is checked and captures the call site.
		template <typename... Args>
		struct fmt_loc
		{
			fmt::format_string<Args...> formatString;
			std::source_location loc;

			// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): literals capture their call site implicitly.
			consteval fmt_loc(const char * literal, std::source_location location = std::source_location::current()) AZO_NOEXCEPT : formatString(literal),
																																	loc(location)
			{
			}

			[[nodiscard]] constexpr c_string cstr() const AZO_NOEXCEPT
			{
				return formatString.get().data();
			}
		};
	} // namespace detail_log

	namespace log
	{
		/**
		 * \brief Starts the backend once. Installs a console sink if none were added.
		 */
		AZO_CORE_API void start_backend();

		/**
		 * \brief Drains the queues and stops the backend thread.
		 */
		AZO_CORE_API void stop_backend();

		/**
		 * \brief Blocks until queued records are written and sinks are flushed.
		 */
		AZO_CORE_API void Flush(); // NOLINT(readability-identifier-naming): collides with std::flush

		// Excludes drained rings of exited threads.
		[[nodiscard]] AZO_CORE_API std::size_t thread_ring_count_for_test();

		/**
		 * \brief Add the sink before start_backend to receive the first record.
		 */
		AZO_CORE_API void add_sink(std::unique_ptr<i_log_sink> sink);

		/**
		 * \brief Removes sink and returns it once the backend is done with it (null if not added). Never call from a sink's write or flush.
		 */
		[[nodiscard]] AZO_CORE_API std::unique_ptr<i_log_sink> remove_sink(const i_log_sink & sink);

		// Severity floor for all categories.
		AZO_CORE_API void set_global_level(log_level level);

		[[nodiscard]] AZO_CORE_API log_level global_level() AZO_NOEXCEPT;

		/**
		 * \brief The global severity floor still applies.
		 */
		AZO_CORE_API void set_category_level(log_category & category, log_level level);

		struct category_info
		{
			std::string name;
			log_level level;
		};

		/**
		 * \brief Live AZO_LOG_CATEGORY categories sorted by name with one entry per name.
		 */
		[[nodiscard]] AZO_CORE_API azo::vector<category_info> categories();

		/**
		 * \brief Sets every live category with this name. Returns false if none exists.
		 */
		AZO_CORE_API bool set_category_level(std::string_view name, log_level level);

		// Records dropped because a thread's queue was full.
		[[nodiscard]] AZO_CORE_API std::uint64_t dropped_count();

		[[nodiscard]] AZO_CORE_API bool stop_completes_pending_flush_for_test();

		/**
		 * \brief Always evaluates its arguments. Guard expensive ones with category.is_enabled().
		 */
		template <typename... Args>
		void trace(log_category & category, detail_log::fmt_loc<std::type_identity_t<Args>...> format, Args &&... args)
		{
			if (category.is_enabled(log_level::eTrace))
			{
				detail_log::encode_func(category, log_level::eTrace, format.cstr(), format.loc, AZO_FWD(args)...);
			}
		}

		template <typename... Args>
		void debug(log_category & category, detail_log::fmt_loc<std::type_identity_t<Args>...> format, Args &&... args)
		{
			if (category.is_enabled(log_level::eDebug))
			{
				detail_log::encode_func(category, log_level::eDebug, format.cstr(), format.loc, AZO_FWD(args)...);
			}
		}

		template <typename... Args>
		void info(log_category & category, detail_log::fmt_loc<std::type_identity_t<Args>...> format, Args &&... args)
		{
			if (category.is_enabled(log_level::eInfo))
			{
				detail_log::encode_func(category, log_level::eInfo, format.cstr(), format.loc, AZO_FWD(args)...);
			}
		}

		template <typename... Args>
		void warning(log_category & category, detail_log::fmt_loc<std::type_identity_t<Args>...> format, Args &&... args)
		{
			if (category.is_enabled(log_level::eWarning))
			{
				detail_log::encode_func(category, log_level::eWarning, format.cstr(), format.loc, AZO_FWD(args)...);
			}
		}

		template <typename... Args>
		void error(log_category & category, detail_log::fmt_loc<std::type_identity_t<Args>...> format, Args &&... args)
		{
			if (category.is_enabled(log_level::eError))
			{
				detail_log::encode_func(category, log_level::eError, format.cstr(), format.loc, AZO_FWD(args)...);
			}
		}

		// Flush before a possible crash or abort.
		template <typename... Args>
		void fatal(log_category & category, detail_log::fmt_loc<std::type_identity_t<Args>...> format, Args &&... args)
		{
			if (category.is_enabled(log_level::eFatal))
			{
				detail_log::encode_func(category, log_level::eFatal, format.cstr(), format.loc, AZO_FWD(args)...);
			}

			Flush();
		}
	} // namespace log
} // namespace azo

// Pass a bare level tag such as eInfo and a bare category name (log lines print it).
// NOLINTBEGIN(readability-identifier-naming): a g_ prefix would show up in every log line.
// A separate registrar keeps the category constant-initialized and usable during static init.
#define AZO_LOG_CATEGORY(name, levelTag)                                                                                                                       \
	inline ::azo::log_category name{ #name, ::azo::log_level::levelTag };                                                                                      \
	inline const ::azo::detail_log::log_category_registrar name##_registrar_{ name }

#define AZO_LOG_CATEGORY_EXTERN(name) extern ::azo::log_category name
// NOLINTEND(readability-identifier-naming)

// Format arguments are evaluated only when the category enables this level.
#define AZO_LOG(category, levelTag, fmtStr, ...)                                                                                                               \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		if ((category).is_enabled(::azo::log_level::levelTag))                                                                                                 \
		{                                                                                                                                                      \
			static constexpr ::azo::log_metadata crnLogMeta_{                                                                                                  \
				(fmtStr), __FILE__, static_cast<std::uint32_t>(__LINE__), ::azo::log_level::levelTag, &(category)                                              \
			};                                                                                                                                                 \
			::azo::detail_log::encode(crnLogMeta_, (fmtStr)__VA_OPT__(, ) __VA_ARGS__);                                                                        \
		}                                                                                                                                                      \
	} while (false)

#define AZO_LOG_TRACE(category, fmtStr, ...)   AZO_LOG(category, eTrace, fmtStr __VA_OPT__(, ) __VA_ARGS__)
#define AZO_LOG_DEBUG(category, fmtStr, ...)   AZO_LOG(category, eDebug, fmtStr __VA_OPT__(, ) __VA_ARGS__)
#define AZO_LOG_INFO(category, fmtStr, ...)	   AZO_LOG(category, eInfo, fmtStr __VA_OPT__(, ) __VA_ARGS__)
#define AZO_LOG_WARNING(category, fmtStr, ...) AZO_LOG(category, eWarning, fmtStr __VA_OPT__(, ) __VA_ARGS__)
#define AZO_LOG_ERROR(category, fmtStr, ...)   AZO_LOG(category, eError, fmtStr __VA_OPT__(, ) __VA_ARGS__)
// Flush before a possible crash or abort.
#define AZO_LOG_FATAL(category, fmtStr, ...)                                                                                                                   \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		AZO_LOG(category, eFatal, fmtStr __VA_OPT__(, ) __VA_ARGS__);                                                                                          \
		::azo::log::Flush();                                                                                                                                   \
	} while (false)
