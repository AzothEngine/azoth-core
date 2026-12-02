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

#include "azoth/core/diagnostics/log.hpp"

#include "azoth/core/atomic/spin_lock.hpp"
#include "azoth/base/config/platform.hpp"
#include "azoth/core/platform/tsc_clock.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/c_string.hpp"
#include "azoth/core/stl/vector.hpp"
#include "azoth/core/diagnostics/log_sink.hpp"
#include "azoth/core/diagnostics/log_sinks.hpp"

#include <fmt/base.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <exception>
#include <iterator>
#include <memory>
#include <mutex>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

namespace azo
{

	namespace
	{

		constexpr std::size_t ThreadRingBytes = 1u << 20;

		// Reclaimed only after its thread exits and its records are drained.
		struct thread_ring
		{
			explicit thread_ring(std::size_t bytes) : ring(bytes) {}

			spsc_byte_ring ring;
			std::atomic<bool> producerGone{ false };
		};

		struct registered_ring
		{
			spsc_byte_ring * ring			 = nullptr;
			std::atomic<bool> * producerGone = nullptr;
		};

		void format_line(const log_message & message, std::string & out)
		{
			const auto seconds = static_cast<std::time_t>(message.wallNanos / 1'000'000'000);
			const auto millis  = static_cast<int>((message.wallNanos / 1'000'000) % 1000);
			std::tm local{};
#ifdef _WIN32
			localtime_s(&local, &seconds);
#else
			localtime_r(&seconds, &local);
#endif

			out.clear();
			fmt::format_to(std::back_inserter(out),
				"{:02}:{:02}:{:02}.{:03} [{}] [{}] {} ({}:{})\n",
				local.tm_hour,
				local.tm_min,
				local.tm_sec,
				millis,
				ToString(message.level),
				message.category,
				message.text,
				message.file,
				message.line);
		}

		class backend
		{
		public:
			void start()
			{
				std::scoped_lock lock(m_mutex);

				if (m_running.load(std::memory_order_acquire))
				{
					return;
				}

				tsc_clock::calibrate();
				if (m_sinks.empty())
				{
					m_sinks.push_back(std::make_unique<console_sink>());
				}

				m_running.store(true, std::memory_order_release);
				m_thread = std::thread(
					[this]
					{
						run();
					});
			}

			void stop()
			{
				if (!m_running.exchange(false, std::memory_order_acq_rel))
				{
					return;
				}

				if (m_thread.joinable())
				{
					m_thread.join();
				}

				finalize_stop();
			}

			// Separate so tests can drain and flush without the backend thread.
			void finalize_stop()
			{
				azo::vector<spsc_byte_ring *> rings;
				azo::vector<i_log_sink *> sinks;
				drainAndFlush(rings, sinks);
				// Complete flushes left pending at stop (including fatal logs at shutdown).
				m_flushCompleted.store(m_flushRequest.load(std::memory_order_acquire), std::memory_order_release);
			}

			bool stop_completes_pending_flush_for_test()
			{
				const std::uint64_t ticket = m_flushRequest.fetch_add(1, std::memory_order_acq_rel) + 1;
				finalize_stop();

				return m_flushCompleted.load(std::memory_order_acquire) >= ticket;
			}

			void flush()
			{
				if (!m_running.load(std::memory_order_acquire))
				{
					return;
				}

				AZO_PROFILE_ZONE("Log flush wait");
				const std::uint64_t ticket = m_flushRequest.fetch_add(1, std::memory_order_acq_rel) + 1;
				while (m_flushCompleted.load(std::memory_order_acquire) < ticket)
				{
					// A ticket taken after finalize_stop never completes. Stop waiting once the backend stops.
					if (!m_running.load(std::memory_order_acquire) && m_flushCompleted.load(std::memory_order_acquire) < ticket)
					{
						return;
					}

					std::this_thread::sleep_for(std::chrono::microseconds(50));
				}
			}

			registered_ring register_thread_ring()
			{
				auto tr = std::make_unique<thread_ring>(ThreadRingBytes);
				const registered_ring reg
				{
					.ring		  = &tr->ring,
					.producerGone = &tr->producerGone,
				};
				std::scoped_lock lock(m_mutex);
				m_rings.push_back(std::move(tr));

				return reg;
			}

			void add_sink(std::unique_ptr<i_log_sink> sink)
			{
				std::scoped_lock lock(m_mutex);
				m_sinks.push_back(std::move(sink));
			}

			std::unique_ptr<i_log_sink> remove_sink(const i_log_sink & sink)
			{
				std::unique_ptr<i_log_sink> removed;
				{
					std::scoped_lock lock(m_mutex);
					const auto at = std::ranges::find_if(m_sinks,
						[&sink](const std::unique_ptr<i_log_sink> & entry)
						{
							return entry.get() == &sink;
						});
					if (at == m_sinks.end())
					{
						return nullptr;
					}

					removed = std::move(*at);
					m_sinks.erase(at);
				}

				// Only a running pass can still hold this sink. Wait for it.
				const std::uint64_t pass = m_pass.load(std::memory_order_acquire);
				if ((pass & 1U) != 0)
				{
					m_pass.wait(pass, std::memory_order_acquire);
				}

				return removed;
			}

			void note_dropped() AZO_NOEXCEPT
			{
				m_dropped.fetch_add(1, std::memory_order_relaxed);
			}

			[[nodiscard]] std::uint64_t dropped_count() const AZO_NOEXCEPT
			{
				return m_dropped.load(std::memory_order_relaxed);
			}

			[[nodiscard]] std::size_t thread_ring_count()
			{
				std::scoped_lock lock(m_mutex);

				return m_rings.size();
			}

		private:
			void snapshot(azo::vector<spsc_byte_ring *> & rings, azo::vector<i_log_sink *> & sinks)
			{
				std::scoped_lock lock(m_mutex);
				// Reclaim only drained rings of exited threads.
				azo::erase_if(m_rings,
					[](const std::unique_ptr<thread_ring> & tr)
					{
						return tr->producerGone.load(std::memory_order_acquire) && tr->ring.begin_read().empty();
					});
				rings.clear();
				rings.reserve(m_rings.size());
				for (const auto & tr : m_rings)
				{
					rings.push_back(&tr->ring);
				}

				sinks.clear();
				sinks.reserve(m_sinks.size());
				for (const auto & sink : m_sinks)
				{
					sinks.push_back(sink.get());
				}
			}

			// Processes the oldest record across all rings.
			bool drainStep(const azo::vector<spsc_byte_ring *> & rings, const azo::vector<i_log_sink *> & sinks)
			{
				spsc_byte_ring * best = nullptr;
				std::uint64_t bestTsc = 0;
				std::span<const std::byte> bestRecord;
				for (spsc_byte_ring * ring : rings)
				{
					const std::span<const std::byte> record = ring->begin_read();
					if (record.empty())
					{
						continue;
					}

					detail_log::record_header header{};
					std::memcpy(&header, record.data(), sizeof(header));
					if (best == nullptr || header.tsc < bestTsc)
					{
						best	   = ring;
						bestTsc	   = header.tsc;
						bestRecord = record;
					}
				}

				if (best == nullptr)
				{
					return false;
				}

				processRecord(bestRecord, sinks);
				best->end_read();

				return true;
			}

			void processRecord(std::span<const std::byte> record, const azo::vector<i_log_sink *> & sinks)
			{
				detail_log::record_header header{};
				std::memcpy(&header, record.data(), sizeof(header));
				const auto payload = record.subspan(sizeof(header));

				m_scratch.clear();
				detail_log::record_info info{};
#if AZOTH_COMPILER_EXCEPTIONS
				try
				{
					header.decode(payload, m_scratch, info);
				}
				catch (const std::exception & e)
				{
					// Formats are checked at compile time. A dynamic width or custom formatter can still fail.
					m_scratch.clear();
					m_scratch.append("[log format error] ");
					m_scratch.append(e.what());
				}
#else
				header.decode(payload, m_scratch, info);
#endif

				const log_message message
				{
					.level	   = info.level,
					.category  = info.category,
					.wallNanos = tsc_clock::to_wall_nanos(header.tsc),
					.file	   = info.file,
					.line	   = info.line,
					.text	   = std::string_view(m_scratch),
				};
				for (i_log_sink * sink : sinks)
				{
					sink->write(message);
				}
#ifdef AZOTH_CONFIG_ENABLE_TRACY
	#ifdef TRACY_ON_DEMAND
				if (AZO_PROFILE_IS_CONNECTED)
	#endif
				{
					publishToProfiler(info);
				}
#endif
			}

#ifdef AZOTH_CONFIG_ENABLE_TRACY
			void publishToProfiler(const detail_log::record_info & info)
			{
				m_profileLine.clear();
				m_profileLine.push_back('[');
				m_profileLine.append(info.category != nullptr ? info.category : "?");
				m_profileLine.append("] ");
				m_profileLine.append(m_scratch);
				// Tracy rejects a message of 65535 bytes or more.
				const std::size_t size = std::min<std::size_t>(m_profileLine.size(), 0xFFFEu);
				switch (info.level)
				{
				case log_level::eTrace:	  AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_TRACE, 0x808080u, m_profileLine.data(), size); break;
				case log_level::eDebug:	  AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_DEBUG, 0x4C8CE0u, m_profileLine.data(), size); break;
				case log_level::eInfo:	  AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_INFO, 0xC8C8C8u, m_profileLine.data(), size); break;
				case log_level::eWarning: AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_WARNING, 0xF2A33Cu, m_profileLine.data(), size); break;
				case log_level::eError:	  AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_ERROR, 0xE0563Bu, m_profileLine.data(), size); break;
				case log_level::eFatal:	  AZO_PROFILE_LOG(AZO_PROFILE_SEVERITY_FATAL, 0xFF2020u, m_profileLine.data(), size); break;
				case log_level::eOff:	  break;
				}
			}
