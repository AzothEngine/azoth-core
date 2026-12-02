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
#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/diagnostics/log.hpp"
#include "azoth/core/diagnostics/log_sink.hpp"
#include "azoth/core/diagnostics/log_sinks.hpp"
#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/c_string.hpp"
#include "azoth/core/stl/spsc_ring.hpp"
#include "azoth/core/stl/vector.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <future>
#include <iterator>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

	AZO_LOG_CATEGORY(LogTest, eTrace);

	class capturing_sink final : public azo::i_log_sink
	{
	public:
		void write(const azo::log_message & message) override
		{
			std::scoped_lock lock(m_mutex);
			m_lines.emplace_back(message.text);
			m_lastFile = message.file;
			m_lastLine = message.line;
		}

		[[nodiscard]] azo::vector<std::string> lines()
		{
			std::scoped_lock lock(m_mutex);

			return m_lines;
		}

		[[nodiscard]] std::string last_file()
		{
			std::scoped_lock lock(m_mutex);

			return m_lastFile != nullptr ? m_lastFile : "";
		}

		[[nodiscard]] std::uint32_t last_line()
		{
			std::scoped_lock lock(m_mutex);

			return m_lastLine;
		}

	private:
		std::mutex m_mutex;
		azo::vector<std::string> m_lines;
		azo::c_string m_lastFile = nullptr;
		std::uint32_t m_lastLine = 0;
	};

	capturing_sink * g_Sink = nullptr;

	class logging_environment : public testing::Environment
	{
	public:
		void SetUp() override
		{
			auto sink = std::make_unique<capturing_sink>();
			g_Sink	  = sink.get();
			azo::log::add_sink(std::move(sink));
			azo::log::start_backend();
		}

		void TearDown() override
		{
			azo::log::stop_backend();
		}
	};

	// NOLINTNEXTLINE(bugprone-throwing-static-initialization,cppcoreguidelines-owning-memory): gtest owns the environment and a throw aborts startup.
	const testing::Environment * g_LoggingEnv = testing::AddGlobalTestEnvironment(new logging_environment);

	// Trivially copyable but its text must still be copied.
	struct custom_view
	{
		const char * data = nullptr;
		std::size_t size  = 0;

		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): tests implicit view promotion.
		operator std::string_view() const AZO_NOEXCEPT
		{
			return { data, size };
		}
	};

} // namespace

TEST(Logging, FormatsScalarArgumentsOnTheBackend)
{
	AZO_LOG_INFO(LogTest, "pos={} hp={}", 7, 3.5);
	azo::log::Flush();
	const azo::vector<std::string> lines = g_Sink->lines();
	ASSERT_FALSE(lines.empty());
	EXPECT_EQ(lines.back(), "pos=7 hp=3.5");
}

TEST(Logging, CopiesStringArguments)
{
	const std::string name = "azoth";
	AZO_LOG_INFO(LogTest, "hello {}", name);
	azo::log::Flush();
	EXPECT_EQ(g_Sink->lines().back(), "hello azoth");
}

TEST(Logging, BothFrontendsDropOversizedRecords)
{
	const auto droppedBefore = azo::log::dropped_count();
	const auto linesBefore	 = g_Sink->lines().size();
	const std::string text(1u << 20, 'x');
	AZO_LOG_INFO(LogTest, "{}", text);
	azo::log::info(LogTest, "{}", text);
	azo::log::Flush();
	EXPECT_EQ(azo::log::dropped_count(), droppedBefore + 2);
	EXPECT_EQ(g_Sink->lines().size(), linesBefore);
	AZO_LOG_INFO(LogTest, "after oversized record");
	azo::log::Flush();
	EXPECT_EQ(g_Sink->lines().back(), "after oversized record");
}

TEST(Logging, DisabledMacroLeavesArgumentsUnevaluated)
{
	azo::log::set_category_level(LogTest, azo::log_level::eError);
	int evaluations = 0;
	AZO_LOG_INFO(LogTest, "{}", ++evaluations);
	EXPECT_EQ(evaluations, 0);
	azo::log::set_category_level(LogTest, azo::log_level::eTrace);
}

// Queued text must outlive the caller's buffer.
TEST(Logging, DeepCopiesCustomStringViewArguments)
{
	{
		auto backing = std::make_unique<azo::array<char, 6>>();
		std::memcpy(backing->data(), "danger", backing->size());
		const custom_view view
		{
			.data = backing->data(),
			.size = backing->size(),
		};
		AZO_LOG_INFO(LogTest, "value {}", view);
	} // frees backing before the flush

	azo::log::Flush();
	EXPECT_EQ(g_Sink->lines().back(), "value danger");
}

