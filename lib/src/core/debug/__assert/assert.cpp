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
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/__assert/platform.hpp"
#include "azoth/core/debug/__assert/stringification.hpp"
#include "azoth/core/debug/__assert/utilities.hpp"

#include <azoth/core/debug/assert.hpp>

// Copyright (c) 2021-2025 Jeremy Rifkin under the MIT license
// https://github.com/jeremy-rifkin/libassert

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#if defined(__has_include) && __has_include(<cpptrace/basic.hpp>)
	#include <cpptrace/basic.hpp>
#else
	#include <cpptrace/cpptrace.hpp>
#endif

#include "analysis.hpp"
#include "common.hpp"
#include "microfmt.hpp"
#include "paths.hpp"
#include "platform.hpp"
#include "printing.hpp"
#include "utils.hpp"

#if AZO_ASSERT_IS_MSVC
	// Suppress the wchar-to-char conversion warning.
	#pragma warning(disable : 4244)
#endif

using namespace std::string_literals;
using namespace std::string_view_literals;

// Expands the errno macro before stringizing. A function cannot.
#define STR_(x) #x
#define STR(x)	STR_(x)

namespace azo::debug::detail_assert
{
	constexpr std::string_view AzoAssertDetailPrefix = "azo::debug::detail_assert::";

	namespace
	{
		auto get_trace_window(const cpptrace::stacktrace & trace)
		{
			// Filter after capture because inlining and platforms blur the boundaries.
			std::size_t start = 0;
			std::size_t end	  = trace.frames.size() - 1;
			std::size_t index = 0;
			for (const cpptrace::stacktrace_frame & frame : trace.frames)
			{
				if (frame.symbol.contains(AzoAssertDetailPrefix))
				{
					start = index + 1;
				}

				if (frame.symbol == "main" || frame.symbol.starts_with("main("))
				{
					end = index;
				}

				++index;
			}

			return std::pair(start, end);
		}

		using frame_span = std::span<const cpptrace::stacktrace_frame>;

		struct trace_columns
		{
			std::size_t frame_width;
			std::size_t line_number_width;
			std::size_t file_length;
		};

		// Frames to skip when one frame repeats four or more times. The first and last of the run stay.
		std::size_t recursion_to_fold(frame_span window, frame_span::iterator frameIt)
		{
			if (std::distance(frameIt, window.end()) <= 4)
			{
				return 0;
			}

			auto probe = std::next(frameIt);
			while (probe != window.end() && *probe == *frameIt && probe->symbol != "??")
			{
				++probe;
			}

			const auto run = static_cast<std::size_t>(std::distance(frameIt, probe));

			return run >= 4 ? run - 2 : 0;
		}

		std::string recursion_fold_banner(std::size_t folded, const color_scheme & scheme)
		{
			const std::string s = microfmt::format("| {} layers of recursion were folded |", folded);
			std::string banner	= microfmt::format("{}|{<{}}|{}\n", scheme.accent, s.size() - 2, "", scheme.reset);
			banner += microfmt::format("{}{}{}\n", scheme.accent, s, scheme.reset);
			banner += microfmt::format("{}|{<{}}|{}\n", scheme.accent, s.size() - 2, "", scheme.reset);

			return banner;
		}

		// Wide terminals use columns. Narrow ones split lines.
		std::string format_frame(const cpptrace::stacktrace_frame & frame, std::size_t frameNumber, const trace_columns & columns, int termWidth,
			const color_scheme & scheme, path_handler * pathHandler)
		{
			const std::string lineNumber = frame.line.has_value() ? std::to_string(frame.line.value()) : "?";
			const std::string signature	 = prettify_type(frame.symbol);
			if (termWidth >= 50)
			{
				auto sig = highlight_blocks(signature + "(", scheme); // The opening parenthesis makes the highlighter recognize a call.
				sig.pop_back();
				const std::size_t left = 1 + columns.frame_width;
				const std::size_t lineNumberWidth = std::ranges::max(lineNumber.size(), columns.line_number_width);
				const std::size_t remainingWidth  = termWidth - (left + lineNumberWidth + 2 /* spaces */ + 1 /* : */);
				const std::size_t fileWidth		  = std::ranges::min({ columns.file_length, remainingWidth / 2, columns.file_length });
				AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(remainingWidth >= 2);
				const std::size_t sigWidth = remainingWidth - fileWidth;
				std::vector<highlight_block> locationBlocks =
					concat({ { "", std::string(pathHandler->resolve_path(frame.filename)) + ":" } }, highlight_blocks(lineNumber, scheme));
				return wrapped_print(
					{
						{ left, { { "", "#" }, { scheme.number, std::to_string(frameNumber) } }, true },
						{ fileWidth + 1 + lineNumberWidth, locationBlocks },
						{ sigWidth, sig },
					},
					scheme);
			}

			auto sig = detail_assert::highlight(signature + "(", scheme); // The opening parenthesis makes the highlighter recognize a call.
			sig		 = sig.substr(0, sig.rfind('('));

			return microfmt::format("#{}{>2}{} {}\n      at {}:{}{}{}\n",
				scheme.number,
				frameNumber,
				scheme.reset,
				sig,
				pathHandler->resolve_path(frame.filename),
				scheme.number,
				lineNumber,
				scheme.reset // Color "?" for unknown line numbers too.
			);
		}

