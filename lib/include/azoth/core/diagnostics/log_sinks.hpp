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

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/c_string.hpp"
#include "azoth/core/diagnostics/log_sink.hpp"

#include <cstdio>
#include <string>

namespace azo
{
	// Writes formatted records to stderr.
	class AZO_CORE_API console_sink final : public i_log_sink
	{
	public:
		void write(const log_message & message) override;
		void flush() override;

	private:
		std::string m_line;
	};

	// Opens the file at construction and appends formatted records without rotation.
	class AZO_CORE_API file_sink final : public i_log_sink
	{
	public:
		explicit file_sink(c_string path);
		~file_sink() override;

		file_sink(const file_sink &)			 = delete;
		file_sink & operator=(const file_sink &) = delete;
		file_sink(file_sink &&)					 = delete;
		file_sink & operator=(file_sink &&)		 = delete;

		void write(const log_message & message) override;
		void flush() override;

		[[nodiscard]] bool is_open() const AZO_NOEXCEPT;

	private:
		std::FILE * m_file = nullptr;
		std::string m_line;
	};
} // namespace azo