TEST(Logging, ReclaimsRingsOfExitedThreads)
{
	azo::log::Flush();
	const std::size_t baseline = azo::log::thread_ring_count_for_test();

	constexpr int workers = 16;
	for (int i = 0; i < workers; ++i)
	{
		std::thread worker(
			[]
			{
				AZO_LOG_INFO(LogTest, "from a short-lived worker {}", 1);
			});
		worker.join(); // thread exit marks its ring reclaimable
	}

	azo::log::Flush(); // the backend reclaims drained rings

	const std::size_t after = azo::log::thread_ring_count_for_test();
	// Without reclamation after would be baseline + workers.
	EXPECT_LE(after, baseline + 2);
}

TEST(Logging, FileSinkReportsOpenFailure)
{
	// The directory does not exist.
	const azo::file_sink sink("/no_such_dir_azoth_zzz/does_not_exist.log");
	EXPECT_FALSE(sink.is_open());
}

TEST(Logging, RespectsCategoryLevel)
{
	azo::log::set_category_level(LogTest, azo::log_level::eError);
	const std::size_t before = g_Sink->lines().size();

	AZO_LOG_INFO(LogTest, "filtered");
	AZO_LOG_ERROR(LogTest, "kept");
	azo::log::Flush();

	const azo::vector<std::string> lines = g_Sink->lines();
	ASSERT_EQ(lines.size(), before + 1);
	EXPECT_EQ(lines.back(), "kept");

	azo::log::set_category_level(LogTest, azo::log_level::eTrace);
}

TEST(Logging, GlobalFloorOverridesCategory)
{
	azo::log::set_global_level(azo::log_level::eError);
	const std::size_t before = g_Sink->lines().size();

	AZO_LOG_INFO(LogTest, "below the floor");
	azo::log::Flush();
	EXPECT_EQ(g_Sink->lines().size(), before);

	azo::log::set_global_level(azo::log_level::eTrace);
}

