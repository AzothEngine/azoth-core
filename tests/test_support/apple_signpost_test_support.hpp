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

#include <azoth/base/config/platform.hpp>
#include <azoth/base/pp/forward.hpp>
#include <azoth/base/pp/noexcept.hpp>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace azo::test::apple_signpost
{

	// The shimmed calls are OS_NOTHROW. A recording failure aborts instead of unwinding.
	template <class Fn>
	decltype(auto) Nothrow(Fn && fn) AZO_NOEXCEPT
	{
#if AZOTH_COMPILER_EXCEPTIONS
		try
		{
			return AZO_FWD(fn)();
		}
		catch (...)
		{
			std::abort();
		}
#else
		return AZO_FWD(fn)();
#endif
	}

	struct log
	{
		std::string Subsystem;
		std::string Category;
	};

	using signpost_id = std::uint64_t;

	inline constexpr signpost_id NullId		 = 0;
	inline constexpr signpost_id InvalidId	 = ~signpost_id{ 0 };
	inline constexpr signpost_id ExclusiveId = 0xEEEEB0B5B2B2EEEE;

	enum class record_kind : std::uint8_t
	{
		eIntervalBegin,
		eIntervalEnd,
		eEvent,
	};

	struct record
	{
		record_kind Kind;
		log * Logger   = nullptr;
		signpost_id Id = 0;
		std::string Name;
		std::string Payload;
	};

	inline log * create_log(const char * subsystem, const char * category)
	{
		static std::vector<std::unique_ptr<log>> s_Logs;
		s_Logs.emplace_back(std::make_unique<log>(log{
			.Subsystem = subsystem != nullptr ? subsystem : "",
			.Category  = category != nullptr ? category : "",
		}));

		return s_Logs.back().get();
	}

	inline std::vector<record> & records()
	{
		static std::vector<record> s_Records;

		return s_Records;
	}

	inline bool & enabled_flag()
	{
		static bool s_Enabled = true;

		return s_Enabled;
	}

	inline signpost_id & next_id()
	{
		static signpost_id s_NextId = 1;

		return s_NextId;
	}

	inline void reset()
	{
		records().clear();
		enabled_flag() = true;
		next_id()	   = 1;
	}

	inline void set_enabled(bool enabled)
	{
		enabled_flag() = enabled;
	}

	inline bool emits(signpost_id id)
	{
		return id != NullId && id != InvalidId && enabled_flag();
	}

	inline std::string normalize_format(const char * format)
	{
		if (format == nullptr)
		{
			return {};
		}

		std::string normalized{ format };
		std::string const token = "%{public}";
		std::size_t pos			= 0;
		while ((pos = normalized.find(token, pos)) != std::string::npos)
		{
			normalized.erase(pos + 1, token.size() - 1);
		}

		return normalized;
	}

	template <class... Args>
	std::string format_payload(const char * format, Args... args)
	{
		if (format == nullptr)
		{
			return {};
		}

		std::string const normalized = normalize_format(format);
		int const needed			 = std::snprintf(nullptr, 0, normalized.c_str(), args...);
		if (needed <= 0)
		{
			return {};
		}

		std::string payload(static_cast<std::size_t>(needed) + 1, '\0');
		std::snprintf(payload.data(), payload.size(), normalized.c_str(), args...);
		payload.pop_back();

		return payload;
	}

	inline void add_record(record_kind kind, log * log, signpost_id id, const char * name, std::string payload = {})
	{
		records().push_back(record{
			.Kind	 = kind,
			.Logger	 = log,
			.Id		 = id,
			.Name	 = name != nullptr ? name : "",
			.Payload = std::move(payload),
		});
	}

	template <class... Args>
	void add_formatted_record(record_kind kind, log * log, signpost_id id, const char * name, const char * format, Args... args)
	{
		add_record(kind, log, id, name, format_payload(format, args...));
	}

} // namespace azo::test::apple_signpost
