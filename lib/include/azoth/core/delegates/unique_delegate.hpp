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
	template <typename Signature>
	class unique_delegate;

	/**
	 * \brief Move-only owning type-erased callable.
	 */
	template <typename Return, typename... Parameters>
	class unique_delegate<Return(Parameters...)>
	{
		static constexpr std::size_t InlineStorageSize	= sizeof(void *) * 4;
		static constexpr std::size_t InlineStorageAlign = __STDCPP_DEFAULT_NEW_ALIGNMENT__;

		struct ops
		{
			Return (*Invoke)(unique_delegate const &, Parameters &&...);
			void (*Move)(unique_delegate &, unique_delegate &) AZO_NOEXCEPT;
			void (*Destroy)(unique_delegate &) AZO_NOEXCEPT;
		};

		// ops::Move is noexcept so the inline move must not throw.
		template <typename T>
		static constexpr bool StoresInline = sizeof(T) <= InlineStorageSize && alignof(T) <= InlineStorageAlign && std::is_nothrow_move_constructible_v<T>;

		// No object exists before construct_at and [ptr.launder] requires a live one.
		template <typename T>
		static T * inlineInit(unique_delegate & self)
		{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Construct T in aligned byte storage.
			return reinterpret_cast<T *>(self.m_storage.data);
		}

		template <typename T>
		static T ** heapSlotInit(unique_delegate & self)
		{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Construct the owned pointer in aligned byte storage.
			return reinterpret_cast<T **>(self.m_storage.data);
		}

		template <typename T>
		static T * inlinePtr(unique_delegate & self)
		{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Recover the live callable from its aligned storage.
			return std::launder(reinterpret_cast<T *>(self.m_storage.data));
		}

		template <typename T>
		static T const * inlinePtr(unique_delegate const & self)
		{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Recover the live callable from its aligned storage.
			return std::launder(reinterpret_cast<T const *>(self.m_storage.data));
		}

		template <typename T>
		static T *& heapPtr(unique_delegate & self)
		{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Recover the live owning pointer from its aligned storage.
			return *std::launder(reinterpret_cast<T **>(self.m_storage.data));
		}

		template <typename T>
		static T * const & heapPtr(unique_delegate const & self)
		{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): Recover the live owning pointer from its aligned storage.
			return *std::launder(reinterpret_cast<T * const *>(self.m_storage.data));
		}

		template <typename T>
		static T * objectPtr(unique_delegate & self)
		{
			if constexpr (StoresInline<T>)
			{
				return inlinePtr<T>(self);
			}
			else
			{
				return heapPtr<T>(self);
			}
		}

		template <typename T>
		static T const * objectPtr(unique_delegate const & self)
		{
			if constexpr (StoresInline<T>)
			{
				return inlinePtr<T>(self);
			}
			else
			{
				return heapPtr<T>(self);
			}
		}

		template <typename T>
		// NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved): Forward references according to the callback signature.
		static Return invokeImpl(unique_delegate const & self, Parameters &&... parameters)
		{
			if constexpr (std::is_void_v<Return>)
			{
				std::invoke(*objectPtr<T>(self), std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return std::invoke(*objectPtr<T>(self), std::forward<Parameters>(parameters)...);
			}
		}

		template <typename T>
		static void moveImpl(unique_delegate & source, unique_delegate & destination) AZO_NOEXCEPT
		{
			destination.clear();

			if constexpr (StoresInline<T>)
			{
				std::construct_at(inlineInit<T>(destination), std::move(*objectPtr<T>(source)));
				std::destroy_at(objectPtr<T>(source));
			}
			else
			{
				std::construct_at(heapSlotInit<T>(destination), heapPtr<T>(source));
				std::destroy_at(std::addressof(heapPtr<T>(source)));
			}

			destination.m_ops = &OpsTable<T>;
			source.m_ops	  = nullptr;
		}

		template <typename T>
		static void destroyImpl(unique_delegate & self) AZO_NOEXCEPT
		{
			if constexpr (StoresInline<T>)
			{
				std::destroy_at(objectPtr<T>(self));
			}
			else
			{
				delete heapPtr<T>(self); // NOLINT(cppcoreguidelines-owning-memory): The ops table destroys the sole owned target.
				std::destroy_at(std::addressof(heapPtr<T>(self)));
			}

			self.m_ops = nullptr;
		}

		// Each stored type shares one immutable operations table.
		template <typename T>
		static constexpr ops OpsTable = { &invokeImpl<T>, &moveImpl<T>, &destroyImpl<T> };

		aligned_storage<InlineStorageSize, InlineStorageAlign> m_storage{};
		ops const * m_ops = nullptr;

		template <typename Callable>
		static constexpr bool ValidCallable = !std::same_as<std::remove_cvref_t<Callable>, unique_delegate> &&
											  std::is_invocable_r_v<Return, std::remove_cvref_t<Callable> const &, Parameters...>;

		template <typename T, typename... Arguments>
		void emplace(Arguments &&... arguments)
		{
			clear();

			// m_ops is set last so a throwing construction leaves the delegate empty.
			if constexpr (StoresInline<T>)
			{
				std::construct_at(inlineInit<T>(*this), AZO_FWD(arguments)...);
			}
			else
			{
				std::construct_at(heapSlotInit<T>(*this), new T(AZO_FWD(arguments)...));
			}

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
		unique_delegate() = default;

		// NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor,misc-explicit-constructor): Allow nullptr as an empty callback parameter.
		unique_delegate(std::nullptr_t) AZO_NOEXCEPT {}

		unique_delegate(unique_delegate const &)			 = delete;
		unique_delegate & operator=(unique_delegate const &) = delete;

		unique_delegate(unique_delegate && other) AZO_NOEXCEPT
		{
			if (other.m_ops != nullptr)
			{
				other.m_ops->Move(other, *this);
			}
		}

		unique_delegate & operator=(unique_delegate && other) AZO_NOEXCEPT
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
		explicit unique_delegate(Callable && callable)
		{
			using stored_type = std::remove_cvref_t<Callable>;
			emplace<stored_type>(AZO_FWD(callable));
		}

		~unique_delegate()
		{
			clear();
		}

		template <auto Function>
		[[nodiscard]] static unique_delegate bind()
		{
			unique_delegate result;
			result.emplace<free_function_wrapper<Function>>();

			return result;
		}

		/**
		 * \brief The borrowed object must outlive the delegate.
		 */
		template <typename Object, auto Method>
		[[nodiscard]] static unique_delegate bind(Object & object)
		{
			unique_delegate result;
			result.template emplace<member_function_wrapper<Object, Method>>(std::addressof(object));

			return result;
		}

		/**
		 * \brief Borrows a non-null object that must outlive the delegate.
		 */
		template <typename Object, auto Method>
		[[nodiscard]] static unique_delegate bind(Object * object)
		{
			AZO_ENFORCE(object != nullptr, "unique_delegate::bind requires a non-null object");

			unique_delegate result;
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

		void swap(unique_delegate & other) AZO_NOEXCEPT
		{
			if (this == std::addressof(other))
			{
				return;
			}

			unique_delegate temp = std::move(other);
			other				 = std::move(*this);
			*this				 = std::move(temp);
		}

		/**
		 * \brief Requires a non-empty delegate.
		 */
		// NOLINTNEXTLINE(modernize-use-nodiscard,performance-unnecessary-value-param): Keep value semantics and allow effectful calls without using results.
		Return invoke(Parameters... parameters) const
		{
			AZO_ENFORCE(m_ops != nullptr, "unique_delegate invoked while empty");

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
			AZO_ENFORCE(m_ops != nullptr, "unique_delegate invoked while empty");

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