#endif

			std::size_t drainPass(azo::vector<spsc_byte_ring *> & rings, azo::vector<i_log_sink *> & sinks)
			{
				m_pass.fetch_add(1, std::memory_order_acq_rel);
				snapshot(rings, sinks);
				std::size_t drained = 0;
				while (drained < RecordsPerPass && drainStep(rings, sinks))
				{
					++drained;
				}

				endPass();

				return drained;
			}

			void endPass() AZO_NOEXCEPT
			{
				m_pass.fetch_add(1, std::memory_order_release);
				m_pass.notify_all();
			}

			void drainAndFlush(azo::vector<spsc_byte_ring *> & rings, azo::vector<i_log_sink *> & sinks)
			{
				AZO_PROFILE_ZONE("Log drain and flush");
				while (drainPass(rings, sinks) == RecordsPerPass)
				{
				}

				m_pass.fetch_add(1, std::memory_order_acq_rel);
				snapshot(rings, sinks);
				for (i_log_sink * sink : sinks)
				{
					sink->flush();
				}

				endPass();
			}

			void run()
			{
				AZO_PROFILE_SET_THREAD_NAME_HINT("Azoth Log", AZO_PROFILE_THREAD_GROUP_SERVICE);
				AZO_PROFILE_PLOT_CONFIG("Log records drained", AZO_PROFILE_PLOT_FORMAT_NUMBER, true, true, 0xC8C8C8u);
				AZO_PROFILE_PLOT_CONFIG("Log records dropped", AZO_PROFILE_PLOT_FORMAT_NUMBER, true, true, 0xE0563Bu);
				azo::vector<spsc_byte_ring *> rings;
				azo::vector<i_log_sink *> sinks;
				std::size_t plottedDrained	 = 0;
				std::uint64_t plottedDropped = 0;
				while (m_running.load(std::memory_order_acquire))
				{
					const std::size_t drained = drainPass(rings, sinks);
					const bool drainedAny	  = drained != 0;

					if (drained != plottedDrained)
					{
						plottedDrained = drained;
						AZO_PROFILE_PLOT("Log records drained", drained);
					}

					if (const std::uint64_t dropped = m_dropped.load(std::memory_order_relaxed); dropped != plottedDropped)
					{
						plottedDropped = dropped;
						AZO_PROFILE_PLOT("Log records dropped", dropped);
					}

					const std::uint64_t request = m_flushRequest.load(std::memory_order_acquire);
					if (request > m_flushCompleted.load(std::memory_order_relaxed))
					{
						drainAndFlush(rings, sinks);
						m_flushCompleted.store(request, std::memory_order_release);
					}
					else if (!drainedAny)
					{
						std::this_thread::sleep_for(std::chrono::microseconds(200));
					}
				}
			}

			// Limits a remover's wait and the age of a sink snapshot under sustained logging.
			static constexpr std::size_t RecordsPerPass = 256;

			azo::spin_lock m_mutex;
			// Odd while the backend writes through a sink snapshot.
			std::atomic<std::uint64_t> m_pass{ 0 };
			std::atomic<bool> m_running{ false };
			std::thread m_thread;
			azo::vector<std::unique_ptr<thread_ring>> m_rings;
			azo::vector<std::unique_ptr<i_log_sink>> m_sinks;
			std::string m_scratch;
