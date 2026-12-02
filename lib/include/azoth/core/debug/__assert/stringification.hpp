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

// Copyright (c) 2021-2025 Jeremy Rifkin under the MIT license
// https://github.com/jeremy-rifkin/libassert

#ifndef AZO_ASSERT_STRINGIFICATION_HPP
#define AZO_ASSERT_STRINGIFICATION_HPP

#include <azoth/base/attr/ide/rs_guard.hpp>
#include <azoth/base/pp/forward.hpp>
#include <azoth/base/pp/noexcept.hpp>
#include <azoth/core/debug/__assert/is_specialization_of.hpp>
#include <azoth/core/debug/__assert/platform.hpp>
#include <azoth/core/debug/__assert/utilities.hpp>

#include <algorithm>
#include <cstddef>
#include <iosfwd>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>

#if defined(AZO_ASSERT_USE_ENCHANTUM) && defined(AZO_ASSERT_USE_MAGIC_ENUM)
	#error cannot use both enchantum and magic_enum at the same time
#endif

#ifdef AZO_ASSERT_USE_ENCHANTUM
	#include <enchantum/enchantum.hpp>
#endif

#ifdef AZO_ASSERT_USE_MAGIC_ENUM
	#if defined(__has_include) && __has_include(<magic_enum/magic_enum.hpp>)
		#include <magic_enum/magic_enum.hpp>
	#else
		#include <magic_enum.hpp>
	#endif
#endif

#ifdef AZO_ASSERT_USE_FMT
	#include <fmt/format.h>
#endif

#include <compare>

#ifdef AZO_ASSERT_USE_STD_FORMAT
	#include <format>
#endif

// Arithmetic output uses the current literal format settings.

namespace azo::debug
{
	// Specialize stringifier to override assertion formatting for a type.
	template <typename T>
	struct stringifier /*{
	std::convertible_to<std::string> stringify(const T&);
	}*/;

	namespace detail_assert
	{
		template <typename T>
		[[nodiscard]] std::string do_stringify(const T & v);

		namespace adl_get
		{
			using std::get;

			template <std::size_t I, typename T>
			[[nodiscard]] constexpr decltype(auto) get_element(T && value) AZO_NOEXCEPT_EXPR(get<I>(AZO_FWD(value)))
			{
				return get<I>(AZO_FWD(value));
			}
		} // namespace adl_get

		namespace stringification
		{
			template <typename T, bool = (std::tuple_size_v<T> > 0)>
			struct canonicalized_get_0
			{
				using type = decltype(adl_get::get_element<0>(std::declval<T>()));
			};

			template <typename T>
			struct canonicalized_get_0<T, false>
			{
				using type = void;
			};

			template <typename T>
			inline constexpr bool IsTupleLike = requires
			{
				typename std::tuple_size<T>::type;
				typename canonicalized_get_0<T>::type;
			};

			namespace adl
			{
				using std::begin, std::end; // ADL
				template <typename T>
				inline constexpr bool IsContainer = requires(T & value)
				{
					begin(value);
					end(value);
				};
			} // namespace adl

			template <typename T>
			inline constexpr bool HasOstreamOverload = requires { std::declval<std::ostream &>() << std::declval<T>(); };

			template <typename T>
			inline constexpr bool HasStringifier = requires { stringifier<strip<T>>{}.stringify(std::declval<T>()); };

			// Detects filesystem paths as fmt does without including <filesystem>.
			template <typename T>
			inline constexpr bool IsStdFilesystemPathLike = requires
			{
				std::declval<T>().parent_path();
				std::declval<T>().is_absolute();
				std::declval<T>().filename();
				requires std::is_convertible_v<decltype(std::declval<T>().string()), std::string_view>;
			};


			[[nodiscard]] AZO_CORE_API std::string stringify_unknown(std::string_view typeName);

			template <typename T>
			[[nodiscard]] std::string stringify_unknown()
			{
				return stringify_unknown(type_name<T>());
			}

			[[nodiscard]] AZO_CORE_API std::string stringify(std::string_view value);

