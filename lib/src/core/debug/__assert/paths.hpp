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

#ifndef PATHS_HPP
#define PATHS_HPP

#include <azoth/core/debug/assert.hpp>
#include <azoth/core/debug/__assert/platform.hpp>

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace azo::debug
{

	namespace detail_assert
	{
		using path_components = std::vector<std::string>;

		path_components parse_path(std::string_view path);

		class path_trie
		{
			struct node
			{
				std::size_t downstream_paths{};
				bool terminal{};
				std::unordered_map<std::string, std::size_t> edges;
			};

			std::vector<node> m_nodes{ 1 };
			std::string m_root;

		public:
			explicit path_trie(std::string rootName) : m_root(std::move(rootName)) {}

			void insert(const path_components & path);
			[[nodiscard]] path_components disambiguate(const path_components & path) const;
		};

		class identity_path_handler : public path_handler
		{
		public:
			[[nodiscard]] std::unique_ptr<detail_assert::path_handler> clone() const override;
			std::string_view resolve_path(std::string_view path) override;
		};

		class disambiguating_path_handler : public path_handler
		{
			std::vector<std::string> m_paths;
			std::unordered_map<std::string, std::string> m_pathMap;

		public:
			[[nodiscard]] std::unique_ptr<detail_assert::path_handler> clone() const override;
			std::string_view resolve_path(std::string_view path) override;
			[[nodiscard]] bool has_add_path() const override;
			void add_path(std::string_view path) override;
			void finalize() override;
		};

		class basename_path_handler : public path_handler
		{
		public:
			[[nodiscard]] std::unique_ptr<detail_assert::path_handler> clone() const override;
			std::string_view resolve_path(std::string_view path) override;
		};
	} // namespace detail_assert

} // namespace azo::debug

#endif