		[[nodiscard]] std::string print_stacktrace(const cpptrace::stacktrace & trace, int termWidth, const color_scheme & scheme, path_handler * pathHandler)
		{
			if (trace.empty())
			{
				return "Empty stacktrace.\n";
			}

			// [start, end] is an inclusive range
			auto [start, end]		= get_trace_window(trace);
			const frame_span window = std::span(trace.frames).subspan(start, end - start + 1);
			constexpr std::size_t hardMaxFileLength = 50;
			std::size_t maxFileLength				= 0;
			for (const cpptrace::stacktrace_frame & frame : window)
			{
				maxFileLength = std::ranges::max(pathHandler->resolve_path(frame.filename).size(), maxFileLength);
			}

			const auto maxLineNumber = std::ranges::max_element(window,
				[](const cpptrace::stacktrace_frame & a, const cpptrace::stacktrace_frame & b)
				{
					return a.line.value_or(0) < b.line.value_or(0);
				})->line;

			const trace_columns columns
			{
				.frame_width	   = n_digits(end - start),
				.line_number_width = n_digits(maxLineNumber.value_or(0)),
				.file_length	   = std::ranges::min(maxFileLength, hardMaxFileLength),
			};

			std::string stacktrace;
			for (auto frameIt = window.begin(); frameIt != window.end(); ++frameIt)
			{
				const std::size_t recursionFolded = recursion_to_fold(window, frameIt);
				const std::size_t frameNumber	  = static_cast<std::size_t>(std::distance(window.begin(), frameIt)) + 1;
				stacktrace += format_frame(*frameIt, frameNumber, columns, termWidth, scheme, pathHandler);
				if (recursionFolded != 0u)
				{
					std::advance(frameIt, recursionFolded);
					stacktrace += recursion_fold_banner(recursionFolded, scheme);
				}
			}

			return stacktrace;
		}

		constexpr int MinTermWidth		  = 50;
		constexpr std::size_t WhereIndent = 8;

		// First-use initialization avoids a throwing static initializer.
		std::string & arrow()
		{
			static std::string s_Separator = "=>";

			return s_Separator;
		}

		std::atomic_bool g_DoDiffHighlighting = false;

		// Print a where clause only when the value says more than the expression text.
		bool is_useful_where_clause(bool multipleFormats, std::string_view expression, std::string_view stringification)
		{
			return multipleFormats || (expression != stringification && trim_suffix(expression) != stringification);
		}

		std::optional<std::size_t> wrapped_expression_width(std::size_t termWidth, std::size_t expressionWidth, bool limitWidth)
		{
			if (termWidth < MinTermWidth)
			{
				return std::nullopt;
			}

			auto available			  = termWidth - WhereIndent;
			const auto separatorWidth = arrow().size();
			if (separatorWidth >= available)
			{
				return std::nullopt;
			}

			available -= separatorWidth;
			if (available <= 2)
			{
				return std::nullopt;
			}

			available -= 2;

			// Limit lw to about half the screen.
			if (limitWidth)
			{
				const auto overhead	 = termWidth - available;
				const auto halfWidth = termWidth / 2;
				if (halfWidth > overhead)
				{
					expressionWidth = std::ranges::min(expressionWidth, halfWidth - overhead);
				}
			}

			if (expressionWidth == 0 || expressionWidth >= available)
			{
				return std::nullopt;
			}

			return expressionWidth;
		}