			// Without this overload mingw and MSVC without /permissive- call stringify(bool).
			[[nodiscard]] AZO_CORE_API std::string stringify(std::nullptr_t);
			[[nodiscard]] AZO_CORE_API std::string stringify(char value);
			[[nodiscard]] AZO_CORE_API std::string stringify(bool value);
			[[nodiscard]] AZO_CORE_API std::string stringify(short value);
			[[nodiscard]] AZO_CORE_API std::string stringify(int value);
			[[nodiscard]] AZO_CORE_API std::string stringify(long value);
			[[nodiscard]] AZO_CORE_API std::string stringify(long long value);
			[[nodiscard]] AZO_CORE_API std::string stringify(unsigned short value);
			[[nodiscard]] AZO_CORE_API std::string stringify(unsigned int value);
			[[nodiscard]] AZO_CORE_API std::string stringify(unsigned long value);
			[[nodiscard]] AZO_CORE_API std::string stringify(unsigned long long value);
			[[nodiscard]] AZO_CORE_API std::string stringify(float value);
			[[nodiscard]] AZO_CORE_API std::string stringify(double value);
			[[nodiscard]] AZO_CORE_API std::string stringify(long double value);
			[[nodiscard]] AZO_CORE_API std::string stringify(std::byte value);
			[[nodiscard]] AZO_CORE_API std::string stringify(std::error_code ec);
			[[nodiscard]] AZO_CORE_API std::string stringify(std::error_condition ec);
			[[nodiscard]] AZO_CORE_API std::string stringify(std::strong_ordering value);
			[[nodiscard]] AZO_CORE_API std::string stringify(std::weak_ordering value);
			[[nodiscard]] AZO_CORE_API std::string stringify(std::partial_ordering value);
			[[nodiscard]] AZO_CORE_API std::string stringify_pointer_value(const void * value);

			template <typename T>
			[[nodiscard]] constexpr std::string_view string_view_from_string_like(const T & string)
			{
				if constexpr (std::is_bounded_array_v<T>)
				{
					const std::span characters{ string };
					const auto terminator = std::ranges::find(characters, '\0');
					return {
						characters.data(),
						static_cast<std::size_t>(std::ranges::distance(characters.begin(), terminator)),
					};
				}
				else if constexpr (std::is_unbounded_array_v<T>)
				{
					return std::string_view{ static_cast<const char *>(string) };
				}
				else
				{
					return std::string_view{ string };
				}
			}

			template <typename T>
			[[nodiscard]] std::string stringify_string_like(const T & string)
			{
				if constexpr (std::is_pointer_v<T>)
				{
					if (string == nullptr)
					{
						return "nullptr";
					}
				}

				return stringify(string_view_from_string_like(string));
			}

			template <typename T>
			[[nodiscard]] std::string stringify_pointer(T * pointer)
			{
				if constexpr (std::is_function_v<T>)
				{
					// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Prints a function address through the platform pointer conversion.
					return stringify_pointer_value(reinterpret_cast<const void *>(pointer));
				}
				else
				{
					return stringify_pointer_value(static_cast<const void *>(pointer));
				}
			}

			template <typename T>
			[[nodiscard]] std::string stringify_smart_ptr(const T & t)
			{
				if (t)
				{
					return do_stringify(*t);
				}

				return "nullptr";
			}

			[[nodiscard]] AZO_CORE_API std::string stringify_by_ostream(const void * ptr, void (*outputter)(std::ostream & stream, const void * value));

			template <typename T>
			[[nodiscard]] std::string stringify_by_ostream(const T & t)
			{
				return stringify_by_ostream(&t,
					[](std::ostream & os, const void * ptr)
					{
						os << *static_cast<const T *>(ptr);
					});
			}

			[[nodiscard]] AZO_CORE_API std::string stringify_enum(std::string_view typeName, std::string_view underlyingValue);

			template <typename E>
			[[nodiscard]] std::string stringify_enum(E e)
			{
#ifdef AZO_ASSERT_USE_ENCHANTUM
				std::string_view name = enchantum::to_string(e);
				if (!name.empty())
				{
					return std::string(name);
				}
#elifdef AZO_ASSERT_USE_MAGIC_ENUM
				std::string_view name = magic_enum::enum_name(e);
				if (!name.empty())
				{
					return std::string(name);
				}
#endif
				return stringify_enum(type_name<E>(), stringify(std::to_underlying(e)));
			}


			template <typename T>
			[[nodiscard]] std::string stringify(const std::optional<T> & t)
			{
				if (t)
				{
					return do_stringify(t.value());
				}

				return "nullopt";
			}

			inline constexpr std::size_t MaxContainerPrintItems = 1000;

