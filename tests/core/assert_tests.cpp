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

#include "azoth/base/pp/discard.hpp"
#include "azoth/core/stl/array.hpp"

#include "debug/__assert/microfmt.hpp"
#include "debug/__assert/paths.hpp"
#include "debug/__assert/platform.hpp"
#include "debug/__assert/printing.hpp"
#include "debug/__assert/tokenizer.hpp"
#include "debug/__assert/utils.hpp"

#include <gtest/gtest.h>

#include <azoth/base/pp/noexcept.hpp>
#include <azoth/core/debug/__assert/assert-macros.hpp>
#include <azoth/core/debug/__assert/expression-decomposition.hpp>
#include <azoth/core/debug/__assert/platform.hpp>
#include <azoth/core/debug/__assert/stringification.hpp>
#include <azoth/core/debug/__assert/utilities.hpp>
#include <azoth/core/debug/assert.hpp>
#include <azoth/core/stl/scope_exit.hpp>

#include <algorithm>
#include <barrier>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>
#include <ranges>
#include <regex>
#include <source_location>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
	namespace microfmt = azo::debug::microfmt;
	using azo::debug::detail_assert::substring_bounded_by;

	constexpr int asserted_value(int operand)
	{
		AZO_ENFORCE(operand > 0);

		return AZO_ENFORCE_VAL(operand);
	}

	static_assert(asserted_value(3) == 3);
	static_assert(!azo::debug::detail_assert::strong_expect<false>(false));
	static_assert(azo::debug::detail_assert::strong_expect<false>(true));

	class in_order_matcher final : public ::testing::MatcherInterface<const std::string &>
	{
	public:
		explicit in_order_matcher(std::vector<std::string> parts) : m_parts(std::move(parts)) {}

		bool MatchAndExplain(const std::string & text, ::testing::MatchResultListener * /*listener*/) const override
		{
			std::size_t from = 0;
			for (const std::string & part : m_parts)
			{
				from = text.find(part, from);
				if (from == std::string::npos)
				{
					return false;
				}

				from += part.size();
			}

			return true;
		}

		void DescribeTo(std::ostream * os) const override
		{
			*os << "contains in order:";
			for (const std::string & part : m_parts)
			{
				*os << " [" << part << "]";
			}
		}

	private:
		std::vector<std::string> m_parts;
	};

	// The dot in GoogleTest's simple regex syntax cannot match a newline in a death message.
	// https://github.com/google/googletest/blob/v1.15.2/docs/advanced.md#regular-expression-syntax
	::testing::Matcher<const std::string &> contains_in_order(std::vector<std::string> parts)
	{
		return ::testing::MakeMatcher(new in_order_matcher(std::move(parts)));
	}

	TEST(AssertUtilities, ExtractsCompilerTypeNames)
	{
		EXPECT_EQ(substring_bounded_by("type [T = int]", "[T = ", "]"), "int");
		EXPECT_EQ(substring_bounded_by("type [with T = int; view = string]", "[with T = ", "; view = "), "int");
		EXPECT_EQ(substring_bounded_by("type_name<int>(void)", "type_name<", ">(void)"), "int");
		EXPECT_EQ(azo::debug::type_name<int>(), "int");
	}

	TEST(AssertUtilities, PreservesUnrecognizedSignatures)
	{
		EXPECT_EQ(substring_bounded_by("x", "[T = ", "]"), "x");
		EXPECT_EQ(substring_bounded_by("type [T = int", "[T = ", "]"), "type [T = int");
		EXPECT_EQ(substring_bounded_by("] [T = int", "[T = ", "]"), "] [T = int");
		EXPECT_TRUE(substring_bounded_by({}, "[T = ", "]").empty());
		EXPECT_TRUE(substring_bounded_by("[T = ]", "[T = ", "]").empty());
		EXPECT_EQ(substring_bounded_by("int", {}, {}), "int");
	}

	TEST(AssertUtilities, ConvertsCompilerSourceLocations)
	{
		const auto compiler						   = std::source_location::current();
		const azo::debug::source_location location = compiler;
		EXPECT_EQ(std::string_view{ location.file_name() }, compiler.file_name());
		EXPECT_EQ(location.line(), compiler.line());
		const auto expectedLine = std::source_location::current().line() + 1;
		const auto captured		= azo::debug::source_location::current();
		EXPECT_EQ(captured.line(), expectedLine);
		EXPECT_EQ(std::string_view{ captured.file_name() }, compiler.file_name());
	}

	TEST(AssertUtilities, PreservesPrimitiveMacroEvaluation)
	{
		int evaluations = 0;
		AZO_ASSERT_PHONY_USE(++evaluations);
		EXPECT_EQ(evaluations, 0);
		AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(++evaluations == 1, "primitive condition");
#ifndef NDEBUG
		EXPECT_EQ(evaluations, 1);
#else
		EXPECT_EQ(evaluations, 0);
#endif
	}

	TEST(AssertUtilitiesDeath, PrimitivePanicReportsFailure)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		const std::string expected = "PANIC failed at .*assert_tests.cpp.*PrimitivePanicReportsFailure.*primitive panic";
		EXPECT_DEATH(AZO_ASSERT_PRIMITIVE_PANIC("primitive panic"), expected);
	}

	TEST(AssertAnalysisDeath, InitializesOnceAcrossConcurrentFirstCalls)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		const auto analyzeConcurrently = []
		{
			std::barrier ready{ 9 };
			azo::array<std::thread, 8> workers;
			for (auto & worker : workers)
			{
				worker = std::thread(
					[&]
					{
						ready.arrive_and_wait();

						for (int iteration = 0; iteration < 8; ++iteration)
						{
							const auto [left, right] = azo::debug::detail_assert::decompose_expression("left == right", "==");
							if (left != "left" || right != "right")
							{
								std::_Exit(1);
							}
						}
					});
			}

			ready.arrive_and_wait();

			for (auto & worker : workers)
			{
				worker.join();
			}

			std::_Exit(0);
		};

		EXPECT_EXIT(analyzeConcurrently(), ::testing::ExitedWithCode(0), "");
	}

	TEST(AssertAnalysisDeath, RemainsAvailableToExitCallbacks)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		const auto analyzeAtExit = []
		{
			if (std::atexit(+[]
					{
						const auto [left, right] = azo::debug::detail_assert::decompose_expression("left == right", "==");
						if (left != "left" || right != "right")
						{
							std::_Exit(1);
						}
					}) != 0)
			{
				std::_Exit(2);
			}

			const auto [left, right] = azo::debug::detail_assert::decompose_expression("left == right", "==");
			if (left != "left" || right != "right")
			{
				std::_Exit(3);
			}

			std::exit(0);
		};

		EXPECT_EXIT(analyzeAtExit(), ::testing::ExitedWithCode(0), "");
	}

	TEST(AssertUtilities, ComparesSignedAndUnsignedWithoutWrapping)
	{
		using namespace azo::debug::detail_assert;
		EXPECT_FALSE(cmp_equal(-1, 1u));
		EXPECT_TRUE(cmp_equal(1u, 1));
		EXPECT_TRUE(cmp_not_equal(1u, -1));
		EXPECT_TRUE(cmp_less(-1, 1u));
		EXPECT_FALSE(cmp_less(1u, -1));
		EXPECT_TRUE(cmp_greater(1u, -1));
		EXPECT_TRUE(cmp_less_equal(1, 1u));
		EXPECT_TRUE(cmp_greater_equal(1u, 1));
		EXPECT_TRUE(cmp_equal('a', 97u));
		EXPECT_TRUE(cmp_less(static_cast<signed char>(-1), static_cast<unsigned char>(255)));
		EXPECT_FALSE(cmp_equal(static_cast<char32_t>(0x10FFFF), -1));
		EXPECT_TRUE(cmp_greater_equal(static_cast<char16_t>(65535), 65535u));
		EXPECT_TRUE(cmp_less_equal(static_cast<wchar_t>(7), 7u));
		EXPECT_TRUE(cmp_not_equal(static_cast<char8_t>(255), -1));
	}

	TEST(AssertStringification, RecursionCanaryHasExclusiveOwnership)
	{
		using canary = azo::debug::detail_assert::recursion_flag::recursion_canary;
		EXPECT_FALSE(std::is_copy_constructible_v<canary>);
		EXPECT_FALSE(std::is_move_constructible_v<canary>);
		azo::debug::detail_assert::recursion_flag flag;
		EXPECT_FALSE(flag.test());
		{
			const auto canary = flag.set();
			EXPECT_TRUE(flag.test());
		}

		EXPECT_FALSE(flag.test());
	}

	TEST(AssertStringification, FormatsSupportedValues)
	{
		using azo::debug::detail_assert::do_stringify;
		EXPECT_EQ(do_stringify(std::tuple{}), "[]");
		EXPECT_EQ(do_stringify(std::tuple{ 1, 2 }), "[1, 2]");
		EXPECT_EQ(do_stringify(azo::array{ 1, 2 }), "[1, 2]");
		EXPECT_EQ(do_stringify(std::optional<int>{}), "nullopt");
		EXPECT_EQ(do_stringify(std::optional{ 3 }), "3");
		EXPECT_EQ(do_stringify(std::unique_ptr<int>{}), "nullptr");
		EXPECT_EQ(do_stringify(std::make_unique<int>(4)), "4");
		EXPECT_EQ(do_stringify("word"), "\"word\"");
	}

	TEST(AssertStringification, FormatsStringsAndPointerAddresses)
	{
		using azo::debug::detail_assert::do_stringify;
		using azo::debug::detail_assert::stringification::stringify_pointer_value;
		const char * missing = nullptr;
		EXPECT_EQ(do_stringify(missing), "nullptr");
		EXPECT_EQ(do_stringify(std::string_view{ "word" }), "\"word\"");
		constexpr char embedded[] = { 'w', '\0', 'x' }; // NOLINT(modernize-avoid-c-arrays): Tests character-array interoperability.
		EXPECT_EQ(do_stringify(embedded), "\"w\"");
		constexpr char bounded[] = { 'w', 'o', 'r', 'd' }; // NOLINT(modernize-avoid-c-arrays): Tests character arrays without a terminator.
		EXPECT_EQ(do_stringify(bounded), "\"word\"");
		EXPECT_EQ(do_stringify<const char[]>("word"), "\"word\""); // NOLINT(modernize-avoid-c-arrays): Tests character arrays with unknown bounds.
		int integer = 7;
		EXPECT_EQ(do_stringify(std::addressof(integer)), stringify_pointer_value(std::addressof(integer)));
		EXPECT_EQ(do_stringify(static_cast<void *>(nullptr)), "nullptr");
		const auto function = +[] {};
		EXPECT_EQ(do_stringify(function), do_stringify(*function));
		EXPECT_NE(do_stringify(function), "nullptr");
		EXPECT_EQ(do_stringify(static_cast<void (*)()>(nullptr)), "nullptr");
	}

	struct stream_value
	{
		int integer;
	};

	std::ostream & operator<<(std::ostream & stream, const stream_value & value)
	{
		return stream << value.integer;
	}

	TEST(AssertStringification, FormatsOstreamValues)
	{
		EXPECT_EQ(azo::debug::detail_assert::do_stringify(stream_value{ 17 }), "17");
	}

	struct prefix_only_integers
	{
		using value_type = int;

		struct iterator
		{
			const int * integer;

			const int & operator*() const
			{
				return *integer;
			}

			iterator & operator++()
			{
				++integer;

				return *this;
			}

			bool operator==(const iterator &) const = default;
		};

		azo::array<int, 2> integers{ 3, 4 };
	};

	prefix_only_integers::iterator begin(const prefix_only_integers & range)
	{
		return { range.integers.data() };
	}

	prefix_only_integers::iterator end(const prefix_only_integers & range)
	{
		return { range.integers.data() + range.integers.size() };
	}

	TEST(AssertStringification, PreservesAdlContainersWithPrefixOnlyIterators)
	{
		const auto formatted = azo::debug::stringify(prefix_only_integers{});
		EXPECT_TRUE(formatted.ends_with("prefix_only_integers: [3, 4]"));
	}

	TEST(AssertStringification, FallsBackForIncompletePathLikeInterfaces)
	{
		struct incomplete_path
		{
			int parent_path() const
			{
				return 0;
			}

			bool is_absolute() const
			{
				return false;
			}

			int filename() const
			{
				return 0;
			}
		};

		EXPECT_FALSE(azo::debug::detail_assert::stringification::IsStdFilesystemPathLike<incomplete_path>);
		EXPECT_NE(azo::debug::stringify(incomplete_path{}).find("incomplete_path"), std::string::npos);
	}

	TEST(AssertExpression, RequiresExplicitBooleanConversion)
	{
		using azo::debug::detail_assert::expression_decomposer;
		using Unary	 = decltype(expression_decomposer{} << true);
		using Binary = decltype((expression_decomposer{} << 1) == 1);
		EXPECT_FALSE((std::is_convertible_v<Unary, bool>));
		EXPECT_FALSE((std::is_convertible_v<Binary, bool>));
		Unary unary{ true };
		Binary binary{ 1, 1 };
		EXPECT_EQ(unary ? 1 : 0, 1);
		EXPECT_EQ(binary ? 1 : 0, 1);
	}

	TEST(AssertExpression, PreservesReferencesAndMoveOnlyOperands)
	{
		using azo::debug::detail_assert::expression_decomposer;
		int left		= 3;
		int right		= 4;
		auto comparison = (expression_decomposer{} << left) < right;
		EXPECT_EQ(std::addressof(comparison.a), std::addressof(left));
		EXPECT_EQ(std::addressof(comparison.b), std::addressof(right));
		EXPECT_TRUE(comparison.get_value());
		left = 5;
		EXPECT_EQ(left, 5);
		EXPECT_FALSE(comparison.get_value());
		auto owned		 = expression_decomposer{} << std::make_unique<int>(7);
		auto transferred = std::move(owned).take_lhs();
		ASSERT_NE(transferred, nullptr);
		EXPECT_EQ(*transferred, 7);
	}

	TEST(AssertExpression, ValueMacrosPreserveIdentityAndEvaluateOnce)
	{
		int left		= 3;
		int right		= 4;
		int evaluations = 0;
		AZO_ENFORCE(++evaluations == 1);
		EXPECT_EQ(evaluations, 1);
		int & selected = AZO_ENFORCE_VAL(true ? left : right);
		EXPECT_EQ(std::addressof(selected), std::addressof(left));
		int & comparison = AZO_ENFORCE_VAL(left < right);
		EXPECT_EQ(std::addressof(comparison), std::addressof(left));
		auto owned = AZO_ENFORCE_VAL(std::make_unique<int>(9));
		ASSERT_NE(owned, nullptr);
		EXPECT_EQ(*owned, 9);

		struct explicit_truth
		{
			explicit operator bool()
			{
				return true;
			}
		};

		auto truth = AZO_ENFORCE_VAL(explicit_truth{});
		EXPECT_TRUE(static_cast<bool>(truth));
	}

	TEST(AssertExpression, KeepsPassingDiagnosticsLazyAndConditionsSingleEvaluation)
	{
		int conditions	= 0;
		int diagnostics = 0;
		AZO_ENFORCE(++conditions == 1, ++diagnostics);
		AZO_ENFORCE(true || (++conditions != 0), ++diagnostics);
		AZO_ENFORCE(false ? (++conditions != 0) : true, ++diagnostics);
		EXPECT_EQ(conditions, 1);
		EXPECT_EQ(diagnostics, 0);

		struct throwing_truth
		{
			explicit operator bool() const
			{
				throw 7;
			}
		};

		const auto enforceThrowing = []
		{
			AZO_ENFORCE(throwing_truth{});
		};

		EXPECT_THROW(enforceThrowing(), int);
	}

	TEST(AssertDiagnostics, PreservesReturningHandlersAndArgumentKinds)
	{
		static thread_local std::optional<azo::debug::assertion_info> t_Captured;
		t_Captured.reset();
		const auto previousHandler = azo::debug::get_failure_handler();
		const auto restoreHandler  = azo::make_scope_exit(
			[previousHandler] AZO_NOEXCEPT
			{
				azo::debug::set_failure_handler(previousHandler);
			});
		azo::debug::set_failure_handler(+[](const azo::debug::assertion_info & failure)
			{
				t_Captured.emplace(failure);
			});

		int left	   = 1;
		int right	   = 2;
		int & selected = AZO_ENFORCE_VAL(left == right, "comparison", ++left);
		EXPECT_EQ(std::addressof(selected), std::addressof(left));
		EXPECT_EQ(left, 2);
		ASSERT_TRUE(t_Captured.has_value());
		ASSERT_TRUE(t_Captured->binary_diagnostics.has_value());
		EXPECT_EQ(t_Captured->binary_diagnostics->left_stringification, "2");
		EXPECT_EQ(t_Captured->binary_diagnostics->right_stringification, "2");
		EXPECT_EQ(t_Captured->message, "comparison");
		ASSERT_EQ(t_Captured->extra_diagnostics.size(), 1);
		EXPECT_EQ(t_Captured->extra_diagnostics.front().expression, "++left");
		EXPECT_EQ(t_Captured->extra_diagnostics.front().stringification, "2");

		AZO_ENFORCE(false, left, "extra string");
		EXPECT_FALSE(t_Captured->message.has_value());
		EXPECT_FALSE(t_Captured->binary_diagnostics.has_value());
		ASSERT_EQ(t_Captured->extra_diagnostics.size(), 2);
		EXPECT_EQ(t_Captured->extra_diagnostics.front().expression, "left");
		EXPECT_EQ(t_Captured->extra_diagnostics.back().stringification, "\"extra string\"");

		const char bounded[4]{ 'w', 'o', 'r', 'd' };
		AZO_ENFORCE(false, bounded);
		EXPECT_EQ(t_Captured->message, "word");
		const char * missing = nullptr;
		AZO_ENFORCE(false, missing);
		EXPECT_EQ(t_Captured->message, "(nullptr)");
		const std::string_view embedded{ "w\0x", 3 };
		AZO_ENFORCE(false, embedded);
		EXPECT_EQ(t_Captured->message, std::string(embedded));

		struct rejected_value
		{
			std::unique_ptr<int> owned;

			explicit operator bool() const
			{
				return false;
			}
		};

		auto rejected = AZO_ENFORCE_VAL(rejected_value{ std::make_unique<int>(9) });
		ASSERT_NE(rejected.owned, nullptr);
		EXPECT_EQ(*rejected.owned, 9);
		EXPECT_TRUE(t_Captured->binary_diagnostics.has_value());
	}

	TEST(AssertDiagnostics, HasNothrowMoveContracts)
	{
		using azo::debug::assertion_info;
		EXPECT_TRUE(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_constructible_v<assertion_info>);
		EXPECT_EQ(
			std::is_nothrow_move_assignable_v<assertion_info>, std::is_nothrow_move_assignable_v<std::optional<azo::debug::binary_diagnostics_descriptor>>);
	}

	TEST(AssertDiagnostics, ProducesReadableCopyableDiagnostics)
	{
		static thread_local std::optional<azo::debug::assertion_info> t_Captured;
		t_Captured.reset();
		const auto previousHandler = azo::debug::get_failure_handler();
		const auto restoreHandler  = azo::make_scope_exit(
			[previousHandler] AZO_NOEXCEPT
			{
				azo::debug::set_failure_handler(previousHandler);
			});
		azo::debug::set_failure_handler(+[](const azo::debug::assertion_info & failure)
			{
				t_Captured.emplace(failure);
			});
		int left				= 1;
		int right				= 2;
		const auto expectedLine = std::source_location::current().line() + 1;
		AZO_ENFORCE(left == right, "diagnostic message", left, std::make_unique<int>(3));
		ASSERT_TRUE(t_Captured.has_value());
		const auto & failure = *t_Captured;
		EXPECT_EQ(failure.expression_string, "left == right");
		EXPECT_EQ(failure.line, expectedLine);
		EXPECT_NE(failure.function.find("ProducesReadableCopyableDiagnostics"), std::string_view::npos);
		EXPECT_EQ(failure.message, "diagnostic message");
		ASSERT_TRUE(failure.binary_diagnostics.has_value());
		EXPECT_EQ(failure.binary_diagnostics->left_expression, "left");
		EXPECT_EQ(failure.binary_diagnostics->right_expression, "right");
		EXPECT_EQ(failure.binary_diagnostics->left_stringification, "1");
		EXPECT_EQ(failure.binary_diagnostics->right_stringification, "2");
		ASSERT_EQ(failure.extra_diagnostics.size(), 2);
		EXPECT_EQ(failure.extra_diagnostics.front().expression, "left");
		EXPECT_EQ(failure.extra_diagnostics.front().stringification, "1");
		EXPECT_TRUE(failure.extra_diagnostics.back().stringification.ends_with(": 3"));
		const auto failureLocation = failure.location();
		azo::debug::assertion_info copied{ failure };
		azo::debug::assertion_info moved{ std::move(copied) };
		azo::debug::assertion_info assigned{ failure };
		assigned = std::move(moved);
		EXPECT_EQ(assigned.message, failure.message);
		EXPECT_EQ(assigned.location(), failureLocation);
		assigned.message = "annotated";
		EXPECT_EQ(failure.message, "diagnostic message");
		AZO_ENFORCE(false);
		ASSERT_TRUE(t_Captured.has_value());
		EXPECT_FALSE(t_Captured->message.has_value());
		EXPECT_TRUE(t_Captured->extra_diagnostics.empty());
	}

	TEST(AssertDiagnostics, FormatsNarrowBinaryDiagnosticsWithLongLabels)
	{
		const azo::debug::detail_assert::assert_static_parameters parameters
		{
			.macro_name	  = "ENFORCE",
			.type		  = azo::debug::assert_type::eAssertion,
			.expr_str	  = "very_long_left_expression_identifier == right",
			.location	  = std::source_location::current(),
			.args_strings = {},
		};
		azo::debug::assertion_info info{ &parameters, azo::debug::detail_assert::generate_trace(), 0 };
		info.binary_diagnostics.emplace("very_long_left_expression_identifier", "right", std::string("4"), std::string("3"), false);
		const auto expected = std::string("    Where:\n        very_long_left_expression_identifier => 4\n        right") + std::string(31, ' ') + " => 3\n";
		for (int width : { std::numeric_limits<int>::min(), -1, 0, 1, 20, 40, 49 })
		{
			SCOPED_TRACE(width);
			EXPECT_EQ(info.print_binary_diagnostics(width, azo::debug::color_scheme::Blank), expected);
		}

		info.binary_diagnostics.emplace("alpha", "beta", std::string("4"), std::string("3"), false);
		for (int width : { 50, 80 })
		{
			SCOPED_TRACE(width);
			EXPECT_EQ(info.print_binary_diagnostics(width, azo::debug::color_scheme::Blank), "    Where:\n        alpha => 4\n        beta  => 3\n");
		}
	}

	TEST(AssertDiagnostics, FormatsOversizedExtraLabelsAndSeparators)
	{
		const azo::debug::detail_assert::assert_static_parameters parameters
		{
			.macro_name	  = "ENFORCE",
			.type		  = azo::debug::assert_type::eAssertion,
			.expr_str	  = "left == right",
			.location	  = std::source_location::current(),
			.args_strings = {},
		};
		azo::debug::assertion_info info{ &parameters, azo::debug::detail_assert::generate_trace(), 0 };
		const std::string label(120, 'x');
		info.extra_diagnostics.push_back({
			.expression		 = label,
			.stringification = "5\n6",
		});
		const auto expected = std::string("    Extra diagnostics:\n        ") + label + " => 5\n" + std::string(132, ' ') + "6\n";
		for (int width : { -1, 0, 1, 20, 40, 49, 50, 80 })
		{
			SCOPED_TRACE(width);
			EXPECT_EQ(info.print_extra_diagnostics(width, azo::debug::color_scheme::Blank), expected);
		}

		const auto restoreSeparator = azo::make_scope_exit(
			[] AZO_NOEXCEPT
			{
				azo::debug::set_separator("=>");
			});
		const std::string separator(64, '-');
		azo::debug::set_separator(separator);
		info.binary_diagnostics.emplace("left", "right", std::string("4"), std::string("3"), false);
		EXPECT_EQ(info.print_binary_diagnostics(50, azo::debug::color_scheme::Blank),
			"    Where:\n        left  " + separator + " 4\n        right " + separator + " 3\n");
		EXPECT_EQ(info.print_extra_diagnostics(50, azo::debug::color_scheme::Blank),
			"    Extra diagnostics:\n        " + label + " " + separator + " 5\n" + std::string(194, ' ') + "6\n");
	}

	// A returning handler cannot resume a panic. The death child reports the panic diagnostics.
	TEST(AssertDiagnosticsDeath, PanicReportsDiagnosticsThenTraps)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		const auto panic = []
		{
			azo::debug::set_failure_handler(+[](const azo::debug::assertion_info & failure)
				{
					std::cerr << "captured " << (failure.type == azo::debug::assert_type::ePanic ? "panic" : "other") << ' ' << failure.extra_diagnostics.size()
							  << ' ' << (failure.message ? std::string_view(*failure.message) : std::string_view()) << ' '
							  << failure.extra_diagnostics.front().expression << '\n';
				});
			int left = 1;
			AZO_PANIC("panic message", left);
		};
		EXPECT_DEATH(panic(), contains_in_order({ "captured panic 1 panic message left", "PANIC/UNREACHABLE failure handler returned" }));
	}

	TEST(AssertDiagnostics, BoundsCharacterArrayMessages)
	{
		const azo::debug::detail_assert::assert_static_parameters parameters
		{
			.macro_name	  = "ASSERT",
			.type		  = azo::debug::assert_type::eAssertion,
			.expr_str	  = "false",
			.location	  = std::source_location::current(),
			.args_strings = {},
		};
		azo::debug::assertion_info info{ &parameters, azo::debug::detail_assert::generate_trace(), 0 };

		struct message
		{
			// NOLINTNEXTLINE(modernize-avoid-c-arrays): Tests message-array interoperability without a terminator.
			char text[4];
			// NOLINTNEXTLINE(modernize-avoid-c-arrays): Adjacent characters expose reads beyond the message array.
			char suffix[3];
		};

		const struct message message
		{
			.text	= { 'w', 'o', 'r', 'd' },
			.suffix = { 'x', 'x', '\0' },
		};
		azo::debug::detail_assert::process_arg(info, 0, {}, message.text);
		EXPECT_EQ(info.message, "word");
		constexpr char embedded[] = { 'w', '\0', 'x' }; // NOLINT(modernize-avoid-c-arrays): Tests character-array interoperability.
		azo::debug::detail_assert::process_arg(info, 0, {}, embedded);
		EXPECT_EQ(info.message, "w");
		const char * missing = nullptr;
		azo::debug::detail_assert::process_arg(info, 0, {}, missing);
		EXPECT_EQ(info.message, "(nullptr)");
		azo::debug::detail_assert::process_arg<const char[]>(
			info, 0, {}, "word"); // NOLINT(modernize-avoid-c-arrays): Tests character arrays with unknown bounds.
		EXPECT_EQ(info.message, "word");
	}

	TEST(AssertExpression, AssignmentsAndDebugMacrosKeepEvaluationContracts)
	{
		using azo::debug::detail_assert::expression_decomposer;
		int operand		= 2;
		auto assignment = (expression_decomposer{} << operand) = 5;
		EXPECT_EQ(assignment.get_value(), 5);
		EXPECT_EQ(operand, 5);
		auto addition = (expression_decomposer{} << operand) += 3;
		EXPECT_EQ(addition.get_value(), 8);
		EXPECT_EQ(operand, 8);
		int evaluations = 0;
		AZO_ASSERT(++evaluations == 1);
#ifdef NDEBUG
		EXPECT_EQ(evaluations, 0);
#else
		EXPECT_EQ(evaluations, 1);
#endif
		int & value = AZO_ASSERT_VAL(++evaluations);
		EXPECT_EQ(std::addressof(value), std::addressof(evaluations));
		EXPECT_GT(evaluations, 0);
	}

	TEST(AssertHelpers, JoinsSinglePassRanges)
	{
		std::istringstream words{ "alpha beta gamma" };
		using iterator	  = std::istream_iterator<std::string>;
		const auto tokens = std::ranges::subrange{ iterator{ words }, iterator{} };
		EXPECT_EQ(azo::debug::detail_assert::join(tokens, ", "), "alpha, beta, gamma");
		EXPECT_EQ(azo::debug::detail_assert::join(std::vector<std::string>{}, ", "), "");
		EXPECT_EQ(azo::debug::detail_assert::join(azo::array<std::string_view, 1>{ "alpha" }, ", "), "alpha");
		EXPECT_EQ(azo::debug::detail_assert::join(azo::array<const char *, 2>{ "alpha", "beta" }, ", "), "alpha, beta");
		EXPECT_EQ(azo::debug::detail_assert::join(azo::array<char, 3>{ 'a', '\0', 'b' }, "|"), std::string("a|\0|b", 5));
		EXPECT_EQ(azo::debug::detail_assert::join(azo::array<std::string_view, 2>{ "", "" }, "|"), "|");
	}

	TEST(AssertHelpers, JoinsGeneratedStringsWithoutDangling)
	{
		const auto heapStrings = std::views::iota(0, 3) | std::views::transform(
															  [](int index)
															  {
																  return std::string(128, static_cast<char>('a' + index));
															  });
		const auto expected	   = std::string(128, 'a') + "|" + std::string(128, 'b') + "|" + std::string(128, 'c');
		EXPECT_EQ(azo::debug::detail_assert::join(heapStrings, "|"), expected);
		const auto shortStrings = std::views::iota(0, 3) | std::views::transform(
															   [](int index)
															   {
																   return std::to_string(index);
															   });
		EXPECT_EQ(azo::debug::detail_assert::join(shortStrings, "|"), "0|1|2");
		const auto constStrings = std::views::iota(0, 3) | std::views::transform(
															   [](int index) -> const std::string
															   {
																   return std::string(128, static_cast<char>('a' + index));
															   });
		EXPECT_EQ(azo::debug::detail_assert::join(constStrings, "|"), expected);
	}

	TEST(AssertHelpers, JoinsGeneratedStringLikeObjectsWithoutDangling)
	{
		struct generated_text
		{
			std::string text;

			operator std::string_view() const
			{
				return text;
			}
		};

		const auto strings	= std::views::iota(0, 3) | std::views::transform(
														   [](int index)
														   {
															  return generated_text{ std::string(128, static_cast<char>('a' + index)) };
														   });
		const auto expected = std::string(128, 'a') + "|" + std::string(128, 'b') + "|" + std::string(128, 'c');
		EXPECT_EQ(azo::debug::detail_assert::join(strings, "|"), expected);
	}

	TEST(AssertHelpers, OwnsSearchOperands)
	{
		auto sought = std::make_unique<int>(7);
		const azo::debug::detail_assert::needle search{ std::move(sought) };
		EXPECT_EQ(sought, nullptr);
		EXPECT_FALSE(search.is_in(nullptr));
		EXPECT_TRUE(azo::debug::detail_assert::needle{ 'a' }.is_in('b', 'a'));
		EXPECT_EQ(azo::debug::detail_assert::needle{ 'b' }.lookup('a', 1, 'b', 2), 2);
	}

	TEST(AssertHelpers, TokenizesLongestOperatorsFirst)
	{
		using azo::debug::detail_assert::token_e;
		using azo::debug::detail_assert::token_t;
		const auto tokens = azo::debug::detail_assert::tokenize("<<= >>= <=> ->* ... and_eq or_eq xor_eq not_eq");
		ASSERT_TRUE(tokens.has_value());

		std::vector<std::string_view> operators;
		for (const token_t & token : *tokens)
		{
			if (token.type != token_e::eWhitespace)
			{
				EXPECT_EQ(token.type, token_e::ePunctuation);
				operators.push_back(token.str);
			}
		}

		const std::vector<std::string_view> expected{ "<<=", ">>=", "<=>", "->*", "...", "and_eq", "or_eq", "xor_eq", "not_eq" };
		EXPECT_EQ(operators, expected);
	}

	TEST(AssertHelpers, ConcatenatesMoveOnlyValues)
	{
		std::vector<std::unique_ptr<int>> left;
		std::vector<std::unique_ptr<int>> right;
		left.push_back(std::make_unique<int>(1));
		right.push_back(std::make_unique<int>(2));
		auto combined = azo::debug::detail_assert::concat(std::move(left), std::move(right));
		ASSERT_EQ(combined.size(), 2);
		EXPECT_EQ(*combined.front(), 1);
		EXPECT_EQ(*combined.back(), 2);
	}

	TEST(AssertHelpers, PreservesAliasedReplacementOperands)
	{
		using azo::debug::detail_assert::replace_all;
		std::string text{ "aaa" };
		replace_all(text, std::string_view{ text }.substr(0, 1), "bb");
		EXPECT_EQ(text, "bbbbbb");
		text = "X X ab";
		replace_all(text, "X", std::string_view{ text }.substr(4, 2));
		EXPECT_EQ(text, "ab ab ab");
	}

	TEST(AssertHelpers, PreservesWhitespaceAndNestedTypeFormatting)
	{
		using namespace azo::debug::detail_assert;
		EXPECT_EQ(trim(" \tword\r\n"), "word");
		EXPECT_TRUE(trim(" \t\r\n").empty());
		EXPECT_EQ(split("a,,b,", ","), (std::vector<std::string_view>{ "a", "", "b", "" }));
		EXPECT_EQ(indent("first\nsecond\n", 2, '.', true), "first\n..second\n..");
		EXPECT_EQ(indent("", 2, '.', false), "..");
		EXPECT_EQ(prettify_type("std::basic_string<char, std::char_traits<char>, std::allocator<char> >"), "std::string");
		EXPECT_EQ(prettify_type("std::vector<std::vector<int, std::allocator<int> >, std::allocator<std::vector<int> > >"), "std::vector<std::vector<int>>");
	}

	TEST(AssertStringification, EscapesEveryByteWithoutSignExtension)
	{
		using azo::debug::detail_assert::do_stringify;
		const azo::array bytes{ static_cast<char>(0x00), static_cast<char>(0x7f), static_cast<char>(0x80), static_cast<char>(0xff) };
		EXPECT_EQ(do_stringify(std::string_view{ bytes.data(), bytes.size() }), "\"\\x00\\x7f\\x80\\xff\"");
	}

	TEST(AssertHelpers, ReplacesEmptyMatchesAtBoundaries)
	{
		using azo::debug::detail_assert::replace_all;
		std::string text{ "ab" };
		replace_all(text, std::string_view{}, "$1");
		EXPECT_EQ(text, "$1a$1b$1");
		text = "ab";
		replace_all(text, std::regex{ std::string{} }, "$1");
		EXPECT_EQ(text, "$1a$1b$1");
		text = "ab";
		azo::debug::detail_assert::replace_all_dynamic(text, {}, "x");
		EXPECT_EQ(text, "xaxbx");
		text = "aaa";
		azo::debug::detail_assert::replace_all_dynamic(text, std::string_view{ text }.substr(0, 1), "bb");
		EXPECT_EQ(text, "bbbbbb");
	}

	TEST(AssertUtilities, PrimitiveAssertionEvaluatesItsConditionOnce)
	{
		int evaluations = 0;
		AZO_ASSERT_PRIMITIVE_ASSERT(++evaluations == 1, "primitive message");
		EXPECT_EQ(evaluations, 1);
	}

	TEST(AssertUtilitiesDeath, PrimitiveAssertionReportsCaller)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		const int value = 1;
		EXPECT_DEATH(AZO_ASSERT_PRIMITIVE_ASSERT(value == 0, "primitive message"),
			contains_in_order({ "Assert failed at ",
				"assert_tests.cpp",
				"PrimitiveAssertionReportsCaller",
				"primitive message",
				"AZO_ASSERT_PRIMITIVE_ASSERT(value == 0)" }));
	}

	TEST(AssertDiagnostics, PreservesAnsiColorSequences)
	{
		const auto & rgb = azo::debug::color_scheme::AnsiRgb;
		EXPECT_EQ(rgb.string, "\033[38;2;150;205;112m");
		EXPECT_EQ(rgb.unknown, "\033[38;2;224;107;116m");
		EXPECT_EQ(rgb.highlight_delete, "\033[101m");
		EXPECT_EQ(rgb.reset, "\033[0m");
		const auto & basic = azo::debug::color_scheme::AnsiBasic;
		EXPECT_EQ(basic.string, "\033[32m");
		EXPECT_EQ(basic.unknown, "\033[31m");
		EXPECT_EQ(basic.reset, "\033[0m");
	}

	TEST(AssertHelpers, PreservesUnknownTokenBytes)
	{
		using azo::debug::detail_assert::token_e;
		const std::string_view source{ "word \xff \x80" };
		const auto tokens = azo::debug::detail_assert::tokenize(source);
		ASSERT_TRUE(tokens.has_value());

		std::vector<std::string_view> unknown;
		for (const auto & token : *tokens)
		{
			if (token.type == token_e::eUnknown)
			{
				unknown.push_back(token.str);
			}
		}

		EXPECT_EQ(unknown, (std::vector<std::string_view>{ "\xff", "\x80" }));
	}

	TEST(AssertDiagnostics, ComparesDiffHighlightColors)
	{
		using azo::debug::color_scheme;
		const azo::array highlights{ &color_scheme::highlight_delete, &color_scheme::highlight_insert, &color_scheme::highlight_replace };
		for (const auto highlight : highlights)
		{
			auto scheme		  = color_scheme::Blank;
			scheme.*highlight = "\033[101m";
			EXPECT_FALSE(scheme == color_scheme::Blank);
		}
	}

	TEST(AssertStringification, FormatsFloatingPointExponentsAndSpecialValues)
	{
		using azo::debug::detail_assert::do_stringify;
		using azo::debug::detail_assert::get_thread_current_literal_format;
		using azo::debug::detail_assert::set_thread_current_literal_format;
		using azo::debug::literal_format;
		const auto previous		 = get_thread_current_literal_format();
		const auto restoreFormat = azo::make_scope_exit(
			[previous] AZO_NOEXCEPT
			{
				set_thread_current_literal_format(previous);
			});
		set_thread_current_literal_format(literal_format::eDefaultFormat);
		EXPECT_EQ(do_stringify(1.0f), "1.0");
		EXPECT_EQ(do_stringify(1.0L), "1.0");
		EXPECT_EQ(do_stringify(1e20), "1.0e+20");
		EXPECT_EQ(do_stringify(std::numeric_limits<double>::infinity()), "inf");
		EXPECT_EQ(do_stringify(-std::numeric_limits<double>::infinity()), "-inf");
		EXPECT_EQ(do_stringify(std::numeric_limits<double>::quiet_NaN()), "nan");
		set_thread_current_literal_format(literal_format::eFloatHex);
		EXPECT_EQ(do_stringify(1.0), "1.0 0x1.0p+0");
		// to_chars writes a subnormal with a zero leading digit and the minimum normal exponent.
		EXPECT_TRUE(do_stringify(std::numeric_limits<double>::denorm_min()).ends_with(" 0x0.0000000000001p-1022"))
			<< do_stringify(std::numeric_limits<double>::denorm_min());
		EXPECT_TRUE(do_stringify(std::numeric_limits<float>::denorm_min()).ends_with(" 0x0.000002p-126"))
			<< do_stringify(std::numeric_limits<float>::denorm_min());
	}

	TEST(AssertStringification, RetainsFixedFormatsAcrossModeChanges)
	{
		using namespace azo::debug;
		const auto previous		 = detail_assert::get_thread_current_literal_format();
		const auto restoreFormat = azo::make_scope_exit(
			[previous] AZO_NOEXCEPT
			{
				set_fixed_literal_format(literal_format::eDefaultFormat);
				set_literal_format_mode(literal_format_mode::eInfer);
				detail_assert::set_thread_current_literal_format(previous);
			});
		set_fixed_literal_format(literal_format::eIntegerHex);
		EXPECT_EQ(detail_assert::get_thread_current_literal_format(), literal_format::eIntegerHex);
		EXPECT_TRUE(detail_assert::has_multiple_formats());
		set_literal_format_mode(literal_format_mode::eNoVariations);
		EXPECT_EQ(detail_assert::set_literal_format("1", "2", "==", false), literal_format::eIntegerHex);
		EXPECT_EQ(detail_assert::get_thread_current_literal_format(), literal_format::eDefaultFormat);
		EXPECT_FALSE(detail_assert::has_multiple_formats());
		set_literal_format_mode(literal_format_mode::eFixedVariations);
		detail_assert::set_literal_format("1", "2", "==", false);
		EXPECT_EQ(detail_assert::get_thread_current_literal_format(), literal_format::eIntegerHex);
		set_literal_format_mode(literal_format_mode::eInfer);
		detail_assert::set_literal_format("1", "0b10", "|", false);
		EXPECT_EQ(detail_assert::get_thread_current_literal_format(), literal_format::eIntegerBinary);
	}

	TEST(AssertFormatting, BoundsCharacterArrayArguments)
	{
		struct text
		{
			// NOLINTNEXTLINE(modernize-avoid-c-arrays): Tests character-array interoperability without a terminator.
			char value[4];
			// NOLINTNEXTLINE(modernize-avoid-c-arrays): Adjacent characters expose reads beyond the argument array.
			char suffix[3];
		};

		const struct text text
		{
			.value	= { 'w', 'o', 'r', 'd' },
			.suffix = { 'x', 'x', '\0' },
		};
		EXPECT_EQ(azo::debug::microfmt::format("{}", text.value), "word");
	}

	TEST(AssertFormatting, PreservesFieldGrammarAndPadding)
	{
		EXPECT_EQ(microfmt::format("{{literal}}"), "{literal}");
		EXPECT_EQ(microfmt::format("{} {} {} {}", 'x', -7, 9u, std::string_view{ "word" }), "x -7 9 word");
		EXPECT_EQ(microfmt::format("{>5} {<5:_} {>4:0h} {:H} {:o} {:b}", "x", "y", 15, 255u, 8u, 3u), "    x y____ 000f FF 10 11");
		EXPECT_EQ(microfmt::format("{>{}:0h}", 4, 15), "000f");
		EXPECT_EQ(microfmt::format("{>4:{h}", 15), "{{{f");
		EXPECT_EQ(microfmt::format("{>4:_q}", 15), "__15");
		EXPECT_EQ(microfmt::format("prefix {}"), "prefix ");
		EXPECT_EQ(microfmt::format("{}", true), "1");
		EXPECT_EQ(microfmt::format("{:h}", 0), "0");
	}

	TEST(AssertFormatting, PreservesMalformedFieldsAndArguments)
	{
		EXPECT_EQ(microfmt::format("bad {>{}:xyz} {}", 3, 7), "bad {>{}:xyz} 3");
		EXPECT_EQ(microfmt::format("unterminated {>"), "unterminated {>");
		EXPECT_EQ(microfmt::format("{:zzq} {}", 7), "{:zzq} 7");
	}

	TEST(AssertFormatting, AdvancesOutputIteratorsAcrossFields)
	{
		using azo::debug::microfmt::detail_microfmt::format_value;
		azo::array<char, 8> output{};
		azo::debug::microfmt::detail_microfmt::format(output.begin(), std::string_view{ "x{}y{}z" }, { format_value{ 1 }, format_value{ 2 } });
		EXPECT_EQ((std::string_view{ output.data(), 5 }), "x1y2z");
		std::ostringstream stream;
		microfmt::print(stream, "x{}y{}z", 1, 2);
		EXPECT_EQ(stream.str(), "x1y2z");
	}

	TEST(AssertFormatting, HandlesIntegerLimitsInEveryBase)
	{
		constexpr auto minimum = std::numeric_limits<std::int64_t>::min();
		constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
		EXPECT_EQ(microfmt::format("{}", minimum), "-9223372036854775808");
		EXPECT_EQ(microfmt::format("{:h}", minimum), "-8000000000000000");
		EXPECT_EQ(microfmt::format("{}", maximum), "18446744073709551615");
		EXPECT_EQ(microfmt::format("{:H}", maximum), "FFFFFFFFFFFFFFFF");
		EXPECT_EQ(microfmt::format("{:b}", maximum), std::string(64, '1'));
	}

	TEST(AssertFormatting, RejectsOverflowingWidthsWithoutConsumingArguments)
	{
		const std::string oversized = "{" + std::string(100, '9') + "} {}";
		EXPECT_EQ(microfmt::format(oversized, 7), oversized.substr(0, oversized.size() - 2) + "7");
		constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
		EXPECT_EQ(microfmt::format("{>{}} {}", maximum, 7), "{>{}} 18446744073709551615");
		EXPECT_EQ(microfmt::format("{>{}}", -3, "word"), "word");
		EXPECT_EQ(microfmt::format("{>{}}", "width", "word"), "word");
		EXPECT_EQ(microfmt::format("{>{}}"), "");
	}

	TEST(AssertFormatting, HandlesEmptyAndNullStringArguments)
	{
		const char * missing = nullptr;
		EXPECT_EQ(microfmt::format("{} {} {}", missing, nullptr, std::string{}), "(nullptr) (nullptr) ");
		EXPECT_EQ(microfmt::format("{>3:_}", std::string_view{}), "___");
		EXPECT_EQ(microfmt::format("{} {}", static_cast<signed char>(-1), static_cast<unsigned char>(255)), "-1 255");
	}

	TEST(AssertFormatting, AdvancesOutputIteratorsThroughPadding)
	{
		using microfmt::detail_microfmt::format_value;
		azo::array<char, 16> output{};
		const auto written = std::ranges::subrange(
			output.begin(), microfmt::detail_microfmt::format(output.begin(), std::string_view{ "x{>3:_}y{<3:_}z" }, { format_value{ 1 }, format_value{ 2 } }));
		EXPECT_EQ((std::string_view{ written.begin(), written.end() }), "x__1y2__z");
	}

	TEST(AssertFormatting, PrintsStringOperandsToFileStreams)
	{
		const std::unique_ptr<std::FILE, decltype(&std::fclose)> stream{ std::tmpfile(), &std::fclose };
		ASSERT_NE(stream, nullptr);
		microfmt::print(stream.get(), std::string{ "[{}]" }, std::string_view{ "word" });
		ASSERT_EQ(std::fseek(stream.get(), 0, SEEK_SET), 0);
		azo::array<char, 6> output{};
		EXPECT_EQ(std::fread(output.data(), 1, output.size(), stream.get()), output.size());
		EXPECT_EQ((std::string_view{ output.data(), output.size() }), "[word]");
	}

	void expect_single_string_token(std::string_view source)
	{
		SCOPED_TRACE(source);
		const auto tokens = azo::debug::detail_assert::tokenize(source);
		ASSERT_TRUE(tokens.has_value());
		ASSERT_EQ(tokens->size(), 1u);
		EXPECT_EQ(tokens->front().type, azo::debug::detail_assert::token_e::eString);
		EXPECT_EQ(tokens->front().str, source);
	}

	TEST(AssertTokenizer, ReadsBracedOctalEscapes)
	{
		constexpr auto literals = azo::to_array<std::string_view>({
			R"token('\o{101}')token",
			R"token("\o{101}")token",
			R"token(u8'\o{101}')token",
		});
		for (const auto literal : literals)
		{
			expect_single_string_token(literal);
		}
	}

	TEST(AssertTokenizer, ReadsRawStringLiteralSuffixes)
	{
		constexpr auto literals = azo::to_array<std::string_view>({
			R"token(R"(text)"_suffix)token",
			R"token(u8R"tag(text " ) other)tag"_suffix)token",
			R"token(LR"tag()tag"_suffix)token",
		});
		for (const auto literal : literals)
		{
			expect_single_string_token(literal);
		}
	}

	TEST(AssertTokenizer, ReadsMulticharacterLiterals)
	{
		constexpr auto literals = azo::to_array<std::string_view>({
			"'ab'",
			R"token('a\nb')token",
			R"token('\101b')token",
			R"token('\'a')token",
		});
		for (const auto literal : literals)
		{
			expect_single_string_token(literal);
		}
	}

	TEST(AssertTokenizer, ReadsConditionallySupportedEscapes)
	{
		constexpr auto literals = azo::to_array<std::string_view>({
			R"token('\e')token",
			R"token("\e \z \8")token",
		});
		for (const auto literal : literals)
		{
			expect_single_string_token(literal);
		}
	}

	TEST(AssertTokenizer, RejectsOverlappingCommentDelimiters)
	{
		using azo::debug::detail_assert::tokenize;
		EXPECT_FALSE(tokenize("/*/").has_value());
		EXPECT_FALSE(tokenize("/*/identifier").has_value());
		const auto tokens = tokenize("/**/word/*closing*/");
		ASSERT_TRUE(tokens.has_value());
		ASSERT_EQ(tokens->size(), 1u);
		EXPECT_EQ(tokens->front().type, azo::debug::detail_assert::token_e::eIdentifier);
		EXPECT_EQ(tokens->front().str, "word");
	}

	TEST(AssertTokenizer, PreservesNumberAndIdentifierBoundaries)
	{
		using azo::debug::detail_assert::token_e;
		using azo::debug::detail_assert::token_t;
		const auto tokens = azo::debug::detail_assert::tokenize("0x1p+2 1e-3 .5f 1'000_suffix true false nullptr true_value and_value for");
		ASSERT_TRUE(tokens.has_value());
		std::vector<token_t> lexemes;
		std::ranges::copy_if(*tokens,
			std::back_inserter(lexemes),
			[](const token_t & token)
			{
				return token.type != token_e::eWhitespace;
			});

		const std::vector<token_t> expected
		{
			{ token_e::eNumber, "0x1p+2" },
			{ token_e::eNumber, "1e-3" },
			{ token_e::eNumber, ".5f" },
			{ token_e::eNumber, "1'000_suffix" },
			{ token_e::eNamedLiteral, "true" },
			{ token_e::eNamedLiteral, "false" },
			{ token_e::eNamedLiteral, "nullptr" },
			{ token_e::eIdentifier, "true_value" },
			{ token_e::eIdentifier, "and_value" },
			{ token_e::eKeyword, "for" },
		};
		EXPECT_EQ(lexemes, expected);
	}

	TEST(AssertTokenizer, PreservesTemplatePunctuationRules)
	{
		using azo::debug::detail_assert::token_e;
		using azo::debug::detail_assert::token_t;
		const auto tokens = azo::debug::detail_assert::tokenize("<::name >> >>=", true);
		ASSERT_TRUE(tokens.has_value());
		std::vector<token_t> lexemes;
		std::ranges::copy_if(*tokens,
			std::back_inserter(lexemes),
			[](const token_t & token)
			{
				return token.type != token_e::eWhitespace;
			});

		const std::vector<token_t> expected
		{
			{ token_e::ePunctuation, "<" },
			{ token_e::ePunctuation, "::" },
			{ token_e::eIdentifier, "name" },
			{ token_e::ePunctuation, ">" },
			{ token_e::ePunctuation, ">" },
			{ token_e::ePunctuation, ">>=" },
		};
		EXPECT_EQ(lexemes, expected);
		const auto digraphs = azo::debug::detail_assert::tokenize("<::>");
		ASSERT_TRUE(digraphs.has_value());
		EXPECT_EQ(*digraphs, (std::vector<token_t>{ { token_e::ePunctuation, "<:" }, { token_e::ePunctuation, ":>" } }));
	}

	TEST(AssertTokenizer, RejectsTruncatedLiterals)
	{
		constexpr auto literals = azo::to_array<std::string_view>({
			"'",
			"''",
			"'unterminated",
			"\"unfinished\\",
			R"token(R"tag(text)bad")token",
			"/*unfinished",
			R"token('\x')token",
			R"token('\u123')token",
			R"token('\U1234567')token",
			R"token('\o{123')token",
		});
		for (const auto literal : literals)
		{
			SCOPED_TRACE(literal);
			EXPECT_FALSE(azo::debug::detail_assert::tokenize(literal).has_value());
		}
	}

	TEST(AssertTokenizer, ReadsQuotedLiteralPrefixes)
	{
		constexpr auto literals = azo::to_array<std::string_view>({
			R"token(u8"word")token",
			"L'x'",
			R"token(u"\u0041")token",
			R"token(UR"tag(text " ) other)tag")token",
		});
		for (const auto literal : literals)
		{
			expect_single_string_token(literal);
		}
	}

	TEST(AssertPaths, UsesTheFirstDirectoryToDisambiguate)
	{
		azo::debug::detail_assert::disambiguating_path_handler handler;
		handler.add_path("left/source.cpp");
		handler.add_path("right/source.cpp");
		handler.finalize();
		EXPECT_EQ(handler.resolve_path("left/source.cpp"), "left/source.cpp");
		EXPECT_EQ(handler.resolve_path("right/source.cpp"), "right/source.cpp");
	}

	TEST(AssertPaths, HandlesBasenamesAlongsideQualifiedPaths)
	{
		azo::debug::detail_assert::disambiguating_path_handler handler;
		handler.add_path("source.cpp");
		handler.add_path("left/source.cpp");
		handler.add_path("right/source.cpp");
		handler.finalize();
		EXPECT_EQ(handler.resolve_path("source.cpp"), "source.cpp");
		EXPECT_EQ(handler.resolve_path("left/source.cpp"), "left/source.cpp");
		EXPECT_EQ(handler.resolve_path("right/source.cpp"), "right/source.cpp");
	}

	TEST(AssertPaths, DistinguishesPathsThatAreSuffixesOfOthers)
	{
		azo::debug::detail_assert::disambiguating_path_handler handler;
		handler.add_path("include/source.cpp");
		handler.add_path("project/include/source.cpp");
		handler.finalize();
		EXPECT_EQ(handler.resolve_path("include/source.cpp"), "include/source.cpp");
		EXPECT_EQ(handler.resolve_path("project/include/source.cpp"), "project/include/source.cpp");
	}

	TEST(AssertPaths, NormalizesAliasesBeforeDisambiguation)
	{
		azo::debug::detail_assert::disambiguating_path_handler handler;
		handler.add_path("./build/../include//source.cpp");
		handler.add_path("include/source.cpp");
		handler.add_path("other/source.cpp");
		handler.finalize();
		EXPECT_EQ(handler.resolve_path("./build/../include//source.cpp"), "include/source.cpp");
		EXPECT_EQ(handler.resolve_path("include/source.cpp"), "include/source.cpp");
		EXPECT_EQ(handler.resolve_path("other/source.cpp"), "other/source.cpp");
	}

	TEST(AssertPaths, PreservesRootsDuringParentTraversal)
	{
		using azo::debug::detail_assert::parse_path;
		using azo::debug::detail_assert::path_components;
		EXPECT_EQ(parse_path("/../../source.cpp"), (path_components{ "", "source.cpp" }));
		EXPECT_EQ(parse_path("/build/../../source.cpp"), (path_components{ "", "source.cpp" }));
		EXPECT_EQ(parse_path("./build/../../source.cpp"), (path_components{ "..", "source.cpp" }));
		EXPECT_EQ(parse_path("../build/../source.cpp"), (path_components{ "..", "source.cpp" }));
	}

	TEST(AssertPaths, AliasesDoNotLengthenUniqueNames)
	{
		azo::debug::detail_assert::disambiguating_path_handler handler;
		handler.add_path("include/source.cpp");
		handler.add_path("./include/source.cpp");
		handler.add_path("build/../include/source.cpp");
		handler.finalize();
		EXPECT_EQ(handler.resolve_path("include/source.cpp"), "source.cpp");
		EXPECT_EQ(handler.resolve_path("./include/source.cpp"), "source.cpp");
		EXPECT_EQ(handler.resolve_path("build/../include/source.cpp"), "source.cpp");
	}

	TEST(AssertPaths, DistinguishesAbsoluteAndRelativeNames)
	{
		azo::debug::detail_assert::disambiguating_path_handler handler;
		handler.add_path("include/source.cpp");
		handler.add_path("/include/source.cpp");
		handler.finalize();
		EXPECT_EQ(handler.resolve_path("include/source.cpp"), "include/source.cpp");
		EXPECT_EQ(handler.resolve_path("/include/source.cpp"), "/include/source.cpp");
	}

	TEST(AssertPaths, TraversesAndDestroysDeepSharedSuffixes)
	{
		std::string suffix;
		for (int depth = 0; depth < 4096; ++depth)
		{
			suffix += "/section";
		}

		suffix += "/source.cpp";
		const auto left	 = "left" + suffix;
		const auto right = "right" + suffix;
		azo::debug::detail_assert::disambiguating_path_handler handler;
		handler.add_path(left);
		handler.add_path(right);
		handler.finalize();
		EXPECT_EQ(handler.resolve_path(left), left);
		EXPECT_EQ(handler.resolve_path(right), right);
	}