#ifdef AZOTH_CONFIG_ENABLE_TRACY
			std::string m_profileLine;
#endif
			std::atomic<std::uint64_t> m_dropped{ 0 };

			// One drain and flush completes every request up to the sampled ticket.
			std::atomic<std::uint64_t> m_flushRequest{ 0 };
			std::atomic<std::uint64_t> m_flushCompleted{ 0 };
		};

		backend & backend_instance() AZO_NOEXCEPT
		{
			static backend s_Instance;

			return s_Instance;
		}

		struct category_list
		{
			azo::spin_lock lock;
			detail_log::log_category_registrar * head = nullptr;
		};

		// Constant initialized and trivially destroyed so static registrars can always use it.
		constinit category_list g_Categories;

	} // namespace

	void i_log_sink::flush() {}

	void console_sink::write(const log_message & message)
	{
		format_line(message, m_line);
		std::fwrite(m_line.data(), 1, m_line.size(), stderr);
	}

	void console_sink::flush()
	{
		std::fflush(stderr);
	}

	file_sink::file_sink(c_string path) : m_file(std::fopen(path, "ab"))
	{
		if (m_file == nullptr)
		{
			// A failed sink cannot log so report on stderr. is_open exposes it too.
			std::println(stderr, "azoth log: file_sink could not open '{}' for append; file logging is disabled", path != nullptr ? path : "(null)");
		}
	}

	file_sink::~file_sink()
	{
		if (m_file != nullptr)
		{
			std::fclose(m_file); // NOLINT(cppcoreguidelines-owning-memory): the sink owns this FILE.
		}
	}

	void file_sink::write(const log_message & message)
	{
		if (m_file == nullptr)
		{
			return;
		}

		format_line(message, m_line);
		std::fwrite(m_line.data(), 1, m_line.size(), m_file);
	}

	void file_sink::flush()
	{
		if (m_file != nullptr)
		{
			std::fflush(m_file);
		}
	}

	bool file_sink::is_open() const AZO_NOEXCEPT
	{
		return m_file != nullptr;
	}

	namespace detail_log
	{
		// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables): any thread may move the floor at runtime.
		constinit std::atomic<log_level> g_GlobalLevel{ log_level::eTrace };

		namespace
		{
			// Marks this thread's ring reclaimable at thread exit.
			struct ring_reclaimer
			{
				ring_reclaimer()								   = default;
				ring_reclaimer(const ring_reclaimer &)			   = delete;
				ring_reclaimer & operator=(const ring_reclaimer &) = delete;
				ring_reclaimer(ring_reclaimer &&)				   = delete;
				ring_reclaimer & operator=(ring_reclaimer &&)	   = delete;

				std::atomic<bool> * producerGone = nullptr;

				~ring_reclaimer()
				{
					if (producerGone != nullptr)
					{
						producerGone->store(true, std::memory_order_release);
					}
				}
			};
		} // namespace

		spsc_byte_ring * get_thread_ring()
		{
			thread_local spsc_byte_ring * t_Ring = nullptr;
			if (t_Ring == nullptr) [[unlikely]]
			{
				const registered_ring reg = backend_instance().register_thread_ring();
				t_Ring					  = reg.ring;
				// Marks the ring reclaimable at thread exit.
				thread_local ring_reclaimer t_Reclaimer;
				t_Reclaimer.producerGone = reg.producerGone;
			}

			return t_Ring;
		}

		void note_dropped() AZO_NOEXCEPT
		{
			backend_instance().note_dropped();
		}

		log_category_registrar::log_category_registrar(log_category & category) AZO_NOEXCEPT : m_category(&category)
		{
			const std::scoped_lock lock(g_Categories.lock);
			m_next = g_Categories.head;
			if (m_next != nullptr)
			{
				m_next->m_previous = this;
			}

			g_Categories.head = this;
		}

		log_category_registrar::~log_category_registrar()
		{
			const std::scoped_lock lock(g_Categories.lock);

			if (m_previous != nullptr)
			{
				m_previous->m_next = m_next;
			}
			else
			{
				g_Categories.head = m_next;
			}

			if (m_next != nullptr)
			{
				m_next->m_previous = m_previous;
			}
		}

		log_category & log_category_registrar::get_category() const AZO_NOEXCEPT
		{
			return *m_category;
		}

		const log_category_registrar * log_category_registrar::get_next() const AZO_NOEXCEPT
		{
			return m_next;
		}

	} // namespace detail_log

	namespace log
	{

		void start_backend()
		{
			backend_instance().start();
		}

		void stop_backend()
		{
			backend_instance().stop();
		}

		void Flush()
		{
			backend_instance().flush();
		}

		std::size_t thread_ring_count_for_test()
		{
			return backend_instance().thread_ring_count();
		}

		void add_sink(std::unique_ptr<i_log_sink> sink)
		{
			backend_instance().add_sink(std::move(sink));
		}

		std::unique_ptr<i_log_sink> remove_sink(const i_log_sink & sink)
		{
			return backend_instance().remove_sink(sink);
		}

		void set_global_level(log_level level)
		{
			detail_log::global_level().store(level, std::memory_order_relaxed);
		}

		log_level global_level() AZO_NOEXCEPT
		{
			return detail_log::global_level().load(std::memory_order_relaxed);
		}

		azo::vector<category_info> categories()
		{
			azo::vector<category_info> out;
			{
				const std::scoped_lock lock(g_Categories.lock);

				for (const detail_log::log_category_registrar * node = g_Categories.head; node != nullptr; node = node->get_next())
				{
					const log_category & category = node->get_category();
					out.push_back(category_info{
						.name  = std::string(category.name),
						.level = category.level.load(std::memory_order_relaxed),
					});
				}
			}

			std::ranges::sort(out,
				[](const category_info & a, const category_info & b)
				{
					return a.name < b.name;
				});
			const auto duplicates = std::ranges::unique(out,
				[](const category_info & a, const category_info & b)
				{
					return a.name == b.name;
				});
			out.erase(duplicates.begin(), duplicates.end());

			return out;
		}

		bool set_category_level(std::string_view name, log_level level)
		{
			const std::scoped_lock lock(g_Categories.lock);
			bool found = false;
			for (const detail_log::log_category_registrar * node = g_Categories.head; node != nullptr; node = node->get_next())
			{
				log_category & category = node->get_category();
				if (name == std::string_view(category.name))
				{
					category.level.store(level, std::memory_order_relaxed);
					found = true;
				}
			}

			return found;
		}

		void set_category_level(log_category & category, log_level level)
		{
			category.level.store(level, std::memory_order_relaxed);
		}

		std::uint64_t dropped_count()
		{
			return backend_instance().dropped_count();
		}

		bool stop_completes_pending_flush_for_test()
		{
			return backend_instance().stop_completes_pending_flush_for_test();
		}

	} // namespace log

} // namespace azo
