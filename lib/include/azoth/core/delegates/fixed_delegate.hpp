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
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/stl/aligned_storage.hpp"

#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace azo
{
	template <std::size_t InlineBytes, typename Signature>
	class fixed_delegate;

	/**
	 * \brief Move-only owning delegate with fixed inline storage.
	 */
	template <std::size_t InlineBytes, typename Return, typename... Parameters>
	class fixed_delegate<InlineBytes, Return(Parameters...)>
	{
		static_assert(InlineBytes > 0);

		static constexpr std::size_t InlineStorageAlign = __STDCPP_DEFAULT_NEW_ALIGNMENT__;

		struct ops
		{
			Return (*Invoke)(fixed_delegate const &, Parameters &&...);
			void (*Move)(fixed_delegate &, fixed_delegate &) AZO_NOEXCEPT;
			void (*Destroy)(fixed_delegate &) AZO_NOEXCEPT;
		};

		// No object exists before construct_at and [ptr.launder] requires a live one.
		template <typename T>
		static T * inlineInit(fixed_delegate & self)
		{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Construct T in aligned byte storage.
			return reinterpret_cast<T *>(self.m_storage.data);
		}

		template <typename T>
		static T * inlinePtr(fixed_delegate & self)
		{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Recover the live callable from its aligned storage.
			return std::launder(reinterpret_cast<T *>(self.m_storage.data));
		}

		template <typename T>
		static T const * inlinePtr(fixed_delegate const & self)
		{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Recover the live callable from its aligned storage.
			return std::launder(reinterpret_cast<T const *>(self.m_storage.data));
		}

		template <typename T>
		static Return invokeImpl(fixed_delegate const & self, Parameters &&... parameters)
		{
			if constexpr (std::is_void_v<Return>)
			{
				std::invoke(*inlinePtr<T>(self), std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return std::invoke(*inlinePtr<T>(self), std::forward<Parameters>(parameters)...);
			}
		}

		template <typename T>
		static void moveImpl(fixed_delegate & source, fixed_delegate & destination) AZO_NOEXCEPT
		{
			destination.clear();
			std::construct_at(inlineInit<T>(destination), std::move(*inlinePtr<T>(source)));
			std::destroy_at(inlinePtr<T>(source));
			destination.m_ops = &OpsTable<T>;
			source.m_ops	  = nullptr;
		}

		template <typename T>
		static void destroyImpl(fixed_delegate & self) AZO_NOEXCEPT
		{
			std::destroy_at(inlinePtr<T>(self));
			self.m_ops = nullptr;
		}

		template <typename T>
		static constexpr ops OpsTable = { &invokeImpl<T>, &moveImpl<T>, &destroyImpl<T> };

		aligned_storage<InlineBytes, InlineStorageAlign> m_storage{};
		ops const * m_ops = nullptr;

		template <typename Callable>
		static constexpr bool ValidCallable =
			!std::same_as<std::remove_cvref_t<Callable>, fixed_delegate> && std::is_invocable_r_v<Return, std::remove_cvref_t<Callable> const &, Parameters...>;

		template <typename T, typename... Arguments>
		void emplace(Arguments &&... arguments)
		{
			static_assert(sizeof(T) <= InlineBytes, "Callable is larger than fixed_delegate inline storage");
			static_assert(alignof(T) <= InlineStorageAlign, "Callable is more aligned than fixed_delegate inline storage");
			static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_constructible_v<T>, "Callable must be nothrow move constructible to live in fixed_delegate");

			clear();

			// m_ops is set last so a throwing construction leaves the delegate empty.
			std::construct_at(inlineInit<T>(*this), AZO_FWD(arguments)...);
			m_ops = &OpsTable<T>;
		}

		template <auto Function>
		struct free_function_wrapper
		{
			Return operator()(Parameters... parameters) const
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
		};

		template <typename Object, auto Method>
		struct member_function_wrapper
		{
			// Non-owning. The object must outlive the delegate.
			Object * ObjectInstance = nullptr;

			Return operator()(Parameters... parameters) const
			{
				if constexpr (std::is_void_v<Return>)
				{
					std::invoke(Method, *ObjectInstance, std::forward<Parameters>(parameters)...);
					return;
				}
				else
				{
					return std::invoke(Method, *ObjectInstance, std::forward<Parameters>(parameters)...);
				}
			}
		};

	public:
		fixed_delegate() = default;

		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): Allow nullptr as an empty callback parameter.
		fixed_delegate(std::nullptr_t) AZO_NOEXCEPT {}

		fixed_delegate(fixed_delegate const &)			   = delete;
		fixed_delegate & operator=(fixed_delegate const &) = delete;

		fixed_delegate(fixed_delegate && other) AZO_NOEXCEPT
		{
			if (other.m_ops != nullptr)
			{
				other.m_ops->Move(other, *this);
			}
		}

		fixed_delegate & operator=(fixed_delegate && other) AZO_NOEXCEPT
		{
			if (this != std::addressof(other))
			{
				clear();

				if (other.m_ops != nullptr)
				{
					other.m_ops->Move(other, *this);
				}
			}

			return *this;
		}

		template <typename Callable>
		requires(ValidCallable<Callable>)
		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): Allow callables as callback parameters.
		fixed_delegate(Callable && callable)
		{
			using stored_type = std::remove_cvref_t<Callable>;
			emplace<stored_type>(AZO_FWD(callable));
		}

		~fixed_delegate()
		{
			clear();
		}

		template <auto Function>
		[[nodiscard]] static fixed_delegate bind()
		{
			fixed_delegate result;
			// ReSharper disable once CppRedundantTemplateKeyword
			result.template emplace<free_function_wrapper<Function>>();

			return result;
		}

		/**
		 * \brief The borrowed object must outlive the delegate.
		 */
		template <typename Object, auto Method>
		[[nodiscard]] static fixed_delegate bind(Object & object)
		{
			fixed_delegate result;
			result.template emplace<member_function_wrapper<Object, Method>>(std::addressof(object));

			return result;
		}

		/**
		 * \brief Borrows a non-null object that must outlive the delegate.
		 */
		template <typename Object, auto Method>
		[[nodiscard]] static fixed_delegate bind(Object * object)
		{
			AZO_ENFORCE(object != nullptr, "fixed_delegate::bind requires a non-null object");

			fixed_delegate result;
			result.template emplace<member_function_wrapper<Object, Method>>(object);

			return result;
		}

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_ops == nullptr;
		}

		[[nodiscard]] explicit operator bool() const AZO_NOEXCEPT
		{
			return m_ops != nullptr;
		}

		void clear() AZO_NOEXCEPT
		{
			if (m_ops != nullptr)
			{
				m_ops->Destroy(*this);
			}
		}

		/**
		 * \brief Requires a non-empty delegate.
		 */
		// NOLINTNEXTLINE(modernize-use-nodiscard): Callback effects may matter without its return value.
		Return invoke(Parameters... parameters) const
		{
			AZO_ENFORCE(m_ops != nullptr, "fixed_delegate invoked while empty");

			if constexpr (std::is_void_v<Return>)
			{
				m_ops->Invoke(*this, std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return m_ops->Invoke(*this, std::forward<Parameters>(parameters)...);
			}
		}

		Return operator()(Parameters... parameters) const
		{
			AZO_ENFORCE(m_ops != nullptr, "fixed_delegate invoked while empty");

			if constexpr (std::is_void_v<Return>)
			{
				m_ops->Invoke(*this, std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return m_ops->Invoke(*this, std::forward<Parameters>(parameters)...);
			}
		}
	};
} // namespace azo