		void print_where_clause(std::string & where, std::size_t termWidth, std::size_t lw, const color_scheme & scheme, std::string_view exprStr,
			std::string_view stringification, std::optional<std::string_view> diffAgainst)
		{
			auto highlighted = highlight_blocks(stringification, scheme);
			if (g_DoDiffHighlighting && diffAgainst)
			{
				if (auto res = diff(highlight_blocks(*diffAgainst, scheme), highlighted, scheme))
				{
					highlighted = *std::move(res);
				}
			}

			const auto expressionWidth = wrapped_expression_width(termWidth, lw, true);
			if (expressionWidth)
			{
				where += wrapped_print(
					{
						{ WhereIndent - 1, { { "", "" } } }, // 8 space indent, wrapper will add a space
						{ *expressionWidth, highlight_blocks(exprStr, scheme) },
						{ arrow().size(), { { "", arrow() } } },
						{ termWidth - *expressionWidth - 8 /* indent */ - (arrow().size() + 2) /* arrow */, highlighted },
					},
					scheme);
			}
			else
			{
				where += microfmt::format("        {}{<{}} {} ", detail_assert::highlight(exprStr, scheme), lw - exprStr.size(), "", arrow());
				where += microfmt::format("{}\n", indent(detail_assert::combine_blocks(highlighted, scheme), WhereIndent + lw + arrow().size() + 2, ' ', true));
			}
		}

		[[nodiscard]] std::string print_binary_diagnostics(
			const binary_diagnostics_descriptor & diagnostics, std::size_t termWidth, const color_scheme & scheme)
		{
			const auto & [leftExpression, rightExpression, leftStringification, rightStringification, multipleFormats] = diagnostics;

			const bool usefulLeft  = is_useful_where_clause(multipleFormats, leftExpression, leftStringification);
			const bool usefulRight = is_useful_where_clause(multipleFormats, rightExpression, rightStringification);

			std::string where;
			if (!usefulLeft && !usefulRight)
			{
				return where;
			}

			std::size_t lw = std::ranges::max(usefulLeft ? leftExpression.size() : 0, usefulRight ? rightExpression.size() : 0);
			where += "    Where:\n";
			auto left  = usefulLeft ? std::optional<std::string_view>(leftStringification) : std::nullopt;
			auto right = usefulRight ? std::optional<std::string_view>(rightStringification) : std::nullopt;
			if (left)
			{
				print_where_clause(where, termWidth, lw, scheme, leftExpression, *left, right);
			}

			if (right)
			{
				print_where_clause(where, termWidth, lw, scheme, rightExpression, *right, left);
			}

			return where;
		}

		[[nodiscard]] std::string print_extra_diagnostics(
			const std::vector<extra_diagnostic> & extraDiagnostics, std::size_t termWidth, const color_scheme & scheme)
		{
			std::string output = "    Extra diagnostics:\n";
			std::size_t lw	   = 0;
			for (const auto & entry : extraDiagnostics)
			{
				lw = std::ranges::max(lw, entry.expression.size());
			}

			const auto expressionWidth = wrapped_expression_width(termWidth, lw, false);
			for (const auto & entry : extraDiagnostics)
			{
				if (expressionWidth)
				{
					output += wrapped_print(
						{
							{ 7, { { "", "" } } }, // 8 space indent, wrapper will add a space
							{ *expressionWidth, highlight_blocks(entry.expression, scheme) },
							{ arrow().size(), { { "", arrow() } } },
							{
								termWidth - *expressionWidth - 8 /* indent */ - (arrow().size() + 2) /* arrow */,
								highlight_blocks(entry.stringification, scheme),
							},
						},
						scheme);
				}
				else
				{
					output += microfmt::format("        {}{<{}} {} {}\n",
						detail_assert::highlight(entry.expression, scheme),
						lw - entry.expression.length(),
						"",
						arrow(),
						indent(detail_assert::highlight(entry.stringification, scheme), WhereIndent + lw + arrow().size() + 2, ' ', true));
				}
			}

			return output;
		}
	} // namespace
} // namespace azo::debug::detail_assert

