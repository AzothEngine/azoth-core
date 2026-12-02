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

// This is an assert specific version of is_specialization_of as defined in the core.
// This is done to make it so debug does not rely on core.

#include <type_traits>

namespace azo::debug::internal
{
	template <typename T, template <typename...> typename Template>
	inline constexpr bool is_specialization_of_v = false;

	template <template <typename...> typename Template, typename... Args>
	inline constexpr bool is_specialization_of_v<Template<Args...>, Template> = true;

	template <typename T, template <typename...> typename Template>
	struct is_specialization_of : std::bool_constant<is_specialization_of_v<T, Template>>
	{
	};

	template <typename T, template <typename...> typename Template>
	concept specialization_of = is_specialization_of_v<T, Template>;

	namespace detail_specialization_of
	{
		// MSVC does not match a partial specialization on Template<Values...>. A function deduces the value form.
		template <typename Value, template <Value...> typename Template, Value... Values>
		// ReSharper disable once CppFunctionIsNotImplemented
		std::true_type match_values(std::type_identity<Template<Values...>> *);

		template <typename Value, template <Value...> typename Template>
		// ReSharper disable once CppFunctionIsNotImplemented
		std::false_type match_values(...);
	} // namespace detail_specialization_of

	template <typename T, typename Value, template <Value...> typename Template>
	inline constexpr bool is_value_specialization_of_v =
		decltype(detail_specialization_of::match_values<Value, Template>(static_cast<std::type_identity<T> *>(nullptr)))::value;

	template <typename T, typename Value, template <Value...> typename Template>
	struct is_value_specialization_of : std::bool_constant<is_value_specialization_of_v<T, Value, Template>>
	{
	};

	template <typename T, typename Value, template <Value...> typename Template>
	concept value_specialization_of = is_value_specialization_of_v<T, Value, Template>;

	template <typename T, typename Value, template <typename, Value...> typename Template>
	inline constexpr bool is_type_value_specialization_of_v = false;

	template <typename Value, template <typename, Value...> typename Template, typename Arg, Value... Values>
	inline constexpr bool is_type_value_specialization_of_v<Template<Arg, Values...>, Value, Template> = true;

	template <typename T, typename Value, template <typename, Value...> typename Template>
	struct is_type_value_specialization_of : std::bool_constant<is_type_value_specialization_of_v<T, Value, Template>>
	{
	};

	template <typename T, typename Value, template <typename, Value...> typename Template>
	concept type_value_specialization_of = is_type_value_specialization_of_v<T, Value, Template>;

	template <typename T, template <typename Value, Value...> typename Template>
	inline constexpr bool is_dependent_value_specialization_of_v = false;

	template <template <typename Value, Value...> typename Template, typename Arg, Arg... Values>
	inline constexpr bool is_dependent_value_specialization_of_v<Template<Arg, Values...>, Template> = true;

	template <typename T, template <typename Value, Value...> typename Template>
	struct is_dependent_value_specialization_of : std::bool_constant<is_dependent_value_specialization_of_v<T, Template>>
	{
	};

	template <typename T, template <typename Value, Value...> typename Template>
	concept dependent_value_specialization_of = is_dependent_value_specialization_of_v<T, Template>;

	template <typename T, template <template <typename...> typename...> typename Template>
	inline constexpr bool is_template_specialization_of_v = false;

	template <template <template <typename...> typename...> typename Template, template <typename...> typename... Args>
	inline constexpr bool is_template_specialization_of_v<Template<Args...>, Template> = true;

	template <typename T, template <template <typename...> typename...> typename Template>
	struct is_template_specialization_of : std::bool_constant<is_template_specialization_of_v<T, Template>>
	{
	};

	template <typename T, template <template <typename...> typename...> typename Template>
	concept template_specialization_of = is_template_specialization_of_v<T, Template>;
} // namespace azo::debug::internal