#ifndef NDEBUG
	TEST(AssertPathsDeath, RejectsInvalidTriePathsBeforeAccessingComponents)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		constexpr const char * expected = "path.back\\(\\) == m_root";
		azo::debug::detail_assert::path_trie trie{ "source.cpp" };
		EXPECT_DEATH(trie.insert({}), expected);
		EXPECT_DEATH(AZO_DISCARD(trie.disambiguate({})), expected);
		EXPECT_DEATH(trie.insert({ "header.hpp" }), expected);
		EXPECT_DEATH(AZO_DISCARD(trie.disambiguate({ "header.hpp" })), expected);
	}
#endif

	TEST(AssertPaths, KeepsOnlyTheNecessarySuffix)
	{
		azo::debug::detail_assert::disambiguating_path_handler handler;
		handler.add_path("/project/lib/first/source.cpp");
		handler.add_path("/project/lib/second/source.cpp");
		handler.add_path("/project/lib/header.hpp");
		handler.add_path("");
		handler.finalize();
		EXPECT_EQ(handler.resolve_path("/project/lib/first/source.cpp"), "first/source.cpp");
		EXPECT_EQ(handler.resolve_path("/project/lib/second/source.cpp"), "second/source.cpp");
		EXPECT_EQ(handler.resolve_path("/project/lib/header.hpp"), "header.hpp");
		EXPECT_TRUE(handler.resolve_path("").empty());
	}

	TEST(AssertPaths, ClonesAndRebuildsIndependentMaps)
	{
		azo::debug::detail_assert::disambiguating_path_handler handler;
		handler.add_path("left/source.cpp");
		handler.add_path("left/source.cpp");
		handler.finalize();
		auto clone = handler.clone();
		handler.add_path("right/source.cpp");
		handler.finalize();
		EXPECT_EQ(clone->resolve_path("left/source.cpp"), "source.cpp");
		EXPECT_EQ(handler.resolve_path("left/source.cpp"), "left/source.cpp");
		EXPECT_EQ(handler.resolve_path("right/source.cpp"), "right/source.cpp");
	}

	TEST(AssertPlatform, OwnsErrnoMessagesAcrossCalls)
	{
		const auto missing = azo::debug::detail_assert::strerror_wrapper(ENOENT);
		const auto denied  = azo::debug::detail_assert::strerror_wrapper(EACCES);
		EXPECT_EQ(missing, std::generic_category().message(ENOENT));
		EXPECT_EQ(denied, std::generic_category().message(EACCES));
		EXPECT_NE(missing, denied);
		EXPECT_EQ(missing, azo::debug::detail_assert::strerror_wrapper(ENOENT));
	}

	TEST(AssertPlatform, RejectsInvalidTerminalDescriptors)
	{
		EXPECT_EQ(azo::debug::terminal_width(-1), 0);
		EXPECT_FALSE(azo::debug::isatty(-1));
	}

	TEST(AssertPrinting, HandlesEmptyColumns)
	{
		using azo::debug::detail_assert::wrapped_print;
		const auto & scheme = azo::debug::color_scheme::Blank;
		EXPECT_TRUE(wrapped_print({}, scheme).empty());
		EXPECT_TRUE(wrapped_print({ { 3, {} }, { 2, { { "", "" } } } }, scheme).empty());
	}

	TEST(AssertPrinting, ExcludesNewlinesFromColumnWidths)
	{
		EXPECT_EQ(azo::debug::detail_assert::wrapped_print({ { 4, { { "", "a\nb" } } }, { 1, { { "", "XY" } } } }, azo::debug::color_scheme::Blank),
			"a    X\nb    Y\n");
	}

	TEST(AssertPrinting, RightAlignsTheLastVisibleColumn)
	{
		EXPECT_EQ(azo::debug::detail_assert::wrapped_print({ { 1, { { "", "A" } } }, { 3, { { "", "x\nyy" } }, true } }, azo::debug::color_scheme::Blank),
			"A   x\n   yy\n");
	}

	TEST(AssertPrinting, NewlineAtWrapBoundaryDoesNotAddABlankRow)
	{
		using azo::debug::detail_assert::wrapped_print;
		const auto & scheme = azo::debug::color_scheme::Blank;
		EXPECT_EQ(wrapped_print({ { 3, { { "", "abc\nd" } } } }, scheme), "abc\nd\n");
		EXPECT_EQ(wrapped_print({ { 3, { { "", "abc" }, { "", "\nd" } } } }, scheme), "abc\nd\n");
		EXPECT_EQ(wrapped_print({ { 3, { { "", "abc\n\nd" } } } }, scheme), "abc\n\nd\n");
	}

	TEST(AssertPrinting, PreservesStylesAcrossBlocksAndWrappedRows)
	{
		const auto & scheme = azo::debug::color_scheme::AnsiBasic;
		const auto printed =
			azo::debug::detail_assert::wrapped_print({ { 3, { { scheme.string, scheme.highlight_insert, "ab" }, { scheme.number, "cd" } } } }, scheme);
		EXPECT_EQ(printed,
			microfmt::format(
				"{}{}ab{}{}c{}\n{}d{}\n", scheme.highlight_insert, scheme.string, scheme.reset, scheme.number, scheme.reset, scheme.number, scheme.reset));
	}

	TEST(AssertPrinting, EmptyFragmentsDoNotEmitStyleEscapes)
	{
		const auto & scheme = azo::debug::color_scheme::AnsiBasic;
		EXPECT_EQ(azo::debug::detail_assert::wrapped_print({ { 4, { { scheme.string, scheme.highlight_insert, "\n" } } } }, scheme), "\n");
	}

	TEST(AssertPrinting, OmitsUnusedTrailingColumns)
	{
		using azo::debug::detail_assert::wrapped_print;
		const auto & scheme = azo::debug::color_scheme::Blank;
		EXPECT_EQ(wrapped_print({ { 2, { { "", "a" }, { "", "bc" }, { "", "d" } } }, { 2, { { "", "Z" } } }, { 4, {} } }, scheme), "ab Z\ncd\n");
		EXPECT_EQ(wrapped_print({ { 2, {} }, { 2, { { "", "x" } } }, { 3, {} } }, scheme), "   x\n");
	}

	TEST(AssertPrintingDeath, RejectsNonemptyZeroWidthColumns)
	{
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		using azo::debug::detail_assert::wrapped_print;
		const auto & scheme				= azo::debug::color_scheme::Blank;
		constexpr const char * expected = "Cannot wrap a nonempty column with zero width";
		EXPECT_DEATH(AZO_DISCARD(wrapped_print({ { 0, { { "", "x" } } } }, scheme)), expected);
		EXPECT_DEATH(AZO_DISCARD(wrapped_print({ { 0, { { "", "\n" } } } }, scheme)), expected);
		EXPECT_EQ(wrapped_print({ { 0, { { "", "" } } }, { 1, { { "", "x" } } } }, scheme), " x\n");
		EXPECT_TRUE(wrapped_print({ { 0, {} } }, scheme).empty());
	}
} // namespace
