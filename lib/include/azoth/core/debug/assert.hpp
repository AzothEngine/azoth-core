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

#ifndef AZO_ASSERT_HPP
#define AZO_ASSERT_HPP

// Copyright (c) 2021-2025 Jeremy Rifkin under the MIT license
// https://github.com/jeremy-rifkin/libassert

#include "azoth/core/debug/__assert/assert-macros.hpp" // IWYU pragma: export
#include "azoth/core/debug/__assert/expression-decomposition.hpp"
#include "azoth/core/debug/__assert/platform.hpp"
#include "azoth/core/debug/__assert/stringification.hpp"
#include "azoth/core/debug/__assert/utilities.hpp"
#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"


#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__has_include) && __has_include(<cpptrace/forward.hpp>)
	#include <cpptrace/forward.hpp>
#else
	#include <cpptrace/cpptrace.hpp>
#endif

#if AZO_ASSERT_IS_MSVC
	#pragma warning(push)
	// MSVC warns about STL types in exported classes and their bases.
	#pragma warning(disable : 4251; disable : 4275)
#endif

namespace azo::debug
{
	/**
	 * \brief Returns zero on error.
	 */
	[[nodiscard]] AZO_CORE_API int terminal_width(int fd);

	AZO_CORE_API void enable_virtual_terminal_processing_if_needed();

	inline constexpr int StdinFileno  = 0;
	inline constexpr int StdoutFileno = 1;
	inline constexpr int StderrFileno = 2;

	AZO_CORE_API bool isatty(int fd);

	AZO_CORE_API bool is_debugger_present() AZO_NOEXCEPT;

	enum class debugger_check_mode : std::uint8_t
	{
		eCheckOnce, //!< Keeps the first result even if a debugger attaches later.
		eCheckEveryTime,
	};

	AZO_CORE_API void set_debugger_check_mode(debugger_check_mode mode) AZO_NOEXCEPT;

	template <typename T>
	[[nodiscard]] std::string_view type_name() AZO_NOEXCEPT
	{
		return detail_assert::type_name<T>();
	}

	template <typename T>
	[[nodiscard]] std::string pretty_type_name()
	{
		return detail_assert::prettify_type(std::string(detail_assert::type_name<T>()));
	}

	template <typename T>
	[[nodiscard]] std::string stringify(const T & t)
	{
		return detail_assert::generate_stringification(t);
	}

	/**
	 * \brief Borrowed strings must outlive the color scheme.
	 */
	struct color_scheme
	{
		std::string_view string;
		std::string_view escape;
		std::string_view keyword;
		std::string_view named_literal;
		std::string_view number;
		std::string_view punctuation;
		std::string_view operator_token;
		std::string_view call_identifier;
		std::string_view scope_resolution_identifier;
		std::string_view identifier;
		std::string_view accent;
		std::string_view unknown;
		std::string_view highlight_delete;
		std::string_view highlight_insert;
		std::string_view highlight_replace;
		std::string_view reset;
		bool operator==(const color_scheme &) const = default;

		AZO_CORE_API const static color_scheme AnsiBasic;
		AZO_CORE_API const static color_scheme AnsiRgb;
		AZO_CORE_API const static color_scheme Blank;
	};

	AZO_CORE_API void set_color_scheme(const color_scheme & /*scheme*/);
	AZO_CORE_API const color_scheme & get_color_scheme();

	AZO_CORE_API void set_diff_highlighting(bool /*dff*/);

	/**
	 * \brief Changes the diagnostic separator (default =>). Not thread-safe.
	 */
	AZO_CORE_API void set_separator(std::string_view separator);

	AZO_CORE_API std::string highlight(std::string_view expression, const color_scheme & scheme = get_color_scheme());

	template <typename T>
	[[nodiscard]] std::string highlight_stringify(const T & t, const color_scheme & scheme = get_color_scheme())
	{
		return highlight(stringify(t), scheme);
	}

	enum class literal_format : std::uint8_t
	{
		eDefaultFormat	  = 0,
		eIntegerHex		  = 1,
		eIntegerOctal	  = 2,
		eIntegerBinary	  = 4,
		eIntegerCharacter = 8, //!< Formats integers as characters and characters as integers.
		eFloatHex		  = 16,
	};

	[[nodiscard]] constexpr literal_format operator|(literal_format a, literal_format b)
	{
		return static_cast<literal_format>(std::to_underlying(a) | std::to_underlying(b));
	}

	enum class literal_format_mode : std::uint8_t
	{
		eInfer, //!< Uses literal formats found in the assertion.
		eNoVariations,
		eFixedVariations, //!< Includes the default format in the configured set.
	};

