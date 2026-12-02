#pragma once

#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

namespace azo::test
{
	[[nodiscard]] inline std::expected<std::filesystem::path, std::error_code> reserve_temp_directory(const std::filesystem::path & stem)
	{
		for (std::uint64_t suffix = 0;; ++suffix)
		{
			auto candidate = stem;
			candidate += "." + std::to_string(suffix);
			std::error_code error;
			if (std::filesystem::create_directory(candidate, error))
				return std::move(candidate);

			if (error && error != std::errc::file_exists)
				return std::unexpected(error);
		}
	}
} // namespace azo::test