namespace azo::debug
{
	// constinit: every member is a string_view over a literal so nothing throws before main.
	AZO_CORE_API constinit const color_scheme color_scheme::AnsiBasic{
		.string						 = BasicGreen,
		.escape						 = BasicBlue,
		.keyword					 = BasicPurpl,
		.named_literal				 = BasicOrange,
		.number						 = BasicCyan,
		.punctuation				 = ""sv,				 // sv: the const char* overload is not noexcept and breaks constant initialization.
		.operator_token				 = BasicPurpl,
		.call_identifier			 = BasicBlue,
		.scope_resolution_identifier = BasicBlue,
		.identifier					 = BasicBlue,
		.accent						 = BasicBlue,
		.unknown					 = BasicRed,
		.highlight_delete			 = BasicHighlightRed,
		.highlight_insert			 = BasicHighlightGreen,
		.highlight_replace			 = BasicHighlightYellow,
		.reset						 = Reset,
	};

	AZO_CORE_API constinit const color_scheme color_scheme::AnsiRgb{
		.string						 = RgbGreen,
		.escape						 = RgbBlue,
		.keyword					 = RgbPurpl,
		.named_literal				 = RgbOrange,
		.number						 = RgbCyan,
		.punctuation				 = ""sv,
		.operator_token				 = RgbPurpl,
		.call_identifier			 = RgbBlue,
		.scope_resolution_identifier = RgbYellow,
		.identifier					 = RgbBlue,
		.accent						 = RgbBlue,
		.unknown					 = RgbRed,
		.highlight_delete			 = BasicHighlightRed,
		.highlight_insert			 = BasicHighlightGreen,
		.highlight_replace			 = BasicHighlightYellow,
		.reset						 = Reset,
	};

	AZO_CORE_API const color_scheme color_scheme::Blank;

	namespace
	{
		std::mutex g_ColorSchemeMutex;
		color_scheme g_CurrentColorScheme = color_scheme::AnsiRgb;
	} // namespace

	AZO_CORE_API void set_color_scheme(const color_scheme & scheme)
	{
		std::unique_lock lock(g_ColorSchemeMutex);
		g_CurrentColorScheme = scheme;
	}

	AZO_CORE_API const color_scheme & get_color_scheme()
	{
		std::unique_lock lock(g_ColorSchemeMutex);

		return g_CurrentColorScheme;
	}

	void set_diff_highlighting(bool dff)
	{
		detail_assert::g_DoDiffHighlighting = dff;
	}

	AZO_CORE_API void set_separator(std::string_view separator)
	{
		detail_assert::arrow() = separator;
	}

	[[nodiscard]] std::string highlight(std::string_view expression, const color_scheme & scheme)
	{
		return detail_assert::highlight(expression, scheme);
	}

	namespace
	{
		std::atomic g_CurrentPathMode = path_mode::eDisambiguated;
	} // namespace

	AZO_CORE_API void set_path_mode(path_mode mode)
	{
		g_CurrentPathMode = mode;
	}

	path_mode get_path_mode()
	{
		return g_CurrentPathMode;
	}

	namespace detail_assert
	{
		namespace
		{
			std::unique_ptr<detail_assert::path_handler> new_path_handler(path_mode mode = get_path_mode())
			{
				switch (mode)
				{
				case path_mode::eDisambiguated: return std::make_unique<disambiguating_path_handler>();
				case path_mode::eBasename:		return std::make_unique<basename_path_handler>();
				case path_mode::eFull:
				default:						return std::make_unique<identity_path_handler>();
				}
			}
		} // namespace
	} // namespace detail_assert

	[[noreturn]] AZO_CORE_API void default_failure_handler(const assertion_info & info)
	{
		enable_virtual_terminal_processing_if_needed(); // for terminal colors on windows
		std::string message = info.to_string(terminal_width(StderrFileno), isatty(StderrFileno) ? get_color_scheme() : color_scheme::Blank);
		std::cerr << message << '\n' << std::flush;

		switch (info.type)
		{
		case assert_type::eAssertion:
		case assert_type::eDebugAssertion:
		case assert_type::eAssumption:
		case assert_type::ePanic:
		case assert_type::eUnreachable:
			AZO_DISCARD(fflush(stderr));
			std::abort();
			// The debug CRT lets a user ignore the abort.
			break;
		default: AZO_ASSERT_PRIMITIVE_PANIC("Unknown assertion type in assertion failure handler");
		}
	}

	namespace detail_assert
	{
		namespace
		{
			auto & get_failure_handler()
			{
				static std::atomic s_Handler = default_failure_handler;

				return s_Handler;
			}
		} // namespace
	} // namespace detail_assert

	AZO_CORE_API
	handler_ptr get_failure_handler()
	{
		return detail_assert::get_failure_handler();
	}

