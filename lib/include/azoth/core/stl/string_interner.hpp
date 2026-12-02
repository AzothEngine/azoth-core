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

#include "azoth/core/stl/vector.hpp"

#include <azoth/base/pp/noexcept.hpp>
#include <azoth/core/debug/assert.hpp>
#include <azoth/core/export/api.hpp>
#include <azoth/core/memory/arena.hpp>
#include <azoth/core/stl/flat_hash_map.hpp>
#include <azoth/core/stl/unchecked_access.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

namespace azo
{
	class string_interner
	{
	public:
		using symbol_id = std::uint32_t;
		using size_type = std::size_t;

		string_interner()									 = default;
		~string_interner()									 = default;
		string_interner(const string_interner &)			 = delete;
		string_interner & operator=(const string_interner &) = delete;

		AZO_CORE_API string_interner(string_interner && other) AZO_NOEXCEPT;

		AZO_CORE_API string_interner & operator=(string_interner && other) AZO_NOEXCEPT;

		[[nodiscard]] AZO_CORE_API symbol_id intern(std::string_view name);

		[[nodiscard]] std::optional<symbol_id> find(std::string_view name) const
		{
			const auto existing = m_symbols.find(name);
			if (existing == m_symbols.end())
			{
				return std::nullopt;
			}

			return existing->second;
		}

		[[nodiscard]] std::string_view lookup(symbol_id symbol) const
		{
			AZO_ENFORCE(symbol < m_names.size(), "string_interner symbol out of range", symbol, m_names.size());

			return azo::unchecked_access(m_names, symbol);
		}

		[[nodiscard]] const char * c_str(symbol_id symbol) const
		{
			return lookup(symbol).data();
		}

		[[nodiscard]] size_type size() const AZO_NOEXCEPT
		{
			return m_names.size();
		}

		[[nodiscard]] bool empty() const AZO_NOEXCEPT
		{
			return m_names.empty();
		}

		[[nodiscard]] AZO_CORE_API size_type bytes_used() const AZO_NOEXCEPT;

		AZO_CORE_API void reserve(size_type count);

		/**
		 * \brief Invalidates all symbol IDs and borrowed views.
		 */
		AZO_CORE_API void clear() AZO_NOEXCEPT;

		AZO_CORE_API void swap(string_interner & other) AZO_NOEXCEPT;

		friend AZO_CORE_API void swap(string_interner & left, string_interner & right) AZO_NOEXCEPT;

	private:
		// arena is pinned. Holding it by pointer keeps the interner movable.
		std::unique_ptr<arena> m_storage;
		flat_hash_map<std::string_view, symbol_id> m_symbols;
		azo::vector<std::string_view> m_names;
	};
} // namespace azo