			template <typename T>
			[[nodiscard]] std::string stringify_container(const T & container)
			{
				using std::begin, std::end; // ADL
				std::string str	   = "[";
				const auto beginIt = begin(container);
				std::size_t count  = 0;
				for (auto it = beginIt; it != end(container); ++it)
				{
					if (it != beginIt)
					{
						str += ", ";
					}

					str += do_stringify(*it);
					if (++count == MaxContainerPrintItems)
					{
						str += ", ...";
						break;
					}
				}

				str += ']';

				return str;
			}

			// stringify_tuple_like passes only nonempty tuples.
			template <typename T, std::size_t... I>
			[[nodiscard]] std::string stringify_tuple_like_impl(const T & t, [[maybe_unused]] std::index_sequence<I...> indices)
			{
				return "[" + (do_stringify(adl_get::get_element<0>(t)) + ... + (", " + do_stringify(adl_get::get_element<I + 1>(t)))) + "]";
			}

			template <typename T>
			[[nodiscard]] std::string stringify_tuple_like(const T & t)
			{
				if constexpr (std::tuple_size_v<T> == 0)
				{
					return "[]";
				}
				else
				{
					return stringify_tuple_like_impl(t, std::make_index_sequence<std::tuple_size_v<T> - 1>{});
				}
			}

			template <typename T>
			[[nodiscard]] std::string stringify_filesystem_path_like(const T & t)
			{
				return stringify(t.string());
			}
		} // namespace stringification

		template <typename T>
		inline constexpr bool HasValueType = requires { typename T::value_type; };

		template <typename T>
		inline constexpr bool IsSmartPointer =
			azo::debug::internal::is_specialization_of_v<T, std::unique_ptr> || azo::debug::internal::is_specialization_of_v<T, std::shared_ptr>;

		template <typename T>
		inline constexpr bool CanBasicStringify = requires { stringification::stringify(std::declval<T>()); };

		template <typename T>
		constexpr bool stringifiable_container();

		template <typename T>
		inline constexpr bool Stringifiable =
			stringification::HasStringifier<T> || std::is_convertible_v<T, std::string_view> || (std::is_pointer_v<T> || std::is_function_v<T>) ||
			std::is_enum_v<T> || (stringification::IsTupleLike<T> && stringifiable_container<T>()) || stringification::IsStdFilesystemPathLike<T> ||
			(stringification::adl::IsContainer<T> && stringifiable_container<T>()) || CanBasicStringify<T> || stringification::HasOstreamOverload<T>
#ifdef AZO_ASSERT_USE_STD_FORMAT
			|| std::formattable<T, char>
#endif
#ifdef AZO_ASSERT_USE_FMT
			|| fmt::is_formattable<T>::value
#endif
			|| stringifiable_container<T>();

		template <typename T, std::size_t... I>
		constexpr bool tuple_has_stringifiable_args_core([[maybe_unused]] std::index_sequence<I...> indices)
		{
			return sizeof...(I) == 0 || (Stringifiable<decltype(std::get<I>(std::declval<T>()))> || ...);
		}

		template <typename T>
		inline constexpr bool TupleHasStringifiableArgs = tuple_has_stringifiable_args_core<T>(std::make_index_sequence<std::tuple_size_v<T>>{});

		template <typename T>
		constexpr bool stringifiable_container()
		{
			if constexpr (HasValueType<T>)
			{
				if constexpr (std::is_same_v<typename T::value_type, T>)
				{
					return false;
				}
				else
				{
					return Stringifiable<typename T::value_type>;
				}
			}
			else if constexpr (std::is_array_v<std::remove_reference_t<T>>)
			{
				return Stringifiable<decltype(std::declval<T>()[0])>;
			}
			else if constexpr (stringification::IsTupleLike<T>)
			{
				return TupleHasStringifiableArgs<T>;
			}
			else
			{
				return false;
			}
		}

		// The per-type guard stops infinite recursion in cycles such as T holding std::vector<T>.
		class recursion_flag
		{
			bool m_theFlag = false;

		public:
			recursion_flag()								   = default;
			recursion_flag(const recursion_flag &)			   = delete;
			recursion_flag(recursion_flag &&)				   = delete;
			recursion_flag & operator=(const recursion_flag &) = delete;
			recursion_flag & operator=(recursion_flag &&)	   = delete;
			~recursion_flag()								   = default;

