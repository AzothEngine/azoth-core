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

#include "azoth/base/attr/ide/rs_guard.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace azo
{
	template <typename F>
	requires std::is_object_v<F> && std::invocable<F &>
	class [[nodiscard]] AZO_IDE_ATTR_GUARD scope_exit
	{
		static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_invocable_v<F &>,
			"scope_exit cleanup must be noexcept so the guard's destructor stays noexcept during stack unwinding. "
			"Mark the lambda noexcept, for example make_scope_exit([&]() noexcept { ... }).");

	public:
		template <typename Fn>
		requires std::constructible_from<F, Fn>
		explicit constexpr scope_exit(Fn && fn) AZO_NOEXCEPT_COND(std::is_nothrow_constructible_v<F, Fn>) : m_fn(AZO_FWD(fn))
		{
		}

		scope_exit(const scope_exit &)			   = delete;
		scope_exit & operator=(const scope_exit &) = delete;

		constexpr scope_exit(scope_exit && other) AZO_NOEXCEPT_COND(std::is_nothrow_move_constructible_v<F>)
			: m_fn(std::move(other.m_fn)),
			  m_active(std::exchange(other.m_active, false))
		{
		}

		scope_exit & operator=(scope_exit &&) = delete;

		constexpr ~scope_exit() AZO_NOEXCEPT
		{
			if (m_active)
			{
				std::invoke(m_fn);
			}
		}

		constexpr void release() AZO_NOEXCEPT
		{
			m_active = false;
		}

		[[nodiscard]] constexpr bool active() const AZO_NOEXCEPT
		{
			return m_active;
		}

	private:
		[[no_unique_address]] F m_fn;
		bool m_active{ true };
	};

	template <typename F>
	scope_exit(F) -> scope_exit<std::decay_t<F>>;

	template <typename F>
	[[nodiscard]] constexpr auto make_scope_exit(F && fn) AZO_NOEXCEPT_EXPR(scope_exit<std::decay_t<F>>(AZO_FWD(fn))) -> scope_exit<std::decay_t<F>>
	{
		return scope_exit<std::decay_t<F>>(AZO_FWD(fn));
	}
} // namespace azo