	/**
	 * \brief Do not change formats while handling an assertion on this thread.
	 */
	AZO_CORE_API void set_literal_format_mode(literal_format_mode mode);

	/**
	 * \brief Do not change formats during assertion handling. The default format is always included.
	 */
	AZO_CORE_API void set_fixed_literal_format(literal_format format);

	enum class path_mode : std::uint8_t
	{
		eFull,
		eDisambiguated, //!< Retains enough folders to distinguish paths.
		eBasename,
	};

	AZO_CORE_API void set_path_mode(path_mode mode);
	AZO_CORE_API path_mode get_path_mode();

	[[nodiscard]] AZO_ASSERT_ATTR_NOINLINE AZO_CORE_API std::string stacktrace(
		int width = 0, const color_scheme & scheme = get_color_scheme(), std::size_t skip = 0);

	[[nodiscard]] AZO_CORE_API std::string print_stacktrace(
		const cpptrace::stacktrace & trace, int width = 0, const color_scheme & scheme = get_color_scheme(), path_mode /*mode*/ = get_path_mode());

	struct assertion_info;

	[[noreturn]] AZO_CORE_API void default_failure_handler(const assertion_info & info);

	using handler_ptr = void (*)(const assertion_info &);
	AZO_CORE_API handler_ptr get_failure_handler();
	AZO_CORE_API void set_failure_handler(handler_ptr handler);

	struct AZO_CORE_API binary_diagnostics_descriptor
	{
		std::string left_expression;
		std::string right_expression;
		std::string left_stringification;
		std::string right_stringification;
		bool multiple_formats{};
		binary_diagnostics_descriptor();
		binary_diagnostics_descriptor(std::string_view leftExpression, std::string_view rightExpression, std::string && leftStringification,
			std::string && rightStringification, bool multipleFormats);
		~binary_diagnostics_descriptor();
		binary_diagnostics_descriptor(const binary_diagnostics_descriptor &);
		binary_diagnostics_descriptor(binary_diagnostics_descriptor &&) AZO_NOEXCEPT;
		binary_diagnostics_descriptor & operator=(const binary_diagnostics_descriptor &);
		binary_diagnostics_descriptor & operator=(binary_diagnostics_descriptor &&) AZO_NOEXCEPT_COND(std::is_nothrow_move_assignable_v<std::string>);
	};

	namespace detail_assert
	{
		using sv_span = std::span<const std::string_view>;

		// Static metadata travels as one pointer.
		struct AZO_CORE_API assert_static_parameters
		{
			std::string_view macro_name;
			assert_type type;
			std::string_view expr_str;
			source_location location;
			sv_span args_strings;
		};
	} // namespace detail_assert

	struct extra_diagnostic
	{
		std::string_view expression;
		std::string stringification;
	};

	namespace detail_assert
	{
		class AZO_CORE_API path_handler
		{
		protected:
			path_handler()								   = default;
			path_handler(const path_handler &)			   = default;
			path_handler(path_handler &&)				   = default;
			path_handler & operator=(const path_handler &) = default;
			path_handler & operator=(path_handler &&)	   = default;

		public:
			virtual ~path_handler()															 = default;
			[[nodiscard]] virtual std::unique_ptr<detail_assert::path_handler> clone() const = 0;
			virtual std::string_view resolve_path(std::string_view path)					 = 0;
			[[nodiscard]] virtual bool has_add_path() const;
			virtual void add_path(std::string_view path);
			virtual void finalize();
		};

		struct trace_holder;

		// Keeps the opaque trace type's deletion out of this header.
		struct AZO_CORE_API trace_holder_deleter
		{
			void operator()(trace_holder * /*ptr*/);
		};

		AZO_ASSERT_ATTR_NOINLINE AZO_CORE_API std::unique_ptr<trace_holder, trace_holder_deleter> generate_trace();
	} // namespace detail_assert

	struct AZO_CORE_API assertion_info
	{
		// NOLINTBEGIN(misc-non-private-member-variables-in-classes): Failure callbacks inspect and annotate this diagnostic record.
		std::string_view macro_name;
		assert_type type;
		std::string_view expression_string;
		std::string_view file_name;
		std::uint32_t line;
		std::string_view function;
		std::optional<std::string> message;
		std::optional<binary_diagnostics_descriptor> binary_diagnostics;
		std::vector<extra_diagnostic> extra_diagnostics;
		std::size_t n_args;
		// NOLINTEND(misc-non-private-member-variables-in-classes)

