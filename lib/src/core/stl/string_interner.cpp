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

#include "azoth/core/stl/string_interner.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/memory/arena.hpp"

#include <algorithm>
#include <limits>
#include <memory>
#include <span>
#include <string_view>
#include <utility>

namespace azo
{
	string_interner::string_interner(string_interner && other) AZO_NOEXCEPT : m_storage(std::move(other.m_storage)),
																			  m_symbols(std::move(other.m_symbols)),
																			  m_names(std::move(other.m_names))
	{
		other.m_names.clear();
	}

	string_interner & string_interner::operator=(string_interner && other) AZO_NOEXCEPT
	{
		if (this != &other)
		{
			string_interner replacement(std::move(other));
			swap(replacement);
		}

		return *this;
	}

	string_interner::symbol_id string_interner::intern(std::string_view name)
	{
		if (const auto existing = m_symbols.find(name); existing != m_symbols.end())
		{
			return existing->second;
		}

		AZO_ENFORCE(m_names.size() <= (std::numeric_limits<symbol_id>::max)(), "string_interner symbol count exceeded", m_names.size());
		AZO_ENFORCE(name.size() < arena::get_max_size(), "string_interner string too large", name.size(), arena::get_max_size());

		if (!m_storage)
		{
			m_storage = std::make_unique<arena>();
		}

		std::span const buffer{ m_storage->allocate<char>(name.size() + 1), name.size() + 1 };
		std::ranges::copy(name, buffer.begin());
		buffer.back() = '\0';
		const std::string_view saved(buffer.data(), name.size());
		const auto symbol = static_cast<symbol_id>(m_names.size());
		m_names.push_back(saved);

#if AZOTH_COMPILER_EXCEPTIONS
		try
		{
			m_symbols.try_emplace(saved, symbol);
		}
		catch (...)
		{
			m_names.pop_back();
			throw;
		}
#else
		m_symbols.try_emplace(saved, symbol);
#endif

		return symbol;
	}

	string_interner::size_type string_interner::bytes_used() const AZO_NOEXCEPT
	{
		return m_storage ? m_storage->get_bytes_used() : 0;
	}

	void string_interner::reserve(size_type count)
	{
		AZO_ENFORCE(count == 0 || count - 1 <= (std::numeric_limits<symbol_id>::max)(), "string_interner symbol count exceeded", count);
		m_names.reserve(count);
		m_symbols.reserve(count);
	}

	void string_interner::clear() AZO_NOEXCEPT
	{
		m_symbols.clear();
		m_names.clear();

		if (m_storage)
		{
			(*m_storage).reset();
		}
	}

	void string_interner::swap(string_interner & other) AZO_NOEXCEPT
	{
		m_storage.swap(other.m_storage);
		m_symbols.swap(other.m_symbols);
		m_names.swap(other.m_names);
	}

	void swap(string_interner & left, string_interner & right) AZO_NOEXCEPT
	{
		left.swap(right);
	}
} // namespace azo
