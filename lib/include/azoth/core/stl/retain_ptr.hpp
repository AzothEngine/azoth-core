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

#include <atomic>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <utility>

namespace azo
{
	// ReSharper disable once CppRedundantFwdClassOrEnumSpecifier
	template <typename T>
	struct retain_traits;

	template <typename>
	class atomic_reference_count
	{
		template <typename>
		friend struct retain_traits;

	protected:
		constexpr atomic_reference_count() AZO_NOEXCEPT = default;

		constexpr atomic_reference_count(const atomic_reference_count & /*unused*/) AZO_NOEXCEPT {}

		constexpr atomic_reference_count(atomic_reference_count && /*unused*/) AZO_NOEXCEPT {}

		constexpr atomic_reference_count & operator=(const atomic_reference_count & /*unused*/) AZO_NOEXCEPT
		{
			return *this;
		}

		constexpr atomic_reference_count & operator=(atomic_reference_count && /*unused*/) AZO_NOEXCEPT
		{
			return *this;
		}

		~atomic_reference_count() = default;

	private:
		std::atomic<std::uint32_t> m_count{ 1 };
	};

	template <typename>
	class reference_count
	{
		template <typename>
		friend struct retain_traits;

	protected:
		constexpr reference_count() AZO_NOEXCEPT = default;

		constexpr reference_count(const reference_count & /*unused*/) AZO_NOEXCEPT {}

		constexpr reference_count(reference_count && /*unused*/) AZO_NOEXCEPT {}

		constexpr reference_count & operator=(const reference_count & /*unused*/) AZO_NOEXCEPT
		{
			return *this;
		}

		constexpr reference_count & operator=(reference_count && /*unused*/) AZO_NOEXCEPT
		{
			return *this;
		}

		constexpr ~reference_count() = default;

	private:
		std::uint32_t m_count{ 1 };
	};

	struct retain_object
	{
		explicit constexpr retain_object() AZO_NOEXCEPT = default;
	};

	struct adopt_object
	{
		explicit constexpr adopt_object() AZO_NOEXCEPT = default;
	};

	template <typename T>
	struct retain_traits final
	{
		template <typename Base>
		requires std::derived_from<T, atomic_reference_count<Base>>
		static void increment(atomic_reference_count<Base> * counted) AZO_NOEXCEPT
		{
			counted->m_count.fetch_add(1, std::memory_order_relaxed);
		}

		template <typename Base>
		requires std::derived_from<T, atomic_reference_count<Base>>
		static void decrement(atomic_reference_count<Base> * counted) AZO_NOEXCEPT
		{
			if (counted->m_count.fetch_sub(1, std::memory_order_acq_rel) == 1)
			{
				delete static_cast<T *>(counted); // NOLINT(cppcoreguidelines-owning-memory): The last reference destroys the object.
			}
		}

		template <typename Base>
		requires std::derived_from<T, atomic_reference_count<Base>>
		[[nodiscard]] static std::uint32_t use_count(const atomic_reference_count<Base> * counted) AZO_NOEXCEPT
		{
			return counted->m_count.load(std::memory_order_relaxed);
		}

		template <typename Base>
		requires std::derived_from<T, reference_count<Base>>
		static constexpr void increment(reference_count<Base> * counted) AZO_NOEXCEPT
		{
			++counted->m_count;
		}

		template <typename Base>
		requires std::derived_from<T, reference_count<Base>>
		static constexpr void decrement(reference_count<Base> * counted) AZO_NOEXCEPT
		{
			--counted->m_count;
			if (counted->m_count == 0)
			{
				delete static_cast<T *>(counted); // NOLINT(cppcoreguidelines-owning-memory): The last reference destroys the object.
			}
		}

		template <typename Base>
		requires std::derived_from<T, reference_count<Base>>
		[[nodiscard]] static constexpr std::uint32_t use_count(const reference_count<Base> * counted) AZO_NOEXCEPT
		{
			return counted->m_count;
		}
	};

	namespace detail_retain_ptr
	{
		template <typename T, typename>
		struct pointer_of
		{
			using type = T *;
		};

		template <typename T, typename Traits>
		requires requires { typename Traits::pointer; }
		struct pointer_of<T, Traits>
		{
			using type = Traits::pointer;
		};

		template <typename>
		struct default_action_of
		{
			using type = adopt_object;
		};

		template <typename Traits>
		requires requires { typename Traits::default_action; }
		struct default_action_of<Traits>
		{
			using type = Traits::default_action;
		};
	} // namespace detail_retain_ptr

	template <typename T, typename Traits = retain_traits<T>>
	class retain_ptr
	{
	public:
		using element_type	 = T;
		using traits_type	 = Traits;
		using pointer		 = detail_retain_ptr::pointer_of<T, Traits>::type;
		using default_action = detail_retain_ptr::default_action_of<Traits>::type;

		static_assert(std::same_as<default_action, adopt_object> || std::same_as<default_action, retain_object>,
			"traits_type::default_action must be adopt_object or retain_object");

		constexpr retain_ptr() AZO_NOEXCEPT = default;

		constexpr explicit(false) retain_ptr(std::nullptr_t) AZO_NOEXCEPT {}

