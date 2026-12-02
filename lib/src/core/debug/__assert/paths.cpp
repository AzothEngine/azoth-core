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

#include "paths.hpp"

#include "common.hpp"
#include "utils.hpp"

#include <azoth/core/debug/assert.hpp>
#include <azoth/core/debug/__assert/platform.hpp>
#include <azoth/core/debug/__assert/utilities.hpp>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace azo::debug::detail_assert
{
#if IS_WINDOWS
	constexpr std::string_view PathDelim = "/\\";
#else
	constexpr std::string_view PathDelim = "/";
#endif

	path_components parse_path(const std::string_view path)
	{
		const auto normalized = std::filesystem::path(path).lexically_normal().generic_string();
		path_components parts;
		for (const auto part : split(normalized, "/"))
		{
			parts.emplace_back(part);
		}

		return parts;
	}

	void path_trie::insert(const path_components & path)
	{
		AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(!path.empty() && path.back() == m_root);
		std::size_t current = 0;
		for (const auto & component : path | std::views::reverse | std::views::drop(1))
		{
			const auto edge = m_nodes.at(current).edges.find(component);
			if (edge != m_nodes.at(current).edges.end())
			{
				current = edge->second;
			}
			else
			{
				const auto next = m_nodes.size();
				m_nodes.emplace_back();
				m_nodes.at(current).edges.emplace(component, next);
				current = next;
			}
		}

		if (m_nodes.at(current).terminal)
		{
			return;
		}

		m_nodes.at(current).terminal = true;
		++m_nodes.front().downstream_paths;
		current = 0;
		for (const auto & component : path | std::views::reverse | std::views::drop(1))
		{
			current = m_nodes.at(current).edges.at(component);
			++m_nodes.at(current).downstream_paths;
		}
	}

	path_components path_trie::disambiguate(const path_components & path) const
	{
		AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(!path.empty() && path.back() == m_root);
		path_components suffix{ m_root };
		std::size_t current = 0;
		for (const auto & component : path | std::views::reverse | std::views::drop(1))
		{
			AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(m_nodes.at(current).downstream_paths >= 1);
			if (m_nodes.at(current).downstream_paths == 1)
			{
				break;
			}

			current = m_nodes.at(current).edges.at(component);
			suffix.push_back(component);
		}

		std::ranges::reverse(suffix);

		return suffix;
	}

	bool path_handler::has_add_path() const
	{
		return false;
	}

	void path_handler::add_path([[maybe_unused]] std::string_view path)
	{
		AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(false, "Improper path_handler::add_path");
	}

	void path_handler::finalize()
	{
		AZO_ASSERT_PRIMITIVE_DEBUG_ASSERT(false, "Improper path_handler::finalize");
	}

	std::unique_ptr<detail_assert::path_handler> identity_path_handler::clone() const
	{
		return std::make_unique<identity_path_handler>(*this);
	}

	std::string_view identity_path_handler::resolve_path(std::string_view path)
	{
		return path;
	}

	std::unique_ptr<detail_assert::path_handler> disambiguating_path_handler::clone() const
	{
		return std::make_unique<disambiguating_path_handler>(*this);
	}

	std::string_view disambiguating_path_handler::resolve_path(std::string_view path)
	{
		return m_pathMap.at(std::string(path));
	}

	bool disambiguating_path_handler::has_add_path() const
	{
		return true;
	}

	void disambiguating_path_handler::add_path(std::string_view path)
	{
		m_paths.emplace_back(path);
	}

	void disambiguating_path_handler::finalize()
	{
		std::unordered_map<std::string, path_components> parsedPaths;
		std::unordered_map<std::string, path_trie> tries;
		for (const auto & path : m_paths)
		{
			if (!parsedPaths.contains(path))
			{
				auto parsedPath		  = parse_path(path);
				const auto & fileName = parsedPath.back();
				tries.try_emplace(fileName, fileName).first->second.insert(parsedPath);
				parsedPaths.emplace(path, std::move(parsedPath));
			}
		}

		std::unordered_map<std::string, std::string> files;
		for (const auto & [raw, parsedPath] : parsedPaths)
		{
			const std::string newPath = join(tries.at(parsedPath.back()).disambiguate(parsedPath), "/");
			files.emplace(raw, newPath);
		}

		m_pathMap = std::move(files);
	}

	std::unique_ptr<detail_assert::path_handler> basename_path_handler::clone() const
	{
		return std::make_unique<basename_path_handler>(*this);
	}

	std::string_view basename_path_handler::resolve_path(std::string_view path)
	{
		const auto last = path.find_last_of(PathDelim);

		return path.substr(last == std::string_view::npos ? 0 : last + 1);
	}
} // namespace azo::debug::detail_assert