			class AZO_IDE_ATTR_GUARD recursion_canary
			{
				bool * m_flagPtr;

			public:
				AZO_CORE_API explicit recursion_canary(bool & flag) AZO_NOEXCEPT;

				recursion_canary(const recursion_canary &)			   = delete;
				recursion_canary(recursion_canary &&)				   = delete;
				recursion_canary & operator=(const recursion_canary &) = delete;
				recursion_canary & operator=(recursion_canary &&)	   = delete;

				AZO_CORE_API ~recursion_canary();
			};

			AZO_CORE_API recursion_canary set();

			[[nodiscard]] AZO_CORE_API bool test() const AZO_NOEXCEPT;
		};

		// The flag lives in the debug module so every image that inlines do_stringify shares it.
		[[nodiscard]] AZO_CORE_API recursion_flag & stringify_recursion_flag(std::string_view typeName);

		template <typename T>
		[[nodiscard]] std::string do_stringify(const T & v)
		{
			recursion_flag & flag = stringify_recursion_flag(type_name<T>());
			if (flag.test())
			{
				return stringification::stringify_unknown<T>();
			}

			auto canary = flag.set();

			if constexpr (stringification::HasStringifier<T>)
			{
				return stringifier<strip<T>>{}.stringify(v);
			}
			else if constexpr (std::is_same_v<T, std::nullptr_t>)
			{
				return "nullptr";
			}
			else if constexpr (std::is_convertible_v<T, std::string_view>)
			{
				return stringification::stringify_string_like(v);
			}
			else if constexpr (std::is_pointer_v<T> || std::is_function_v<T>)
			{
				return stringification::stringify_pointer(v);
			}
			else if constexpr (IsSmartPointer<T>)
			{
#ifndef AZO_ASSERT_NO_STRINGIFY_SMART_POINTER_OBJECTS
				if (Stringifiable<typename T::element_type>)
				{
#else
				if (false)
				{

#endif
					return stringification::stringify_smart_ptr(v);
				}

				return stringification::stringify_pointer_value(v.get());
			}
			else if constexpr (std::is_enum_v<T> && !std::is_same_v<T, std::byte>)
			{
				return stringification::stringify_enum(v);
			}
			else if constexpr (stringification::IsTupleLike<T>)
			{
				if constexpr (stringifiable_container<T>())
				{
					return stringification::stringify_tuple_like(v);
				}
				else
				{
					return stringification::stringify_unknown<T>();
				}
			}
			// A filesystem path is iterable, so handle it before the container case.
			else if constexpr (stringification::IsStdFilesystemPathLike<T>)
			{
				return stringification::stringify_filesystem_path_like(v);
			}
			else if constexpr (stringification::adl::IsContainer<T>)
			{
				if constexpr (stringifiable_container<T>())
				{
					return stringification::stringify_container(v);
				}
				else
				{
					return stringification::stringify_unknown<T>();
				}
			}
			else if constexpr (CanBasicStringify<T>)
			{
				return stringification::stringify(v);
			}
			else if constexpr (stringification::HasOstreamOverload<T>)
			{
				return stringification::stringify_by_ostream(v);
			}
#ifdef AZO_ASSERT_USE_STD_FORMAT
			else if constexpr (std::formattable<T, char>)
			{
				return std::format("{}", v);
			}
#endif
#ifdef AZO_ASSERT_USE_FMT
			else if constexpr (fmt::is_formattable<T>::value)
			{
				return fmt::format("{}", v);
			}
#endif
			else
			{
				return stringification::stringify_unknown<T>();
			}
		}

		template <typename T>
		[[nodiscard]] std::string generate_stringification(const T & v)
		{
			if constexpr ((stringification::adl::IsContainer<T> && !IsStringType<T> && !stringification::IsStdFilesystemPathLike<T> &&
							  stringifiable_container<T>()) ||
						  (stringification::IsTupleLike<T> && stringifiable_container<T>()) || (std::is_pointer_v<T> && !IsStringType<T>) ||
						  IsSmartPointer<T> || azo::debug::internal::is_specialization_of_v<T, std::optional>)
			{
				return prettify_type(std::string(type_name<T>())) + ": " + do_stringify(v);
			}
			else
			{
				return do_stringify(v);
			}
		}
	} // namespace detail_assert

} // namespace azo::debug

#endif