	private:
		std::unique_ptr<detail_assert::trace_holder> m_trace;
		mutable std::unique_ptr<detail_assert::path_handler> m_pathHandler;
		detail_assert::path_handler * getPathHandler() const;

	public:
		assertion_info() = delete;
		assertion_info(const detail_assert::assert_static_parameters * staticParams,
			std::unique_ptr<detail_assert::trace_holder, detail_assert::trace_holder_deleter> trace, std::size_t nArgs);
		~assertion_info();
		assertion_info(const assertion_info & /*other*/);
		assertion_info(assertion_info &&) AZO_NOEXCEPT;
		assertion_info & operator=(const assertion_info & /*other*/);
		assertion_info & operator=(assertion_info &&) AZO_NOEXCEPT_COND(std::is_nothrow_move_assignable_v<decltype(message)> &&
				std::is_nothrow_move_assignable_v<decltype(binary_diagnostics)> && std::is_nothrow_move_assignable_v<decltype(extra_diagnostics)>);

		std::string_view action() const;

		const cpptrace::raw_trace & get_raw_trace() const;
		const cpptrace::stacktrace & get_stacktrace() const;

		[[nodiscard]] std::string header(int width = 0, const color_scheme & scheme = get_color_scheme()) const;
		[[nodiscard]] std::string tagline(const color_scheme & scheme = get_color_scheme()) const;
		[[nodiscard]] std::string location() const;
		[[nodiscard]] std::string statement(const color_scheme & scheme = get_color_scheme()) const;
		[[nodiscard]] std::string print_binary_diagnostics(int width = 0, const color_scheme & scheme = get_color_scheme()) const;
		[[nodiscard]] std::string print_extra_diagnostics(int width = 0, const color_scheme & scheme = get_color_scheme()) const;
		[[nodiscard]] std::string print_stacktrace(int width = 0, const color_scheme & scheme = get_color_scheme()) const;

		[[nodiscard]] std::string to_string(int width = 0, const color_scheme & scheme = get_color_scheme()) const;
	};

} // namespace azo::debug

namespace azo::debug
{

	namespace detail_assert
	{
		[[nodiscard]] AZO_CORE_API literal_format get_thread_current_literal_format();

		AZO_CORE_API void set_thread_current_literal_format(literal_format format);

		AZO_CORE_API literal_format set_literal_format(
			std::string_view leftExpression, std::string_view rightExpression, std::string_view op, bool integerCharacter);
		AZO_CORE_API void restore_literal_format(literal_format format);
		AZO_CORE_API bool has_multiple_formats();

		[[nodiscard]] AZO_CORE_API std::pair<std::string, std::string> decompose_expression(std::string_view expression, std::string_view targetOp);

		template <typename A, typename B>
		AZO_ASSERT_ATTR_COLD [[nodiscard]] binary_diagnostics_descriptor generate_binary_diagnostic(
			const A & left, const B & right, std::string_view leftStr, std::string_view rightStr, std::string_view op)
		{
			constexpr bool eitherIsCharacter  = Isa<A, char> || Isa<B, char>;
			constexpr bool eitherIsArithmetic = IsArithNotBoolChar<A> || IsArithNotBoolChar<B>;
			literal_format previousFormat	  = set_literal_format(leftStr, rightStr, op, eitherIsCharacter && eitherIsArithmetic);
			binary_diagnostics_descriptor descriptor(
				leftStr, rightStr, generate_stringification(left), generate_stringification(right), has_multiple_formats());
			restore_literal_format(previousFormat);

			return descriptor;
		}

		struct pretty_function_name_wrapper
		{
			const char * pretty_function;
		};

		AZO_CORE_API void process_arg(assertion_info & info, std::size_t index, sv_span argsStrings, const pretty_function_name_wrapper & t);

		AZO_CORE_API void set_message(assertion_info & info, const char * value);
		AZO_CORE_API void set_message(assertion_info & info, std::string_view value);
		// The int overload recognizes errno diagnostics.
		AZO_CORE_API extra_diagnostic make_extra_diagnostic(std::string_view expression, int value);

		template <typename T>
		AZO_ASSERT_ATTR_COLD void process_arg(assertion_info & info, std::size_t i, sv_span argsStrings, const T & t)
		{
			if constexpr (IsStringType<T>)
			{
				if (i == 0)
				{
					if constexpr (std::is_pointer_v<T>)
					{
						set_message(info, t);
					}
					else
					{
						set_message(info, stringification::string_view_from_string_like(t));
					}

					return;
				}
			}

			const auto expression = argsStrings.subspan(i, 1).front();
			if constexpr (Isa<T, int>)
			{
				info.extra_diagnostics.push_back(make_extra_diagnostic(expression, t));
			}
			else
			{
				info.extra_diagnostics.push_back({ expression, generate_stringification(t) });
			}
		}