	AZO_CORE_API
	void set_failure_handler(handler_ptr handler)
	{
		detail_assert::get_failure_handler() = handler;
	}

	namespace detail_assert
	{
		AZO_CORE_API void fail(const assertion_info & info)
		{
			detail_assert::get_failure_handler().load()(info);
		}
	} // namespace detail_assert

	namespace detail_assert
	{
		namespace
		{
			[[nodiscard]] constexpr std::string_view host_macro_name(const assert_type kind) AZO_NOEXCEPT
			{
				switch (kind)
				{
				case assert_type::eDebugAssertion: return "ASSERT";
				case assert_type::eAssertion:	   return "ENFORCE";
				case assert_type::eAssumption:	   return "ASSUME";
				case assert_type::eUnreachable:	   return "UNREACHABLE";
				case assert_type::ePanic:
				default:						   return "PANIC";
				}
			}

			template <assert_type Kind>
			constexpr assert_static_parameters HostParams
			{
				.macro_name	  = host_macro_name(Kind),
				.type		  = Kind,
				.expr_str	  = "",
				.location	  = source_location{},
				.args_strings = {},
			};

			[[nodiscard]] const assert_static_parameters * host_params(const assert_type kind) AZO_NOEXCEPT
			{
				switch (kind)
				{
				case assert_type::eDebugAssertion: return &HostParams<assert_type::eDebugAssertion>;
				case assert_type::eAssertion:	   return &HostParams<assert_type::eAssertion>;
				case assert_type::eAssumption:	   return &HostParams<assert_type::eAssumption>;
				case assert_type::eUnreachable:	   return &HostParams<assert_type::eUnreachable>;
				case assert_type::ePanic:
				default:						   return &HostParams<assert_type::ePanic>;
				}
			}
		} // namespace
	} // namespace detail_assert

	AZO_CORE_API void report_host_assert(
		const char * file, const std::uint32_t line, const assert_type kind, const char * expression, const char * message) AZO_NOEXCEPT
	{
		assertion_info info(detail_assert::host_params(kind), detail_assert::generate_trace(), 0);
		info.expression_string = expression != nullptr ? expression : "";
		info.file_name		   = file != nullptr ? file : "";
		info.line			   = line;
		if (message != nullptr)
		{
			detail_assert::set_message(info, message);
		}

		detail_assert::fail(info);
	}

	binary_diagnostics_descriptor::binary_diagnostics_descriptor() = default;

	binary_diagnostics_descriptor::binary_diagnostics_descriptor(std::string_view leftExpression, std::string_view rightExpression,
		std::string && leftStringification, std::string && rightStringification, bool multipleFormats)
		: left_expression(leftExpression),
		  right_expression(rightExpression),
		  left_stringification(std::move(leftStringification)),
		  right_stringification(std::move(rightStringification)),
		  multiple_formats(multipleFormats)
	{
	}

	binary_diagnostics_descriptor::~binary_diagnostics_descriptor()													= default;
	binary_diagnostics_descriptor::binary_diagnostics_descriptor(const binary_diagnostics_descriptor &)				= default;
	binary_diagnostics_descriptor::binary_diagnostics_descriptor(binary_diagnostics_descriptor &&) AZO_NOEXCEPT			= default;
	binary_diagnostics_descriptor & binary_diagnostics_descriptor::operator=(const binary_diagnostics_descriptor &) = default;
	binary_diagnostics_descriptor & binary_diagnostics_descriptor::operator=(binary_diagnostics_descriptor &&) AZO_NOEXCEPT_COND(
		std::is_nothrow_move_assignable_v<std::string>) = default;
} // namespace azo::debug

namespace azo::debug
{

	namespace detail_assert
	{
		struct trace_holder
		{
			std::variant<cpptrace::raw_trace, cpptrace::stacktrace> trace; // Resolved on first use.

			explicit trace_holder(cpptrace::raw_trace rawTrace) : trace(rawTrace) {};

			[[nodiscard]] const cpptrace::raw_trace & get_raw_trace() const
			{
				AZO_ASSERT_PRIMITIVE_ASSERT(std::holds_alternative<cpptrace::raw_trace>(trace),
					"get_raw_trace may only be called before get_stacktrace is called because that resolves the trace internally");

				return std::get<cpptrace::raw_trace>(trace);
			}

