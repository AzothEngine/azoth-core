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
#include "azoth/core/debug/reporter_args.hpp" // IWYU pragma: export
#include "azoth/core/export/api.hpp"

// Crash and hang JSON stores raw return addresses. The reader symbolizes them with the module map.

#include <cstdint>

namespace azo::debug
{
	inline constexpr std::uint32_t CrashFindingsSchema = 2;

	enum class findings_kind : std::uint8_t
	{
		eCrash = 0, //!< signalNumber holds the POSIX signal or Windows exception code.
		eHang  = 1, //!< The watchdog samples live threads with signalNumber set to zero.
	};

	/**
	 * \brief The borrowed frame address array must outlive the report write.
	 */
	struct thread_frames
	{
		std::uint32_t threadIndex	 = 0;
		std::uint32_t frameCount	 = 0;
		const std::uint64_t * frames = nullptr;
	};

	/**
	 * \brief The borrowed reason string and thread records must outlive the report write.
	 */
	struct crash_findings
	{
		findings_kind kind			  = findings_kind::eCrash;
		const char * reason			  = "";
		int signalNumber			  = 0;
		std::uint32_t pid			  = 0;
		std::uint64_t frame			  = 0;
		std::uint64_t tsc			  = 0;
		const thread_frames * threads = nullptr;
		std::uint32_t threadCount	  = 0;
	};

	AZO_CORE_API void write_findings_json(int fd, const crash_findings & findings);

	AZO_CORE_API bool write_findings_json_file(const char * path, const crash_findings & findings);

	AZO_CORE_API void set_crash_gpu_info(const char * adapter, const char * driverVersion) AZO_NOEXCEPT;
} // namespace azo::debug