		constexpr retain_ptr(pointer object, adopt_object /*unused*/) AZO_NOEXCEPT : m_pointer(object) {}

		constexpr retain_ptr(pointer object, retain_object /*unused*/) : m_pointer(object)
		{
			retain();
		}

		constexpr explicit retain_ptr(pointer object) : retain_ptr(object, default_action{}) {}

		constexpr retain_ptr(const retain_ptr & other) : m_pointer(other.m_pointer)
		{
			retain();
		}

		constexpr retain_ptr(retain_ptr && other) AZO_NOEXCEPT : m_pointer(other.detach()) {}

		constexpr ~retain_ptr()
		{
			release();
		}

		constexpr retain_ptr & operator=(const retain_ptr & other)
		{
			retain_ptr(other).swap(*this);

			return *this;
		}

		constexpr retain_ptr & operator=(retain_ptr && other) AZO_NOEXCEPT
		{
			retain_ptr(std::move(other)).swap(*this);

			return *this;
		}

		constexpr retain_ptr & operator=(std::nullptr_t) AZO_NOEXCEPT
		{
			reset();

			return *this;
		}

		constexpr void swap(retain_ptr & other) AZO_NOEXCEPT
		{
			std::swap(m_pointer, other.m_pointer);
		}

		friend constexpr void swap(retain_ptr & left, retain_ptr & right) AZO_NOEXCEPT
		{
			left.swap(right);
		}

		[[nodiscard]] constexpr explicit operator bool() const AZO_NOEXCEPT
		{
			return static_cast<bool>(m_pointer);
		}

		[[nodiscard]] constexpr decltype(auto) operator*() const AZO_NOEXCEPT
		{
			return *m_pointer;
		}

		[[nodiscard]] constexpr pointer operator->() const AZO_NOEXCEPT
		{
			return m_pointer;
		}

		[[nodiscard]] constexpr pointer get() const AZO_NOEXCEPT
		{
			return m_pointer;
		}

		[[nodiscard]] constexpr auto use_count() const
		requires requires(pointer object) { traits_type::use_count(object); }
		{
			using Count = std::remove_cvref_t<decltype(traits_type::use_count(m_pointer))>;

			return m_pointer ? traits_type::use_count(m_pointer) : Count{};
		}

		[[nodiscard]] constexpr pointer detach() AZO_NOEXCEPT
		{
			return std::exchange(m_pointer, pointer{});
		}

		constexpr void reset() AZO_NOEXCEPT
		{
			retain_ptr().swap(*this);
		}

		constexpr void reset(pointer object, adopt_object /*unused*/) AZO_NOEXCEPT
		{
			retain_ptr(object, adopt_object{}).swap(*this);
		}

		constexpr void reset(pointer object, retain_object /*unused*/)
		{
			retain_ptr(object, retain_object{}).swap(*this);
		}

		constexpr void reset(pointer object)
		{
			retain_ptr(object, default_action{}).swap(*this);
		}

		[[nodiscard]] friend constexpr bool operator==(const retain_ptr & left, const retain_ptr & right) AZO_NOEXCEPT
		{
			return left.m_pointer == right.m_pointer;
		}

		[[nodiscard]] friend constexpr auto operator<=>(const retain_ptr & left, const retain_ptr & right) AZO_NOEXCEPT
		{
			return std::compare_three_way{}(left.m_pointer, right.m_pointer);
		}

		[[nodiscard]] friend constexpr bool operator==(const retain_ptr & left, std::nullptr_t) AZO_NOEXCEPT
		{
			return !left;
		}

		[[nodiscard]] friend constexpr auto operator<=>(const retain_ptr & left, std::nullptr_t) AZO_NOEXCEPT
		{
			return std::compare_three_way{}(left.m_pointer, static_cast<pointer>(nullptr));
		}

	private:
		constexpr void retain() const
		{
			if (m_pointer)
			{
				traits_type::increment(m_pointer);
			}
		}

		constexpr void release() const AZO_NOEXCEPT
		{
			if (m_pointer)
			{
				traits_type::decrement(m_pointer);
			}
		}

		pointer m_pointer{};
	};

	template <typename T, typename... Args>
	[[nodiscard]] constexpr retain_ptr<T> make_retain(Args &&... args)
	{
		// NOLINTNEXTLINE(cppcoreguidelines-owning-memory): The returned retain_ptr adopts the new object.
		return retain_ptr<T>(new T(AZO_FWD(args)...), adopt_object{});
	}

	template <typename To, typename From>
	[[nodiscard]] constexpr retain_ptr<To> static_retain_pointer_cast(const retain_ptr<From> & source)
	{
		return retain_ptr<To>(static_cast<To *>(source.get()), retain_object{});
	}
} // namespace azo

template <typename T, typename Traits>
struct std::hash<azo::retain_ptr<T, Traits>>
{
	[[nodiscard]] std::size_t operator()(const azo::retain_ptr<T, Traits> & owner) const AZO_NOEXCEPT
	{
		return std::hash<typename azo::retain_ptr<T, Traits>::pointer>{}(owner.get());
	}
};
