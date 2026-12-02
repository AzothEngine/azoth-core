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

#include "azoth/core/debug/crash_report.hpp"

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/signal_safe_io.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace azo::debug
{
	namespace
	{
		const char * kind_string(findings_kind kind)
		{
			return kind == findings_kind::eHang ? "hang" : "crash";
		}

		// GPU identity is sanitized once so crash handlers emit it without escaping or allocating.
		constexpr std::size_t GpuAdapterMax = 128;
		constexpr std::size_t GpuDriverMax	= 48;
		std::array<char, GpuAdapterMax> g_GpuAdapter{};
		std::array<char, GpuDriverMax> g_GpuDriver{};

		void sanitize_copy(std::span<char> dst, const char * src)
		{
			const std::span<char> body = dst.first(dst.size() - 1); // The last slot is the terminator.
			auto cursor				   = body.begin();
			if (src != nullptr)
			{
				for (const char ch : std::string_view(src))
				{
					if (cursor == body.end())
					{
						break;
					}

					const auto code = static_cast<unsigned char>(ch);

					// Printable ASCII without the two characters that break an unescaped JSON string.
					*cursor++ = (code >= 0x20 && code < 0x7F && ch != '"' && ch != '\\') ? ch : '?';
				}
			}

			*cursor = '\0';
		}
	} // namespace

	void set_crash_gpu_info(const char * adapter, const char * driverVersion) AZO_NOEXCEPT
	{
		sanitize_copy(g_GpuAdapter, adapter);
		sanitize_copy(g_GpuDriver, driverVersion);
	}

	void write_findings_json(int fd, const crash_findings & findings)
	{
		safe_write(fd, "{\"schema\":");
		safe_write_uint(fd, CrashFindingsSchema);
		safe_write(fd, R"(,"kind":")");
		safe_write(fd, kind_string(findings.kind));
		safe_write(fd, R"(","reason":")");
		safe_write(fd, findings.reason);
		safe_write(fd, R"(","signal":)");
		safe_write_uint(fd, static_cast<std::uint32_t>(findings.signalNumber));
		safe_write(fd, ",\"pid\":");
		safe_write_uint(fd, findings.pid);
		safe_write(fd, ",\"frame\":");
		safe_write_uint(fd, findings.frame);
		safe_write(fd, ",\"tsc\":");
		safe_write_uint(fd, findings.tsc);
		safe_write(fd, ",\"threads\":[");
		std::uint32_t written = 0;
		for (const thread_frames & thread : std::span(findings.threads, findings.threadCount))
		{
			if (written++ != 0)
			{
				safe_write(fd, ",");
			}

			safe_write(fd, "{\"index\":");
			safe_write_uint(fd, thread.threadIndex);
			safe_write(fd, ",\"frames\":[");
			std::uint32_t frames = 0;
			for (const std::uint64_t address : std::span(thread.frames, thread.frameCount))
			{
				if (frames++ != 0)
				{
					safe_write(fd, ",");
				}

				safe_write(fd, "\"");
				safe_write_hex(fd, address);
				safe_write(fd, "\"");
			}

			safe_write(fd, "]}");
		}

		safe_write(fd, R"(],"gpuAdapter":")");
		safe_write(fd, g_GpuAdapter.data());
		safe_write(fd, R"(","gpuDriver":")");
		safe_write(fd, g_GpuDriver.data());
		safe_write(fd, "\"}\n");
	}

	bool write_findings_json_file(const char * path, const crash_findings & findings)
	{
		const int fd = safe_open_truncate(path);
		if (fd < 0)
		{
			return false;
		}

		write_findings_json(fd, findings);
		safe_close(fd);

		return true;
	}

} // namespace azo::debug
