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

#include "azoth/base/attr/lifetime_bound.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"

#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace azo
{
	template <typename Signature>
	class function_ref;

	/**
	 * \brief Non-owning type-erased reference to a callable.
	 */
	template <typename Return, typename... Parameters>
	class function_ref<Return(Parameters...)>
	{
		void * m_object								= nullptr;
		Return (*m_thunk)(void *, Parameters &&...) = nullptr;

		template <typename Callable>
		static Return invokeCallable(void * object, Parameters &&... parameters)
		{
			auto & callable = *static_cast<std::remove_reference_t<Callable> *>(object);

			if constexpr (std::is_void_v<Return>)
			{
				std::invoke(callable, std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return std::invoke(callable, std::forward<Parameters>(parameters)...);
			}
		}

		template <auto Function>
		static Return invokeFunction(void * /*object*/, Parameters &&... parameters)
		{
			if constexpr (std::is_void_v<Return>)
			{
				std::invoke(Function, std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return std::invoke(Function, std::forward<Parameters>(parameters)...);
			}
		}

		template <typename Object, auto Method>
		static Return invokeMethod(void * object, Parameters &&... parameters)
		{
			auto & instance = *static_cast<Object *>(object);

			if constexpr (std::is_void_v<Return>)
			{
				std::invoke(Method, instance, std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return std::invoke(Method, instance, std::forward<Parameters>(parameters)...);
			}
		}

	public:
		function_ref() = default;

		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): Allow nullptr as an empty callback parameter.
		function_ref(std::nullptr_t) AZO_NOEXCEPT {}

		template <typename Callable>
		requires(!std::same_as<std::remove_cvref_t<Callable>, function_ref> && std::is_invocable_r_v<Return, Callable &, Parameters...>)
		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): Allow callables as callback parameters.
		function_ref(
			Callable && callable AZO_ATTR_LIFETIME_BOUND) AZO_NOEXCEPT // NOLINT(cppcoreguidelines-missing-std-forward): Store its address without consuming it.
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): The thunk restores the original const qualification.
			: m_object(const_cast<void *>(static_cast<void const *>(std::addressof(callable)))),
			  m_thunk(&invokeCallable<std::remove_reference_t<Callable>>)
		{
		}

		template <auto Function>
		[[nodiscard]] static function_ref bind() AZO_NOEXCEPT
		{
			function_ref result;
			result.m_thunk = &invokeFunction<Function>;

			return result;
		}

		/**
		 * \brief The borrowed object must outlive the function_ref.
		 */
		template <typename Object, auto Method>
		[[nodiscard]] static function_ref bind(Object & object AZO_ATTR_LIFETIME_BOUND) AZO_NOEXCEPT
		{
			function_ref result;
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): The thunk restores the original const qualification.
			result.m_object = const_cast<void *>(static_cast<void const *>(std::addressof(object)));
			result.m_thunk	= &invokeMethod<Object, Method>;

			return result;
		}

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_thunk == nullptr;
		}

		[[nodiscard]] explicit operator bool() const AZO_NOEXCEPT
		{
			return m_thunk != nullptr;
		}

		/**
		 * \brief Requires a non-empty reference.
		 */
		// NOLINTNEXTLINE(modernize-use-nodiscard): Callback effects may matter without its return value.
		Return invoke(Parameters... parameters) const
		{
			AZO_ENFORCE(m_thunk != nullptr, "function_ref invoked while empty");

			if constexpr (std::is_void_v<Return>)
			{
				m_thunk(m_object, std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return m_thunk(m_object, std::forward<Parameters>(parameters)...);
			}
		}

		Return operator()(Parameters... parameters) const
		{
			if constexpr (std::is_void_v<Return>)
			{
				invoke(std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return invoke(std::forward<Parameters>(parameters)...);
			}
		}
	};
} // namespace azo