			const cpptrace::stacktrace & get_stacktrace()
			{
				if (std::holds_alternative<cpptrace::raw_trace>(trace))
				{
					auto rawTrace = std::move(std::get<cpptrace::raw_trace>(trace));
					trace		  = rawTrace.resolve();
				}

				return std::get<cpptrace::stacktrace>(trace);
			}
		};

		void trace_holder_deleter::operator()(trace_holder * ptr)
		{
			// trace_holder is incomplete in the header so unique_ptr deletes through here.
			std::default_delete<trace_holder>{}(ptr);
		}

		AZO_ASSERT_ATTR_NOINLINE std::unique_ptr<trace_holder, trace_holder_deleter> generate_trace()
		{
			return std::unique_ptr<trace_holder, trace_holder_deleter>(new trace_holder(cpptrace::generate_raw_trace(1)), trace_holder_deleter{});
		}

		void set_message(assertion_info & info, const char * value)
		{
			if (value == nullptr)
			{
				info.message = "(nullptr)";
				return;
			}

			info.message = value;
		}

		void set_message(assertion_info & info, std::string_view value)
		{
			info.message = value;
		}

		void process_arg(assertion_info & info, std::size_t /*index*/, sv_span /*argsStrings*/, const pretty_function_name_wrapper & t)
		{
			info.function = t.pretty_function;
		}

		void process_args(assertion_info & /*info*/, sv_span /*argsStrings*/) {}

		constexpr std::string_view ErrnoExpansion = STR(errno);
		static_assert(std::is_same_v<decltype(errno), int &>);

		extra_diagnostic make_extra_diagnostic(std::string_view expression, int value)
		{
			if (expression == ErrnoExpansion)
			{
				return {
					.expression		 = "errno",
					.stringification = microfmt::format("{>2:} \"{}\"", value, strerror_wrapper(value)),
				};
			}

			return {
				.expression		 = expression,
				.stringification = generate_stringification(value),
			};
		}
	} // namespace detail_assert

	using namespace detail_assert;

	AZO_ASSERT_ATTR_NOINLINE assertion_info::assertion_info(const assert_static_parameters * staticParams,
		std::unique_ptr<detail_assert::trace_holder, detail_assert::trace_holder_deleter> trace, std::size_t nArgs)
		: macro_name(staticParams->macro_name),
		  type(staticParams->type),
		  expression_string(staticParams->expr_str),
		  file_name(staticParams->location.file_name()),
		  line(staticParams->location.line()),
		  function("<error>"),
		  n_args(nArgs),
		  m_trace(trace.release())
	{
	}

	assertion_info::~assertion_info() = default;

	assertion_info::assertion_info(const assertion_info & other)
		: macro_name(other.macro_name),
		  type(other.type),
		  expression_string(other.expression_string),
		  file_name(other.file_name),
		  line(other.line),
		  function(other.function),
		  message(other.message),
		  binary_diagnostics(other.binary_diagnostics),
		  extra_diagnostics(other.extra_diagnostics),
		  n_args(other.n_args),
		  m_trace(other.m_trace ? std::make_unique<trace_holder>(*other.m_trace) : nullptr),
		  m_pathHandler(other.m_pathHandler ? other.m_pathHandler->clone() : nullptr)
	{
	}

	assertion_info::assertion_info(assertion_info &&) AZO_NOEXCEPT = default;

	assertion_info & assertion_info::operator=(const assertion_info & other)
	{
		// Copy then move so self-assignment cannot destroy the owning members midway.
		return *this = assertion_info(other);
	}

	assertion_info & assertion_info::operator=(assertion_info &&) AZO_NOEXCEPT_COND(std::is_nothrow_move_assignable_v<decltype(message)> &&
																		   std::is_nothrow_move_assignable_v<decltype(binary_diagnostics)> &&
																		   std::is_nothrow_move_assignable_v<decltype(extra_diagnostics)>) = default;

	path_handler * assertion_info::getPathHandler() const
	{
		if (!m_pathHandler)
		{
			m_pathHandler = new_path_handler();
			// A handler such as the disambiguating one needs every path.
			if (m_pathHandler->has_add_path())
			{
				m_pathHandler->add_path(file_name);
				const auto & stacktrace = get_stacktrace();
				for (const auto & frame : stacktrace.frames)
				{
					m_pathHandler->add_path(frame.filename);
				}

				m_pathHandler->finalize();
			}
		}

		return m_pathHandler.get();
	}

