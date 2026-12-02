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

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/delegates/delegate.hpp"
#include "azoth/core/stl/vector.hpp"

#include "unique_delegate.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

namespace azo
{
	namespace detail_stl
	{
		// Events in every module share one subscription counter.
		[[nodiscard]] AZO_CORE_API std::uint64_t next_event_subscription_id() AZO_NOEXCEPT;
	} // namespace detail_stl

	struct event_args
	{
	};

	/**
	 * \brief Token from event::subscribe. ID zero means unbound.
	 */
	class event_subscription
	{
		std::uint64_t m_id = 0;

	public:
		constexpr event_subscription() = default;

		explicit constexpr event_subscription(std::uint64_t id) AZO_NOEXCEPT : m_id(id) {}

		[[nodiscard]] constexpr bool is_valid() const AZO_NOEXCEPT
		{
			return m_id != 0;
		}

		[[nodiscard]] constexpr std::uint64_t get_id() const AZO_NOEXCEPT
		{
			return m_id;
		}

		[[nodiscard]] constexpr explicit operator bool() const AZO_NOEXCEPT
		{
			return is_valid();
		}

		friend constexpr bool operator==(event_subscription const &, event_subscription const &) = default;
	};

	template <typename Signature>
	class event;

	template <typename Signature>
	class event_view;

	/**
	 * \brief Non-owning subscription view. The event must outlive it.
	 */
	template <typename Return, typename... Parameters>
	class event_view<Return(Parameters...)>
	{
		event<Return(Parameters...)> * m_owner = nullptr;

		explicit event_view(event<Return(Parameters...)> & owner) AZO_NOEXCEPT : m_owner(std::addressof(owner)) {}

		[[nodiscard]] event<Return(Parameters...)> & getOwner() const
		{
			AZO_ENFORCE(m_owner != nullptr, "event_view is not bound to an event");

			return *m_owner;
		}

		friend class event<Return(Parameters...)>;

	public:
		event_view() = default;

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_owner == nullptr || m_owner->empty();
		}

		[[nodiscard]] explicit operator bool() const AZO_NOEXCEPT
		{
			return m_owner != nullptr && static_cast<bool>(*m_owner);
		}

		[[nodiscard]] std::size_t size() const AZO_NOEXCEPT
		{
			return m_owner == nullptr ? 0 : m_owner->size();
		}

		template <typename Callable>
		[[nodiscard]] event_subscription subscribe(Callable && callable)
		{
			return getOwner().subscribe(AZO_FWD(callable));
		}

		[[nodiscard]] bool unsubscribe(event_subscription subscription)
		{
			return getOwner().unsubscribe(subscription);
		}

		template <typename Callable>
		[[nodiscard]] event_subscription operator+=(Callable && callable)
		{
			return getOwner().subscribe(AZO_FWD(callable));
		}