		AZO_CORE_API void process_args(assertion_info & info, sv_span argsStrings);

		template <typename First, typename... Args>
		AZO_ASSERT_ATTR_COLD void process_args(assertion_info & info, sv_span argsStrings, First & first, Args &... args)
		{
			if constexpr (IsStringType<First>)
			{
				if constexpr (std::is_pointer_v<First>)
				{
					set_message(info, first);
				}
				else
				{
					set_message(info, stringification::string_view_from_string_like(first));
				}
			}
			else
			{
				process_arg(info, 0, argsStrings, first);
			}

			[[maybe_unused]] std::size_t i = 1;
			(process_arg(info, i++, argsStrings, args), ...);
		}
	} // namespace detail_assert

} // namespace azo::debug

namespace azo::debug
{

	namespace detail_assert
	{
		AZO_CORE_API void fail(const assertion_info & info);

		template <typename C, typename A, typename B, typename... Args>
		AZO_ASSERT_ATTR_COLD AZO_ASSERT_ATTR_NOINLINE void process_assert_fail_impl(
			const A & left, const B & right, const assert_static_parameters * params, const Args &... args) AZO_NOEXCEPT
		{
			const std::size_t sizeofExtraDiagnostics = sizeof...(args) - 1; // - 1 for pretty function signature
			AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(sizeof...(args) <= params->args_strings.size());
			assertion_info info(params, detail_assert::generate_trace(), sizeofExtraDiagnostics);
			process_args(info, params->args_strings, args...);
			if constexpr (IsNothing<C>)
			{
				static_assert(IsNothing<B> && !IsNothing<A>);
				if constexpr (Isa<A, bool>)
				{
					AZO_DISCARD(left); // suppress warning in msvc
				}
				else
				{
					info.binary_diagnostics = generate_binary_diagnostic(left, true, params->expr_str, "true", "==");
				}
			}
			else
			{
				auto [leftExpression, rightExpression] = decompose_expression(params->expr_str, C::OpString);
				info.binary_diagnostics				   = generate_binary_diagnostic(left, right, leftExpression, rightExpression, C::OpString);
			}

			fail(info);
		}

		template <typename A, typename B, typename C, typename... Args>
		inline void process_assert_fail(expression_decomposer<A, B, C> & decomposer, const assert_static_parameters * params, const Args &... args) AZO_NOEXCEPT
		{
			if constexpr (IsNothing<C>)
			{
				process_assert_fail_impl<C>(decomposer.a, nothing{}, params, args...);
			}
			else
			{
				process_assert_fail_impl<C>(decomposer.a, decomposer.b, params, args...);
			}
		}

		template <typename... Args>
		AZO_ASSERT_ATTR_COLD [[noreturn]] AZO_ASSERT_ATTR_NOINLINE void process_panic(const assert_static_parameters * params, const Args &... args)
		{
			const std::size_t sizeofExtraDiagnostics = sizeof...(args) - 1; // - 1 for pretty function signature
			AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(sizeof...(args) <= params->args_strings.size());
			assertion_info info(params, detail_assert::generate_trace(), sizeofExtraDiagnostics);
			process_args(info, params->args_strings, args...);
			fail(info);
			AZO_ASSERT_PRIMITIVE_PANIC("PANIC/UNREACHABLE failure handler returned");
		}

		template <typename T>
		struct assert_value_wrapper
		{
			// NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members): Value assertions preserve the caller's lvalue identity.
			T value;
		};

		template <bool ret_lhs, bool value_is_lval_ref, typename T, typename A, typename B, typename C>
		constexpr auto get_expression_return_value(T & value, expression_decomposer<A, B, C> & decomposer)
		{
			if constexpr (ret_lhs)
			{
				if constexpr (std::is_lvalue_reference_v<A>)
				{
					return assert_value_wrapper<A>{ decomposer.take_lhs() };
				}
				else
				{
					return assert_value_wrapper<A>{ std::move(decomposer.take_lhs()) };
				}
			}
			else
			{
				if constexpr (value_is_lval_ref)
				{
					return assert_value_wrapper<T &>{ value };
				}
				else
				{
					return assert_value_wrapper<T>{ std::move(value) };
				}
			}
		}
	} // namespace detail_assert

} // namespace azo::debug

#if AZO_ASSERT_IS_MSVC
	#pragma warning(pop)
#endif

#endif