	std::string_view assertion_info::action() const
	{
		switch (type)
		{
		case assert_type::eDebugAssertion: return "Debug Assertion failed";
		case assert_type::eAssertion:	   return "Assertion failed";
		case assert_type::eAssumption:	   return "Assumption failed";
		case assert_type::ePanic:		   return "Panic";
		case assert_type::eUnreachable:	   return "Unreachable reached";
		default:						   return "Unknown assertion";
		}
	}

	const cpptrace::raw_trace & assertion_info::get_raw_trace() const
	{
		AZO_ASSERT_PRIMITIVE_ASSERT(m_trace != nullptr);

		return m_trace->get_raw_trace();
	}

	const cpptrace::stacktrace & assertion_info::get_stacktrace() const
	{
		AZO_ASSERT_PRIMITIVE_ASSERT(m_trace != nullptr);

		return m_trace->get_stacktrace();
	}

	std::string assertion_info::header(int width, const color_scheme & scheme) const
	{
		return tagline(scheme) + statement(scheme) + print_binary_diagnostics(width, scheme) + print_extra_diagnostics(width, scheme);
	}

	std::string assertion_info::tagline(const color_scheme & scheme) const
	{
		const auto prettifiedFunction = prettify_type(std::string(function));
		if (message && !message->empty())
		{
			return microfmt::format("{} at {}:{}: {}: {}\n",
				action(),
				getPathHandler()->resolve_path(file_name),
				line,
				detail_assert::highlight(prettifiedFunction, scheme),
				*message);
		}

		return microfmt::format(
			"{} at {}:{}: {}:\n", action(), getPathHandler()->resolve_path(file_name), line, detail_assert::highlight(prettifiedFunction, scheme));
	}

	std::string assertion_info::location() const
	{
		return microfmt::format("{}:{}", getPathHandler()->resolve_path(file_name), line);
	}

	std::string assertion_info::statement(const color_scheme & scheme) const
	{
		std::string_view extraArgs;
		if (n_args > 0)
		{
			extraArgs = expression_string.empty() ? "..." : ", ...";
		}

		return microfmt::format("    {}\n", detail_assert::highlight(microfmt::format("{}({}{});", macro_name, expression_string, extraArgs), scheme));
	}

	std::string assertion_info::print_binary_diagnostics(int width, const color_scheme & scheme) const
	{
		if (binary_diagnostics)
		{
			return azo::debug::detail_assert::print_binary_diagnostics(*binary_diagnostics, static_cast<std::size_t>(std::max(width, 0)), scheme);
		}

		return "";
	}

	std::string assertion_info::print_extra_diagnostics(int width, const color_scheme & scheme) const
	{
		if (!extra_diagnostics.empty())
		{
			return azo::debug::detail_assert::print_extra_diagnostics(extra_diagnostics, static_cast<std::size_t>(std::max(width, 0)), scheme);
		}

		return "";
	}

	std::string assertion_info::print_stacktrace(int width, const color_scheme & scheme) const
	{
		return azo::debug::detail_assert::print_stacktrace(get_stacktrace(), std::max(width, 0), scheme, getPathHandler());
	}

	std::string assertion_info::to_string(int width, const color_scheme & scheme) const
	{
		std::string output;
		output += tagline(scheme);
		output += statement(scheme);
		output += print_binary_diagnostics(width, scheme);
		output += print_extra_diagnostics(width, scheme);
		output += "\nStack trace:\n";
		output += print_stacktrace(width, scheme);

		return output;
	}

} // namespace azo::debug

namespace azo::debug
{
	[[nodiscard]] AZO_ASSERT_ATTR_NOINLINE std::string stacktrace(int width, const color_scheme & scheme, std::size_t skip)
	{
		auto trace = cpptrace::generate_trace(skip + 1);
		detail_assert::identity_path_handler handler;

		return print_stacktrace(trace, std::max(width, 0), scheme, &handler);
	}

	[[nodiscard]] std::string print_stacktrace(const cpptrace::stacktrace & trace, int width, const color_scheme & scheme, path_mode mode)
	{
		auto pathHandler = new_path_handler(mode);

		// A handler such as the disambiguating one needs every path.
		if (pathHandler->has_add_path())
		{
			for (const auto & frame : trace.frames)
			{
				pathHandler->add_path(frame.filename);
			}

			pathHandler->finalize();
		}

		return print_stacktrace(trace, std::max(width, 0), scheme, pathHandler.get());
	}

} // namespace azo::debug