		event_view & operator-=(event_subscription subscription)
		{
			AZO_DISCARD(getOwner().unsubscribe(subscription));

			return *this;
		}
	};

	/**
	 * \brief Caller-synchronized event raised in subscription order. Removals wait for the outermost raise to return and additions for a later raise.
	 */
	template <typename Return, typename... Parameters>
	class event<Return(Parameters...)>
	{
	public:
		using signature_type = Return(Parameters...);
		using delegate_type	 = unique_delegate<signature_type>;
		using view_type		 = event_view<signature_type>;

	private:
		template <typename Parameter>
		using broadcast_parameter = std::conditional_t<std::is_reference_v<Parameter>, Parameter, Parameter const &>;

		struct slot
		{
			std::uint64_t Id = 0;
			delegate_type Handler{};
		};

		azo::vector<slot> m_slots{};
		// Handlers in m_pending cannot run until the outermost raise finishes.
		azo::vector<slot> m_pending{};
		std::size_t m_liveCount		  = 0;
		std::size_t m_raiseDepth	  = 0;
		std::size_t m_deferredReserve = 0;

		[[nodiscard]] static std::uint64_t nextId() AZO_NOEXCEPT
		{
			return detail_stl::next_event_subscription_id();
		}

		// Settle only at raise depth zero. No handler runs from m_slots then.
		void settle()
		{
			auto const required = (std::max)(m_deferredReserve, m_slots.size() + m_pending.size());
			if (required > m_slots.capacity())
			{
				auto const capacity = m_slots.capacity();
				auto const growth	= capacity + (std::min)(capacity, m_slots.max_size() - capacity);
				m_slots.reserve((std::max)(required, growth));
			}

			m_deferredReserve = 0;

			for (event::slot & slot : m_pending)
			{
				m_slots.push_back(std::move(slot));
			}

			m_pending.clear();

			m_slots.erase(std::remove_if(m_slots.begin(),
							  m_slots.end(),
							  [](event::slot const & slot)
							  {
								  return slot.Id == 0 || slot.Handler.empty();
							  }),
				m_slots.end());
		}

		void endRaise()
		{
			--m_raiseDepth;

			if (m_raiseDepth == 0)
			{
				settle();
			}
		}

	public:
		event() = default;

		event(event const &)			 = delete;
		event & operator=(event const &) = delete;
		~event()						 = default;

		event(event && other) AZO_NOEXCEPT
			: m_slots(std::move(other.m_slots)),
			  m_pending(std::move(other.m_pending)),
			  m_liveCount(std::exchange(other.m_liveCount, 0)),
			  m_raiseDepth(std::exchange(other.m_raiseDepth, 0)),
			  m_deferredReserve(std::exchange(other.m_deferredReserve, 0))
		{
		}

		event & operator=(event && other) AZO_NOEXCEPT
		{
			if (this != std::addressof(other))
			{
				m_slots			  = std::move(other.m_slots);
				m_pending		  = std::move(other.m_pending);
				m_liveCount		  = std::exchange(other.m_liveCount, 0);
				m_raiseDepth	  = std::exchange(other.m_raiseDepth, 0);
				m_deferredReserve = std::exchange(other.m_deferredReserve, 0);
			}

			return *this;
		}

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_liveCount == 0;
		}

		[[nodiscard]] explicit operator bool() const AZO_NOEXCEPT
		{
			return m_liveCount != 0;
		}

		[[nodiscard]] std::size_t size() const AZO_NOEXCEPT
		{
			return m_liveCount;
		}

		void clear() AZO_NOEXCEPT
		{
			// Defer erasure to settle() while handlers are running from m_slots.
			if (m_raiseDepth != 0)
			{
				for (event::slot & slot : m_slots)
				{
					slot.Id = 0;
				}
			}
			else
			{
				m_slots.clear();
			}

			m_pending.clear();
			m_liveCount = 0;
		}

		void reserve(std::size_t count)
		{
			if (m_raiseDepth != 0)
			{
				m_deferredReserve = (std::max)(m_deferredReserve, count);
			}
			else
			{
				m_slots.reserve(count);
			}
		}

		[[nodiscard]] view_type view() AZO_NOEXCEPT
		{
			return view_type{ *this };
		}

		template <typename Callable>
		[[nodiscard]] event_subscription subscribe(Callable && callable)
		{
			auto id			   = nextId();
			auto & destination = m_raiseDepth == 0 ? m_slots : m_pending;
			destination.push_back(slot{
				.Id = id,
				.Handler =
					delegate_type{
						AZO_FWD(callable),
					},
			});

			++m_liveCount;

			return event_subscription{ id };
		}

		[[nodiscard]] bool unsubscribe(event_subscription subscription)
		{
			if (!subscription.is_valid())
			{
				return false;
			}

			for (event::slot & slot : m_slots)
			{
				if (slot.Id == subscription.get_id())
				{
					slot.Id = 0;
					--m_liveCount;

					if (m_raiseDepth == 0)
					{
						slot.Handler.clear();
						settle();
					}

					return true;
				}
			}

			for (event::slot & slot : m_pending)
			{
				if (slot.Id == subscription.get_id())
				{
					slot.Id = 0;
					slot.Handler.clear();
					--m_liveCount;

					return true;
				}
			}

			return false;
		}

		template <typename Callable>
		[[nodiscard]] event_subscription operator+=(Callable && callable)
		{
			return subscribe(AZO_FWD(callable));
		}

		event & operator-=(event_subscription subscription)
		{
			AZO_DISCARD(unsubscribe(subscription));

			return *this;
		}

		/**
		 * \brief A non-void raise returns the last handler's result. A handler must produce one.
		 */
		// NOLINTNEXTLINE(performance-unnecessary-value-param): Own the value snapshot before broadcasting copies.
		Return raise(Parameters... parameters)
		requires((std::is_reference_v<Parameters> || std::is_copy_constructible_v<Parameters>) && ...)
		{
			if constexpr (std::is_void_v<Return>)
			{
				++m_raiseDepth;

#if AZOTH_COMPILER_EXCEPTIONS
				try
#endif
				{
					for (event::slot & slot : m_slots)
					{
						if (slot.Id != 0 && !slot.Handler.empty())
						{
							slot.Handler.invoke(static_cast<broadcast_parameter<Parameters>>(parameters)...);
						}
					}
				}
#if AZOTH_COMPILER_EXCEPTIONS
				catch (...)
				{
					endRaise();

					throw;
				}
#endif

				endRaise();

				return;
			}
			else
			{
				AZO_ENFORCE(m_liveCount != 0, "event::raise has no subscriber to produce a result");

				++m_raiseDepth;

				std::optional<Return> result;

#if AZOTH_COMPILER_EXCEPTIONS
				try
#endif
				{
					for (event::slot & slot : m_slots)
					{
						if (slot.Id != 0 && !slot.Handler.empty())
						{
							// Destroy the previous result before invoking the next handler.
							result.reset();
							result.emplace(slot.Handler.invoke(static_cast<broadcast_parameter<Parameters>>(parameters)...));
						}
					}
				}
#if AZOTH_COMPILER_EXCEPTIONS
				catch (...)
				{
					endRaise();

					throw;
				}
#endif

				endRaise();

				AZO_ENFORCE(result.has_value(), "event::raise produced no result");

				// NOLINTNEXTLINE(bugprone-unchecked-optional-access). AZO_ENFORCE above traps an empty value.
				return std::move(*result);
			}
		}

		Return operator()(Parameters... parameters)
		requires((std::is_reference_v<Parameters> || std::is_copy_constructible_v<Parameters>) && ...)
		{
			if constexpr (std::is_void_v<Return>)
			{
				raise(std::forward<Parameters>(parameters)...);
				return;
			}
			else
			{
				return raise(std::forward<Parameters>(parameters)...);
			}
		}
	};

	template <typename Sender = void const *>
	using event_handler = delegate<void(Sender, event_args const &)>;

	template <typename TEventArgs, typename Sender = void const *>
	using typed_event_handler = delegate<void(Sender, TEventArgs const &)>;
} // namespace azo
