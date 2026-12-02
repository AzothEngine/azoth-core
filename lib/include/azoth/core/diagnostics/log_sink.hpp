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
#include "azoth/core/export/api.hpp"

#include <cstdint>
#include <string_view>

namespace azo
{
	enum class log_level : std::uint8_t
	{
		eTrace	 = 0,
		eDebug	 = 1,
		eInfo	 = 2,
		eWarning = 3,
		eError	 = 4,
		eFatal	 = 5, //!< AZO_LOG_FATAL and log::fatal flush before returning.
		eOff	 = 6, //!< Disables all message levels when used as a threshold.
	};

	[[nodiscard]] constexpr c_string ToString(log_level level) AZO_NOEXCEPT
	{
		switch (level)
		{
		case log_level::eTrace:	  return "TRACE";
		case log_level::eDebug:	  return "DEBUG";
		case log_level::eInfo:	  return "INFO";
		case log_level::eWarning: return "WARN";
		case log_level::eError:	  return "ERROR";
		case log_level::eFatal:	  return "FATAL";
		case log_level::eOff:	  return "OFF";
		}

		return "?";
	}

	/**
	 * \brief Pointers and text are valid only during i_log_sink::write.
	 */
	struct log_message
	{
		log_level level;
		c_string category;
		std::int64_t wallNanos; // Nanoseconds since the Unix epoch.
		c_string file;
		std::uint32_t line;
		std::string_view text;
	};

	class AZO_CORE_API i_log_sink
	{
	public:
		i_log_sink()							   = default;
		virtual ~i_log_sink()					   = default;
		i_log_sink(const i_log_sink &)			   = delete;
		i_log_sink & operator=(const i_log_sink &) = delete;
		i_log_sink(i_log_sink &&)				   = delete;
		i_log_sink & operator=(i_log_sink &&)	   = delete;

		virtual void write(const log_message & message) = 0;

		virtual void flush();
	};
} // namespace azo