TEST(Logging, FileSinkWritesFormattedLines)
{
	const char * path = "azoth_filesink_test.log";
	std::remove(path);
	azo::log::add_sink(std::make_unique<azo::file_sink>(path));

	AZO_LOG_INFO(LogTest, "file sink {}", 12);
	azo::log::Flush();

	std::ifstream input(path);
	const std::string contents((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
	input.close();
	std::remove(path);

	EXPECT_NE(contents.find("file sink 12"), std::string::npos);
}

TEST(Logging, FatalFlushesWithoutAnExplicitFlush)
{
	const std::size_t before = g_Sink->lines().size();
	AZO_LOG_FATAL(LogTest, "fatal {}", 7); // The macro flushes itself.
	const azo::vector<std::string> lines = g_Sink->lines();
	ASSERT_EQ(lines.size(), before + 1);
	EXPECT_EQ(lines.back(), "fatal 7");
}

TEST(Logging, FunctionApiFormatsArguments)
{
	azo::log::info(LogTest, "func {} {}", 1, 2.5);
	azo::log::Flush();
	EXPECT_EQ(g_Sink->lines().back(), "func 1 2.5");
}

TEST(Logging, FunctionApiCapturesSourceLocation)
{
	azo::log::warning(LogTest, "located");
	azo::log::Flush();
	EXPECT_NE(g_Sink->last_file().find("log_tests.cpp"), std::string::npos);
	EXPECT_GT(g_Sink->last_line(), 0u);
}

TEST(Logging, FunctionApiRespectsLevel)
{
	azo::log::set_category_level(LogTest, azo::log_level::eError);
	const std::size_t before = g_Sink->lines().size();

	azo::log::info(LogTest, "filtered out");
	azo::log::error(LogTest, "kept");
	azo::log::Flush();

	const azo::vector<std::string> lines = g_Sink->lines();
	ASSERT_EQ(lines.size(), before + 1);
	EXPECT_EQ(lines.back(), "kept");

	azo::log::set_category_level(LogTest, azo::log_level::eTrace);
}

TEST(Logging, FormatsPlainMessageWithNoArguments)
{
	AZO_LOG_INFO(LogTest, "a plain message with no placeholders");
	azo::log::Flush();
	EXPECT_EQ(g_Sink->lines().back(), "a plain message with no placeholders");
}

TEST(Logging, PromotesCharPointerAndStringView)
{
	const char * const cstr		= "cptr";
	const std::string_view view = "svview";
	AZO_LOG_INFO(LogTest, "{} {}", cstr, view);
	azo::log::Flush();
	EXPECT_EQ(g_Sink->lines().back(), "cptr svview");
}

TEST(Logging, ConcurrentLoggingFromManyThreads)
{
	azo::log::set_category_level(LogTest, azo::log_level::eTrace);
	azo::log::set_global_level(azo::log_level::eTrace);
	azo::log::Flush(); // Drain pending records so the baseline is stable.
	const std::size_t before = g_Sink->lines().size();

	constexpr int threadCount = 4;
	constexpr int perThread	  = 250;
	azo::vector<std::thread> producers;
	producers.reserve(threadCount);
	for (int t = 0; t < threadCount; ++t)
	{
		producers.emplace_back(
			[t]
			{
				for (int i = 0; i < perThread; ++i)
				{
					AZO_LOG_INFO(LogTest, "thread {} line {}", t, i);
				}
			});
	}

	for (std::thread & producer : producers)
	{
		producer.join();
	}

	azo::log::Flush();

	EXPECT_EQ(g_Sink->lines().size(), before + static_cast<std::size_t>(threadCount * perThread));
}

TEST(LogCategories, ListsDeclaredCategoriesAndSetsThemByName)
{
	const auto find = [](std::string_view name) -> std::optional<azo::log_level>
	{
		for (const azo::log::category_info & info : azo::log::categories())
		{
			if (info.name == name)
			{
				return info.level;
			}
		}

		return std::nullopt;
	};

	ASSERT_EQ(find("LogTest"), azo::log_level::eTrace);
	EXPECT_TRUE(azo::log::set_category_level("LogTest", azo::log_level::eWarning));
	EXPECT_EQ(LogTest.level.load(), azo::log_level::eWarning);
	EXPECT_EQ(find("LogTest"), azo::log_level::eWarning);
	EXPECT_FALSE(azo::log::set_category_level("NoSuchCategory", azo::log_level::eError));
	azo::log::set_category_level(LogTest, azo::log_level::eTrace);

	azo::log::set_global_level(azo::log_level::eError);
	EXPECT_EQ(azo::log::global_level(), azo::log_level::eError);
	azo::log::set_global_level(azo::log_level::eTrace);
}

TEST(LogCategories, ARegistrarListsItsCategoryOnlyWhileItLives)
{
	const auto listed = []
	{
		return std::ranges::any_of(azo::log::categories(),
			[](const azo::log::category_info & info)
			{
				return info.name == "ScopedLogTest";
			});
	};

	{
		azo::log_category scoped
		{
			.name  = "ScopedLogTest",
			.level = azo::log_level::eInfo,
		};
		const azo::detail_log::log_category_registrar registrar{ scoped };
		EXPECT_TRUE(listed());
	}

	EXPECT_FALSE(listed());
}

// Registrars run during static initialization where nothing can catch an exception.
static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_constructible_v<azo::detail_log::log_category_registrar, azo::log_category &>);

TEST(LogCategories, RemovingARegistrarKeepsTheOthersListed)
{
	const auto listed = [](std::string_view name)
	{
		return std::ranges::any_of(azo::log::categories(),
			[name](const azo::log::category_info & info)
			{
				return info.name == name;
			});
	};

	azo::log_category first
	{
		.name  = "FirstLogTest",
		.level = azo::log_level::eInfo,
	};

	azo::log_category middle
	{
		.name  = "MiddleLogTest",
		.level = azo::log_level::eInfo,
	};

	azo::log_category last
	{
		.name  = "LastLogTest",
		.level = azo::log_level::eInfo,
	};
	const azo::detail_log::log_category_registrar firstRegistrar{ first };
	std::optional<azo::detail_log::log_category_registrar> middleRegistrar{ std::in_place, middle };
	const azo::detail_log::log_category_registrar lastRegistrar{ last };

	middleRegistrar.reset();
	EXPECT_TRUE(listed("FirstLogTest"));
	EXPECT_FALSE(listed("MiddleLogTest"));
	EXPECT_TRUE(listed("LastLogTest"));
	EXPECT_TRUE(azo::log::set_category_level("LastLogTest", azo::log_level::eError));
	EXPECT_EQ(last.level.load(), azo::log_level::eError);
}

namespace
{
	// Holds the backend in write until the test releases it.
	class blocking_sink final : public azo::i_log_sink
	{
	public:
		void write(const azo::log_message & /*message*/) override
		{
			std::unique_lock lock(m_mutex);
			inWrite.store(true);
			entered.store(true);
			m_releasedSignal.wait(lock,
				[this]
				{
					return m_released;
				});
			writes.fetch_add(1);
			inWrite.store(false);
		}

		void release()
		{
			{
				const std::scoped_lock lock(m_mutex);
				m_released = true;
			}

			m_releasedSignal.notify_all();
		}

		std::atomic<bool> inWrite{ false };
		std::atomic<bool> entered{ false };
		std::atomic<int> writes{ 0 };

	private:
		std::mutex m_mutex;
		std::condition_variable m_releasedSignal;
		bool m_released = false;
	};
} // namespace

TEST(LogSinks, RemoveSinkReturnsOnlyOnceTheBackendIsDoneWithIt)
{
	for (int round = 0; round < 5; ++round)
	{
		auto owned				   = std::make_unique<blocking_sink>();
		blocking_sink * const sink = owned.get();
		std::atomic<bool> stop	   = false;
		std::atomic<bool> overran  = false;
		const auto deadline		   = std::chrono::steady_clock::now() + std::chrono::seconds(10);
		azo::log::add_sink(std::move(owned));
		std::thread producer(
			[&stop, &overran, deadline]
			{
				while (!stop.load())
				{
					if (std::chrono::steady_clock::now() >= deadline)
					{
						overran.store(true);
						return;
					}

					AZO_LOG_INFO(LogTest, "sink removal round");
				}
			});

		while (!sink->entered.load() && std::chrono::steady_clock::now() < deadline)
		{
			std::this_thread::yield();
		}

		EXPECT_TRUE(sink->entered.load()) << "the backend never wrote to the sink, round " << round;

		std::future<std::pair<std::unique_ptr<azo::i_log_sink>, bool>> removal = std::async(std::launch::async,
			[sink]
			{
				std::unique_ptr<azo::i_log_sink> removed = azo::log::remove_sink(*sink);
				return std::pair{ std::move(removed), sink->inWrite.load() };
			});
		EXPECT_EQ(removal.wait_for(std::chrono::milliseconds(20)), std::future_status::timeout)
			<< "remove_sink returned while the backend was held in write, round " << round;
		sink->release();
		const bool prompt = removal.wait_until(deadline) == std::future_status::ready;
		stop.store(true);
		producer.join();
		EXPECT_FALSE(overran.load()) << "logging ran past the round deadline, round " << round;
		EXPECT_TRUE(prompt) << "remove_sink waited out sustained logging, round " << round;

		auto [removed, writingAtReturn] = removal.get();
		ASSERT_EQ(removed.get(), sink);
		EXPECT_FALSE(writingAtReturn) << "remove_sink returned while the backend was still writing, round " << round;
		const int writesAtRemove = sink->writes.load();
		azo::log::Flush();
		EXPECT_EQ(sink->writes.load(), writesAtRemove);
		EXPECT_EQ(azo::log::remove_sink(*sink), nullptr);
	}
}

TEST(LoggingFlushRace, StopCompletesAPendingFlush)
{
	azo::log::stop_backend();
	EXPECT_TRUE(azo::log::stop_completes_pending_flush_for_test())
		<< "stop_backend must complete a flush requested but not yet processed, or a fatal log at shutdown hangs";
}

TEST(LogSerialization, EncodedSizeMatchesType)
{
	EXPECT_EQ(azo::detail_log::encoded_size(3), sizeof(int));
	EXPECT_EQ(azo::detail_log::encoded_size(3.5), sizeof(double));
	const std::string_view text = "hello";
	EXPECT_EQ(azo::detail_log::encoded_size(text), sizeof(std::uint32_t) + text.size());
}

TEST(LogSerialization, RecordSizeRejectsOverflowAndCapacityExhaustion)
{
	constexpr auto maximum = std::numeric_limits<std::size_t>::max();
	EXPECT_EQ(azo::detail_log::encoded_string_size(maximum), maximum);
	EXPECT_EQ(azo::detail_log::encoded_string_size(maximum - sizeof(std::uint32_t)), maximum);
	EXPECT_EQ(azo::detail_log::encoded_record_size(maximum, maximum), 0u);
	EXPECT_EQ(azo::detail_log::encoded_record_size(std::numeric_limits<std::uint32_t>::max(), maximum), 0u);
	const std::string_view text = "12345678";
	EXPECT_EQ(azo::detail_log::encoded_record_size(16, 32, std::uint32_t{ 7 }, text), 32u);
	EXPECT_EQ(azo::detail_log::encoded_record_size(16, 31, std::uint32_t{ 7 }, text), 0u);
	EXPECT_EQ(azo::detail_log::encoded_record_size(64, 32), 0u);
}

TEST(LogSerialization, WriteAndReadArgRoundTrip)
{
	azo::array<std::byte, 256> buffer{};
	std::span<std::byte> writeCursor = buffer;
	writeCursor						 = azo::detail_log::write_arg(writeCursor, 7);
	writeCursor						 = azo::detail_log::write_arg(writeCursor, 2.5);
	const std::string_view text		 = "log arg";
	writeCursor						 = azo::detail_log::write_arg(writeCursor, text);

	std::span<const std::byte> readCursor = buffer;
	int intValue						  = 0;
	double doubleValue					  = 0.0;
	std::string_view viewValue;
	readCursor = azo::detail_log::read_arg(readCursor, intValue);
	readCursor = azo::detail_log::read_arg(readCursor, doubleValue);
	readCursor = azo::detail_log::read_arg(readCursor, viewValue);

	EXPECT_EQ(intValue, 7);
	EXPECT_DOUBLE_EQ(doubleValue, 2.5);
	EXPECT_EQ(viewValue, "log arg");
	EXPECT_EQ(readCursor.data(), writeCursor.data());
	EXPECT_EQ(readCursor.size(), writeCursor.size());
}

TEST(LogSerialization, EmptyStringRoundTrip)
{
	azo::array<std::byte, sizeof(std::uint32_t)> buffer{};
	const auto remainingWrite = azo::detail_log::write_arg(std::span{ buffer }, std::string_view{});
	std::string_view decoded;
	const auto remainingRead = azo::detail_log::read_arg(std::span<const std::byte>{ buffer }, decoded);
	EXPECT_TRUE(decoded.empty());
	EXPECT_TRUE(remainingWrite.empty());
	EXPECT_TRUE(remainingRead.empty());
}

TEST(LogSerialization, RejectsOversizedRecordsWithoutPublishing)
{
	azo::spsc_byte_ring ring(64);
	const std::string text(24, 'x');
	const std::string_view view(text);
	EXPECT_TRUE(azo::detail_log::reserve_record<azo::detail_log::macro_record>(ring, view, view).empty());
	using oversized_header = azo::array<std::byte, 128>;
	EXPECT_TRUE(azo::detail_log::reserve_record<oversized_header>(ring).empty());
	EXPECT_TRUE(ring.begin_read().empty());
	const auto bytes = azo::detail_log::reserve_record<azo::detail_log::macro_record>(ring, view);
	ASSERT_FALSE(bytes.empty());
	EXPECT_EQ(bytes.size(), sizeof(azo::detail_log::macro_record) + sizeof(std::uint32_t) + text.size());
}

TEST(LogSerialization, PromoteNormalizesStringLikeTypes)
{
	static_assert(std::is_same_v<decltype(azo::detail_log::promote("literal")), std::string_view>);
	const std::string owned = "str";
	static_assert(std::is_same_v<decltype(azo::detail_log::promote(owned)), std::string_view>);
	static_assert(std::is_same_v<decltype(azo::detail_log::promote(3)), int>);
	EXPECT_EQ(azo::detail_log::promote(std::string("abc")), std::string_view("abc"));
}

TEST(LogSerialization, PromotesReferenceQualifiedStringViews)
{
	struct lvalue_view
	{
		std::string_view text;

		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): tests implicit lvalue conversion.
		operator std::string_view() & AZO_NOEXCEPT
		{
			return std::exchange(text, {});
		}
	};

	struct rvalue_view
	{
		std::string_view text;

		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): tests implicit rvalue conversion.
		operator std::string_view() const && AZO_NOEXCEPT
		{
			return text;
		}
	};

	lvalue_view borrowed{ "lvalue" };
	static_assert(std::is_same_v<decltype(azo::detail_log::promote(borrowed)), std::string_view>);
	EXPECT_EQ(azo::detail_log::promote(borrowed), "lvalue");
	EXPECT_TRUE(borrowed.text.empty());
	EXPECT_EQ(azo::detail_log::promote(rvalue_view{ "rvalue" }), "rvalue");
}

#if AZOTH_COMPILER_EXCEPTIONS
// promote must pass on exceptions from user conversions.
TEST(LogSerialization, PropagatesStringViewConversionFailure)
{
	struct throwing_view
	{
		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): tests a throwing implicit conversion.
		operator std::string_view() const
		{
			throw std::runtime_error("view conversion failed");
		}
	};

	const throwing_view view;
	EXPECT_THROW(AZO_DISCARD(azo::detail_log::promote(view)), std::runtime_error);
}
#endif
