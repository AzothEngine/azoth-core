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

#include "azoth/base/cc/attr/assume.h"

#include "azoth/base/attr/align_func.hpp"
#include "azoth/base/attr/cold.hpp"
#include "azoth/base/attr/export.hpp"
#include "azoth/base/attr/flatten.hpp"
#include "azoth/base/attr/force_inline.hpp"
#include "azoth/base/attr/force_inline_lambda.hpp"
#include "azoth/base/attr/hot.hpp"
#include "azoth/base/attr/import.hpp"
#include "azoth/base/attr/indeterminate.hpp"
#include "azoth/base/attr/lifetime_bound.hpp"
#include "azoth/base/attr/no_inline.hpp"
#include "azoth/base/attr/no_unique_address.hpp"
#include "azoth/base/attr/packed.hpp"
#include "azoth/base/attr/pure.hpp"
#include "azoth/base/attr/sanitizers/no_sanitize_address.hpp"
#include "azoth/base/attr/sanitizers/no_sanitize_undefined.hpp"
#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/compilers/warning_clang.hpp"
#include "azoth/base/pp/compilers/warning_gcc.hpp"
#include "azoth/base/pp/compilers/warning_msvc.hpp"
#include "azoth/base/pp/has_warning.hpp"
#include "azoth/base/pp/likely.hpp"
#include "azoth/base/pp/pack.hpp"
#include "azoth/base/pp/restrict.hpp"
#include "azoth/base/pp/unlikely.hpp"
#include "azoth/core/debug/__assert/utilities.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/platform/command_line.hpp"
#include "azoth/core/platform/executable_path.hpp"
#include "azoth/core/platform/read_file.hpp"
#include "azoth/core/platform/rename_file.hpp"
#include "azoth/core/platform/resource_path.hpp"
#include "azoth/core/platform/user_state_dir.hpp"
#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/bytes.hpp"
#include "azoth/core/stl/vector.hpp"

#include <gtest/gtest.h>

#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#if AZOTH_OS_WINDOWS
	#include "azoth/core/platform/win32/windows.hpp"
#else
	#include <sys/stat.h>
	#include <unistd.h>

	#include <csignal>
#endif

AZO_ATTR_EXPORT int azoth_exported_increment(int value)
{
	return value + 1;
}

AZO_ATTR_IMPORT int azoth_imported_increment(int value);

namespace
{

	AZO_FORCE_INLINE constexpr int inline_increment(int value)
	{
		return value + 1;
	}

	AZO_ATTR_FLATTEN AZO_ATTR_HOT AZO_ATTR_ALIGN_FUNC(64) AZO_ATTR_NO_SANITIZE_UNDEFINED AZO_ATTR_NOINLINE int AlignedIncrement(int value)
	{
		return inline_increment(value);
	}

	AZO_ATTR_COLD const int & bound_reference(const int & value AZO_ATTR_LIFETIME_BOUND)
	{
		return value;
	}

	AZO_PRAGMA_PACK_VC(push, 1)

	struct AZO_ATTR_PACKED PackedFields
	{
		std::uint8_t marker;
		std::uint32_t count;
	};
	AZO_PRAGMA_PACK_VC(pop)

	struct EmptyAttribute
	{
	};

	struct attribute_storage
	{
		AZO_ATTR_NO_UNIQUE_ADDRESS EmptyAttribute empty;
		int count;
	};

	static_assert(inline_increment(8) == 9);

	AZO_DISABLE_CLANG_WARNING("-Wunused-variable")
	AZO_DISABLE_GCC_WARNING("-Wunused-variable")
	AZO_DISABLE_VC_WARNING(4101)

	AZO_ATTR_PURE AZO_ATTR_NO_SANITIZE_ADDRESS int RestrictedIncrement(const int * AZO_RESTRICT value)
	{
#if defined(__clang__) || defined(__GNUC__) || defined(_MSC_VER)
		int diagnosticVariable = 0;
#endif
		return *value + 1;
	}
	AZO_RESTORE_VC_WARNING()
	AZO_RESTORE_GCC_WARNING()
	AZO_RESTORE_CLANG_WARNING()

	AZO_ENABLE_CLANG_WARNING_AS_ERROR("-Wunused-variable")
	AZO_ENABLE_GCC_WARNING_AS_ERROR("-Wunused-variable")
	AZO_ENABLE_VC_WARNING_AS_ERROR(4101)
	constexpr auto LambdaIncrement = [] AZO_FORCE_INLINE_LAMBDA(int value)
	{
		return value + 1;
	};
	AZO_DISABLE_VC_WARNING_AS_ERROR()
	AZO_DISABLE_GCC_WARNING_AS_ERROR()
	AZO_DISABLE_CLANG_WARNING_AS_ERROR()

	static_assert(LambdaIncrement(8) == 9);

	TEST(BaseAttributes, OptionalFunctionAnnotationsPreserveValues)
	{
		const int value = 8;
		EXPECT_EQ(azoth_exported_increment(value), 9);
		EXPECT_EQ(RestrictedIncrement(&value), 9);
		EXPECT_EQ(LambdaIncrement(value), 9);
	}

	TEST(BaseAttributes, AssumptionsDoNotEvaluateConditions)
	{
		int evaluations = 0;
#if AZOTH_HAS_WARNING("-Wassume")
		AZO_DISABLE_CLANG_WARNING("-Wassume")
#endif
		AZO_ATTR_ASSUME(++evaluations == 1);
#if AZOTH_HAS_WARNING("-Wassume")
		AZO_RESTORE_CLANG_WARNING()
#endif
		EXPECT_EQ(evaluations, 0);
	}

	TEST(BaseAttributes, BranchHintsEvaluateOnce)
	{
		int evaluations = 0;
		EXPECT_TRUE(AZO_LIKELY(++evaluations == 1));
		EXPECT_FALSE(AZO_UNLIKELY(++evaluations < 2));
		EXPECT_EQ(evaluations, 2);
	}

	TEST(BaseAttributes, DeclarationAnnotationsPreserveValuesAndLayout)
	{
		AZO_ATTR_INDETERMINATE int count = 0;
		count							 = AlignedIncrement(8);
		EXPECT_EQ(bound_reference(count), 9);
#if defined(__clang__) || defined(__GNUC__) || defined(_MSC_VER)
		EXPECT_EQ(sizeof(PackedFields), sizeof(std::uint8_t) + sizeof(std::uint32_t));
#endif
#if __has_cpp_attribute(msvc::no_unique_address) || __has_cpp_attribute(no_unique_address)
		EXPECT_EQ(sizeof(attribute_storage), sizeof(int));
#endif
#if defined(__clang__) || defined(__GNUC__)
		EXPECT_EQ(std::bit_cast<std::uintptr_t>(&AlignedIncrement) % 64, 0u);
#endif
	}

	TEST(DebugSourceLocation, ReportsCallSite)
	{
		constexpr int expectedLine = __LINE__ + 1;
		constexpr auto location	   = azo::debug::source_location::current();
		EXPECT_EQ(location.line(), expectedLine);
		EXPECT_EQ(std::string_view(location.file_name()), std::string_view(__FILE__));
	}

	using azo::build_layout;
	using azo::current_build_layout;
	using azo::executable_path;
	using azo::find_resource;
	namespace fs = std::filesystem;

	// Unique markers keep parallel tests and stray files from matching each other's searches.
	std::string test_marker_name()
	{
		const testing::TestInfo * info = testing::UnitTest::GetInstance()->current_test_info();

		return std::string("azoth_platform_findresource_marker_9f4c_") + info->name() + ".tmp";
	}


	// Android counts as Linux here.
	constexpr int primary_os_family_count()
	{
		return (azo::platform::is_windows() ? 1 : 0) + (azo::platform::is_apple() ? 1 : 0) + (azo::platform::is_linux() ? 1 : 0) +
			   (azo::platform::is_free_bsd() ? 1 : 0);
	}

	static_assert(primary_os_family_count() == 1, "exactly one primary OS family must be selected");

	static_assert(!azo::platform::is_apple() || azo::platform::is_posix(), "Apple implies POSIX");
	static_assert(!azo::platform::is_linux() || azo::platform::is_posix(), "Linux implies POSIX");
	static_assert(!azo::platform::is_free_bsd() || azo::platform::is_posix(), "FreeBSD implies POSIX");
	static_assert(!azo::platform::is_windows() || !azo::platform::is_posix(), "Windows is not POSIX");

	static_assert(!azo::platform::is_mac() || azo::platform::is_apple(), "Mac implies Apple");

	static_assert(azo::platform::is_64bit(), "azoth only supports 64-bit targets");

	TEST(PlatformMacros, ExactlyOnePrimaryOsFamily)
	{
		EXPECT_EQ(primary_os_family_count(), 1);
	}

	TEST(PlatformMacros, UnixFamiliesImplyPosixAndWindowsDoesNot)
	{
		if (azo::platform::is_apple() || azo::platform::is_linux() || azo::platform::is_free_bsd())
		{
			EXPECT_TRUE(azo::platform::is_posix());
		}

		if (azo::platform::is_windows())
		{
			EXPECT_FALSE(azo::platform::is_posix());
		}
	}

	TEST(PlatformMacros, Always64Bit)
	{
		EXPECT_TRUE(azo::platform::is_64bit());
		EXPECT_EQ(sizeof(void *), 8u);
	}

	TEST(PlatformMacros, DebugMirrorMatchesBuildMode)
	{
#ifdef NDEBUG
		EXPECT_FALSE(azo::platform::is_debug_build());
#else
		EXPECT_TRUE(azo::platform::is_debug_build());
#endif
	}


	TEST(ExecutablePath, ReturnsExistingAbsolutePath)
	{
		const fs::path exe = executable_path();
		ASSERT_FALSE(exe.empty());
		EXPECT_TRUE(exe.is_absolute());
		std::error_code ec;
		EXPECT_TRUE(fs::exists(exe, ec)) << exe;
	}

	TEST(ExecutablePath, IsStableAcrossCalls)
	{
		EXPECT_EQ(executable_path(), executable_path());
	}


	// Removes markers even if an assertion ends the test early.
	struct scoped_marker
	{
		fs::path path;

		explicit scoped_marker(fs::path p) : path(std::move(p))
		{
			std::ofstream out(path);
			out << "marker";
		}

		~scoped_marker()
		{
			std::error_code ec;
			fs::remove(path, ec);
		}

		scoped_marker(const scoped_marker &)			 = delete;
		scoped_marker & operator=(const scoped_marker &) = delete;
		scoped_marker(scoped_marker &&)					 = delete;
		scoped_marker & operator=(scoped_marker &&)		 = delete;
	};

	TEST(FindResourceSearch, FindsMarkerInExecutableDirectory)
	{
		const std::string markerName = test_marker_name();
		const fs::path exeDir		 = executable_path().parent_path();
		scoped_marker marker(exeDir / markerName);

		const fs::path found = find_resource(markerName);
		EXPECT_EQ(found, exeDir / markerName);
	}

	TEST(FindResourceSearch, WalksUpToAncestorDirectory)
	{
		const std::string markerName = test_marker_name();
		// One directory above the executable and within the default depth.
		const fs::path ancestor = executable_path().parent_path().parent_path();
		scoped_marker marker(ancestor / markerName);

		const fs::path found = find_resource(markerName);
		if (current_build_layout() == build_layout::ePackaged)
		{
			EXPECT_TRUE(found.empty()) << "a packaged build looks beside the executable only";
			return;
		}

		EXPECT_EQ(found, ancestor / markerName);
	}

	TEST(FindResourceSearch, MissingResourceReturnsEmptyPath)
	{
		const fs::path found = find_resource("azoth_no_such_resource_zzz_00000.absent");
		EXPECT_TRUE(found.empty());
	}

	// Depth 0 checks only the executable directory. Depth 1 adds its parent.
	TEST(FindResourceSearch, MaxDepthBoundsTheUpwardWalk)
	{
		const std::string markerName = test_marker_name();
		const fs::path ancestor		 = executable_path().parent_path().parent_path();
		scoped_marker marker(ancestor / markerName);

		EXPECT_TRUE(find_resource(markerName, 0).empty());
		if (current_build_layout() == build_layout::ePackaged)
		{
			EXPECT_TRUE(find_resource(markerName, 1).empty()) << "a packaged build ignores the depth";
			return;
		}

		EXPECT_EQ(find_resource(markerName, 1), ancestor / markerName);
	}

	TEST(FindResourceSearch, NegativeDepthStillProbesExecutableDirectory)
	{
		const std::string markerName = test_marker_name();
		const fs::path exeDir		 = executable_path().parent_path();
		scoped_marker marker(exeDir / markerName);

		EXPECT_EQ(find_resource(markerName, -1), exeDir / markerName);
	}

	TEST(FindResourceSearch, EmptyRelativeReturnsEmpty)
	{
		const fs::path found = find_resource("");
		EXPECT_TRUE(found.empty());
		EXPECT_TRUE(azo::find_resources("").empty());
	}

	TEST(FindResourceSearch, RootedPathIsNotSearched)
	{
		const fs::path outside = fs::temp_directory_path() / test_marker_name();
		scoped_marker marker(outside);
		ASSERT_TRUE(outside.has_root_path());

		EXPECT_TRUE(find_resource(outside).empty());
		EXPECT_TRUE(azo::find_resources(outside).empty());
		EXPECT_TRUE(azo::asset_path(outside).empty());
	}

	struct scoped_directory
	{
		fs::path path;

		explicit scoped_directory(fs::path p) : path(std::move(p))
		{
			fs::create_directories(path);
		}

		~scoped_directory()
		{
			std::error_code ec;
			fs::remove_all(path, ec);
		}

		scoped_directory(const scoped_directory &)			   = delete;
		scoped_directory & operator=(const scoped_directory &) = delete;
		scoped_directory(scoped_directory &&)				   = delete;
		scoped_directory & operator=(scoped_directory &&)	   = delete;
	};

	// A partial assets folder sits nearer the executable than the real one.
	TEST(FindResources, CoversEveryFolderAPerFileLookupCanLandIn)
	{
		const std::string folderName = test_marker_name();
		const fs::path exeDir		 = executable_path().parent_path();
		const scoped_directory staged(exeDir / folderName);
		const scoped_directory real(exeDir.parent_path() / folderName);
		const scoped_marker stagedOnly(staged.path / "staged.txt");
		const scoped_marker realOnly(real.path / "real.txt");

		const azo::vector<fs::path> folders = azo::find_resources(folderName);
		if (current_build_layout() == build_layout::ePackaged)
		{
			EXPECT_EQ(folders, azo::vector<fs::path>{ staged.path }) << "a packaged build lists the folder beside the executable only";
			EXPECT_TRUE(find_resource(fs::path(folderName) / "real.txt").empty());
			return;
		}

		ASSERT_EQ(folders.size(), 2U);
		EXPECT_EQ(azo::at(folders, 0), staged.path);
		EXPECT_EQ(azo::at(folders, 1), real.path);
		EXPECT_EQ(find_resource(folderName), azo::at(folders, 0)) << "find_resource is the nearest of find_resources";

		const fs::path perFile = find_resource(fs::path(folderName) / "real.txt");
		EXPECT_EQ(perFile, real.path / "real.txt");
		EXPECT_EQ(perFile.parent_path(), azo::at(folders, 1)) << "a per-file lookup that skips the staged folder must land in a listed folder";

		EXPECT_EQ(azo::find_resources(folderName, 0), azo::vector<fs::path>{ staged.path });
		EXPECT_EQ(azo::find_resources(folderName, -1), azo::vector<fs::path>{ staged.path });
	}

	std::string read_file(const fs::path & path)
	{
		std::ifstream in(path, std::ios::binary);

		return { std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>() };
	}

	TEST(RenameFile, ReplaceOverwritesTheDestination)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::ofstream(dir.path / "from") << "new";
		std::ofstream(dir.path / "to") << "old";
		EXPECT_FALSE(azo::rename_file(dir.path / "from", dir.path / "to", azo::rename_mode::eReplace));
		EXPECT_EQ(read_file(dir.path / "to"), "new");
		EXPECT_FALSE(fs::exists(dir.path / "from"));
	}

	TEST(RenameFile, NoReplaceMovesToAMissingDestination)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::ofstream(dir.path / "from") << "new";
		EXPECT_FALSE(azo::rename_file(dir.path / "from", dir.path / "to", azo::rename_mode::eNoReplace));
		EXPECT_EQ(read_file(dir.path / "to"), "new");
		EXPECT_FALSE(fs::exists(dir.path / "from"));
	}

	TEST(RenameFile, NoReplaceRefusesAnExistingDestinationAndLeavesBothFiles)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::ofstream(dir.path / "from") << "new";
		std::ofstream(dir.path / "to") << "old";
		const std::error_code error = azo::rename_file(dir.path / "from", dir.path / "to", azo::rename_mode::eNoReplace);
		EXPECT_EQ(error, std::errc::file_exists) << error.message();
		EXPECT_EQ(read_file(dir.path / "from"), "new");
		EXPECT_EQ(read_file(dir.path / "to"), "old");
	}

	TEST(RenameFile, MissingSourceReportsNoSuchFile)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		for (const auto mode : { azo::rename_mode::eReplace, azo::rename_mode::eNoReplace })
		{
			const std::error_code error = azo::rename_file(dir.path / "from", dir.path / "to", mode);
			EXPECT_EQ(error, std::errc::no_such_file_or_directory) << error.message();
			EXPECT_FALSE(fs::exists(dir.path / "to"));
		}
	}

	using azo::detail_platform::rename_route;

	constexpr azo::array FallbackRoutes{ rename_route::eFallback, rename_route::eLastResort };

	TEST(RenameFile, EveryFallbackRouteMovesToAMissingDestinationWithoutReplacing)
	{
		for (const rename_route route : FallbackRoutes)
		{
			const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
			std::ofstream(dir.path / "from") << "new";
			const std::error_code error = azo::detail_platform::rename_file_from(
				route, dir.path / "from", dir.path / "to", azo::rename_mode::eNoReplace, azo::rename_durability::eCached);
			EXPECT_FALSE(error) << error.message();
			EXPECT_EQ(read_file(dir.path / "to"), "new");
			EXPECT_FALSE(fs::exists(dir.path / "from"));
		}
	}

	TEST(RenameFile, EveryFallbackRouteRefusesAnExistingDestinationAndLeavesBothFiles)
	{
		for (const rename_route route : FallbackRoutes)
		{
			const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
			std::ofstream(dir.path / "from") << "new";
			std::ofstream(dir.path / "to") << "old";
			const std::error_code error = azo::detail_platform::rename_file_from(
				route, dir.path / "from", dir.path / "to", azo::rename_mode::eNoReplace, azo::rename_durability::eCached);
			EXPECT_EQ(error, std::errc::file_exists) << error.message();
			EXPECT_EQ(read_file(dir.path / "from"), "new");
			EXPECT_EQ(read_file(dir.path / "to"), "old");
		}
	}

	TEST(RenameFile, EveryFallbackRouteReportsAMissingSourceAndLeavesNoDestination)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		for (const rename_route route : FallbackRoutes)
		{
			for (const auto mode : { azo::rename_mode::eReplace, azo::rename_mode::eNoReplace })
			{
				const std::error_code error =
					azo::detail_platform::rename_file_from(route, dir.path / "from", dir.path / "to", mode, azo::rename_durability::eCached);
				EXPECT_EQ(error, std::errc::no_such_file_or_directory) << error.message();
				EXPECT_FALSE(fs::exists(dir.path / "to"));
			}
		}
	}

	TEST(RenameFile, EveryRouteReplacesAReadOnlyDestination)
	{
		for (const rename_route route : { rename_route::eNative, rename_route::eFallback })
		{
			const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
			std::ofstream(dir.path / "from") << "new";
			std::ofstream(dir.path / "to") << "old";
			fs::permissions(dir.path / "to", fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write, fs::perm_options::remove);
			const std::error_code error = azo::detail_platform::rename_file_from(
				route, dir.path / "from", dir.path / "to", azo::rename_mode::eReplace, azo::rename_durability::eCached);
			EXPECT_FALSE(error) << error.message();
			EXPECT_EQ(read_file(dir.path / "to"), "new");
			EXPECT_FALSE(fs::exists(dir.path / "from"));
		}
	}

	TEST(RenameFile, ADurableRenameMovesTheFileInBothModes)
	{
		for (const auto mode : { azo::rename_mode::eReplace, azo::rename_mode::eNoReplace })
		{
			const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
			std::ofstream(dir.path / "from") << "new";
			const std::error_code error = azo::rename_file(dir.path / "from", dir.path / "to", mode, azo::rename_durability::eDurable);
			EXPECT_FALSE(error) << error.message();
			EXPECT_EQ(read_file(dir.path / "to"), "new");
			EXPECT_FALSE(fs::exists(dir.path / "from"));
		}
	}

#if !AZOTH_OS_WINDOWS
	TEST(RenameFile, ALinkWhoseSourceCannotBeRemovedIsTakenBack)
	{
		if (::geteuid() == 0)
		{
			GTEST_SKIP() << "root removes a file from a read only directory";
		}

		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		fs::create_directories(dir.path / "locked");
		std::ofstream(dir.path / "locked" / "from") << "new";
		std::error_code unlinkable;
		fs::create_hard_link(dir.path / "locked" / "from", dir.path / "probe", unlinkable);
		if (unlinkable)
		{
			GTEST_SKIP() << "this file system has no hard links: " << unlinkable.message();
		}

		fs::remove(dir.path / "probe");
		fs::permissions(dir.path / "locked", fs::perms::owner_read | fs::perms::owner_exec);
		const std::error_code error = azo::detail_platform::rename_file_from(
			rename_route::eFallback, dir.path / "locked" / "from", dir.path / "to", azo::rename_mode::eNoReplace, azo::rename_durability::eCached);
		fs::permissions(dir.path / "locked", fs::perms::owner_all);
		EXPECT_EQ(error, std::errc::permission_denied) << error.message();
		EXPECT_FALSE(fs::exists(dir.path / "to"));
		EXPECT_EQ(read_file(dir.path / "locked" / "from"), "new");
	}
#endif

	TEST(RenameFile, ReplaceUnderAStreamThatNeverClosesLeavesTheReaderItsOldBytes)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::ofstream(dir.path / "from") << "new";
		std::ofstream(dir.path / "to") << "old";
		std::ifstream reader(dir.path / "to", std::ios::binary);
		ASSERT_TRUE(reader.is_open());
		const auto started			= std::chrono::steady_clock::now();
		const std::error_code error = azo::rename_file(dir.path / "from", dir.path / "to", azo::rename_mode::eReplace);
		const auto waited			= std::chrono::steady_clock::now() - started;
		const std::string held{ std::istreambuf_iterator<char>(reader), std::istreambuf_iterator<char>() };
		reader.close();
#if AZOTH_OS_WINDOWS
		// An open handle without FILE_SHARE_DELETE blocks renaming over the destination.
		// https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew#parameters
		RecordProperty("held_open_error", error.value());
		EXPECT_TRUE(error.value() == ERROR_SHARING_VIOLATION || error.value() == ERROR_ACCESS_DENIED) << error.value() << " " << error.message();
		EXPECT_GE(waited, std::chrono::milliseconds(250));
		EXPECT_LT(waited, std::chrono::seconds(5));
		EXPECT_EQ(read_file(dir.path / "to"), "old");
		EXPECT_EQ(read_file(dir.path / "from"), "new");
#else
		EXPECT_FALSE(error) << error.message();
		EXPECT_LT(waited, std::chrono::milliseconds(500));
		EXPECT_EQ(read_file(dir.path / "to"), "new");
#endif
		EXPECT_EQ(held, "old");
	}

	TEST(RenameFile, ReplaceWaitsOutAStreamThatCloses)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::ofstream(dir.path / "from") << "new";
		std::ofstream(dir.path / "to") << "old";
		std::ifstream reader(dir.path / "to", std::ios::binary);
		ASSERT_TRUE(reader.is_open());
		std::thread closer([&reader]
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(60));
			reader.close();
		});
		const std::error_code error = azo::rename_file(dir.path / "from", dir.path / "to", azo::rename_mode::eReplace);
		closer.join();
		EXPECT_FALSE(error) << error.message();
		EXPECT_EQ(read_file(dir.path / "to"), "new");
		EXPECT_FALSE(fs::exists(dir.path / "from"));
	}

#if AZOTH_OS_WINDOWS
	TEST(RenameFile, ReplaceSucceedsWhileADeleteSharingHandleReadsTheDestination)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::ofstream(dir.path / "from") << "new";
		std::ofstream(dir.path / "to") << "old";
		const HANDLE reader = ::CreateFileW((dir.path / "to").c_str(),
			GENERIC_READ,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			nullptr,
			OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL,
			nullptr);
		ASSERT_NE(reader, INVALID_HANDLE_VALUE);
		const std::error_code error = azo::rename_file(dir.path / "from", dir.path / "to", azo::rename_mode::eReplace);
		azo::array<char, 8> held{};
		DWORD length	   = 0;
		const bool readOld = ::ReadFile(reader, held.data(), static_cast<DWORD>(held.size()), &length, nullptr) != 0;
		::CloseHandle(reader);
		EXPECT_FALSE(error) << error.message();
		EXPECT_EQ(read_file(dir.path / "to"), "new");
		EXPECT_TRUE(readOld);
		EXPECT_EQ(std::string_view(held.data(), length), "old");
	}
#endif

	TEST(ReadFile, ReadsTheWholeFileAsTextAndAsBytes)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		const std::string written = std::string(70000, 'a') + "\r\nend\n";
		std::ofstream(dir.path / "file", std::ios::binary) << written;

		std::string text = "stale";
		const std::error_code textError = azo::read_file(dir.path / "file", text);
		EXPECT_FALSE(textError) << textError.message();
		EXPECT_EQ(text, written);

		azo::vector<std::byte> bytes(3);
		const std::error_code bytesError = azo::read_file(dir.path / "file", bytes);
		EXPECT_FALSE(bytesError) << bytesError.message();
		ASSERT_EQ(bytes.size(), written.size());
		EXPECT_EQ(std::string_view(azo::as_chars(bytes).data(), bytes.size()), written);
	}

	TEST(ReadFile, ReadsBytesIntoAnAzothVectorAndClearsItOnFailure)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		const std::string written("A\0Z", 3);
		std::ofstream(dir.path / "file", std::ios::binary).write(written.data(), static_cast<std::streamsize>(written.size()));
		azo::vector<std::byte> bytes(5);
		const std::error_code read = azo::read_file(dir.path / "file", bytes);
		EXPECT_FALSE(read) << read.message();
		const std::string text = static_cast<std::string>(bytes);
		EXPECT_EQ(text, written);
		const std::error_code limited = azo::read_file(dir.path / "file", bytes, written.size() - 1);
		EXPECT_EQ(limited, std::errc::file_too_large) << limited.message();
		EXPECT_TRUE(bytes.empty());
		bytes.resize(5);
		const std::error_code missing = azo::read_file(dir.path / "absent", bytes);
		EXPECT_EQ(missing, std::errc::no_such_file_or_directory) << missing.message();
		EXPECT_TRUE(bytes.empty());
	}

	TEST(ReadFile, AnEmptyFileReadsEmpty)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::ofstream(dir.path / "file");
		std::string text = "stale";
		const std::error_code error = azo::read_file(dir.path / "file", text);
		EXPECT_FALSE(error) << error.message();
		EXPECT_TRUE(text.empty());
	}

	TEST(ReadFile, AMissingFileReportsNoSuchFileAndEmptiesTheBuffer)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::string text = "stale";
		const std::error_code error = azo::read_file(dir.path / "absent", text);
		EXPECT_EQ(error, std::errc::no_such_file_or_directory) << error.message();
		EXPECT_TRUE(text.empty());
	}

	TEST(ReadFile, AFileAtTheLimitIsReadAndOnePastItIsRefused)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::ofstream(dir.path / "file", std::ios::binary) << "12345678";
		std::string text;
		const std::error_code fits = azo::read_file(dir.path / "file", text, 8);
		EXPECT_FALSE(fits) << fits.message();
		EXPECT_EQ(text, "12345678");

		const std::error_code tooLarge = azo::read_file(dir.path / "file", text, 7);
		EXPECT_EQ(tooLarge, std::errc::file_too_large) << tooLarge.message();
		EXPECT_TRUE(text.empty());
	}

#if AZOTH_OS_WINDOWS
	TEST(ReadFile, ReadsAFileThatAHandleWithDeleteAccessHolds)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		std::ofstream(dir.path / "file") << "held";
		const HANDLE renamer = ::CreateFileW(
			(dir.path / "file").c_str(), DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		ASSERT_NE(renamer, INVALID_HANDLE_VALUE);
		const bool streamOpens = std::ifstream(dir.path / "file", std::ios::binary).is_open();
		std::string text;
		const std::error_code error = azo::read_file(dir.path / "file", text);
		::CloseHandle(renamer);
		EXPECT_FALSE(streamOpens) << "a plain stream shares no delete so this handle refuses it";
		EXPECT_FALSE(error) << error.message();
		EXPECT_EQ(text, "held");
	}
#else
	// A FIFO reports no size. The read grows until the writer closes.
	TEST(ReadFile, GrowsToTheEndOfAStreamThatReportsNoSize)
	{
		const scoped_directory dir(fs::temp_directory_path() / test_marker_name());
		const fs::path fifo = dir.path / "fifo";
		if (::mkfifo(fifo.c_str(), 0600) != 0)
		{
			GTEST_SKIP() << "this file system has no FIFOs";
		}

		// A refused read closes the FIFO under its writer.
		const auto previous = std::signal(SIGPIPE, SIG_IGN);
		const std::string written(20000, 'z');
		for (const std::size_t limit : { std::size_t{ SIZE_MAX }, written.size(), written.size() - 1 })
		{
			std::thread writer([&fifo, &written]
			{
				std::ofstream(fifo, std::ios::binary) << written;
			});
			std::string text;
			const std::error_code error = azo::read_file(fifo, text, limit);
			writer.join();

			if (limit < written.size())
			{
				EXPECT_EQ(error, std::errc::file_too_large) << error.message();
				EXPECT_TRUE(text.empty());
			}
			else
			{
				EXPECT_FALSE(error) << error.message();
				EXPECT_EQ(text, written);
			}
		}

		std::signal(SIGPIPE, previous);
	}
#endif

	// The documented C runtime rules. The program name takes no escapes.
	azo::vector<std::string> reference_split(std::string_view line)
	{
		azo::vector<std::string> argv;
		std::size_t i = 0;
		std::string program;
		bool quoted = false;
		for (; i < line.size(); ++i)
		{
			if (line[i] == '"')
			{
				quoted = !quoted;
				continue;
			}

			if (!quoted && (line[i] == ' ' || line[i] == '\t'))
			{
				break;
			}

			program += line[i];
		}

		argv.push_back(program);
		while (true)
		{
			while (i < line.size() && (line[i] == ' ' || line[i] == '\t'))
			{
				++i;
			}

			if (i == line.size())
			{
				return argv;
			}

			std::string arg;
			quoted = false;
			while (i < line.size())
			{
				const char c = line[i];
				if (c == '\\')
				{
					std::size_t backslashes = 0;
					while (i < line.size() && line[i] == '\\')
					{
						++backslashes;
						++i;
					}

					if (i < line.size() && line[i] == '"')
					{
						arg.append(backslashes / 2, '\\');
						if (backslashes % 2 == 1)
						{
							arg += '"';
							++i;
						}
					}
					else
					{
						arg.append(backslashes, '\\');
					}

					continue;
				}

				if (c == '"' && quoted && i + 1 < line.size() && line[i + 1] == '"')
				{
					arg += '"';
					i += 2;
					continue;
				}

				if (c == '"')
				{
					quoted = !quoted;
					++i;
					continue;
				}

				if (!quoted && (c == ' ' || c == '\t'))
				{
					break;
				}

				arg += c;
				++i;
			}

			argv.push_back(arg);
		}
	}

	TEST(WindowsCommandLine, TheReferenceSplitterMatchesTheDocumentedExamples)
	{
		using lines = azo::vector<std::string>;
		EXPECT_EQ(reference_split(R"(p "a b c" d e)"), (lines{ "p", "a b c", "d", "e" }));
		EXPECT_EQ(reference_split(R"(p "ab\"c" "\\" d)"), (lines{ "p", R"(ab"c)", R"(\)", "d" }));
		EXPECT_EQ(reference_split(R"(p a\\\b d"e f"g h)"), (lines{ "p", R"(a\\\b)", "de fg", "h" }));
		EXPECT_EQ(reference_split(R"(p a\\\"b c d)"), (lines{ "p", R"(a\"b)", "c", "d" }));
		EXPECT_EQ(reference_split(R"(p a\\\\"b c" d e)"), (lines{ "p", R"(a\\b c)", "d", "e" }));
		EXPECT_EQ(reference_split(R"(p a"b"" c d)"), (lines{ "p", R"(ab" c d)" }));
		EXPECT_EQ(reference_split(R"("C:\a b\p.exe" x)"), (lines{ R"(C:\a b\p.exe)", "x" }));
	}

	azo::vector<std::string> awkward_arguments()
	{
		return {
			R"(C:\Program Files\azoth\azoth-watchdog.exe)",
			"plain",
			"",
			"two words",
			"tab\there",
			"line\nbreak",
			R"(a"b)",
			R"(")",
			R"("")",
			R"("quoted")",
			R"(\)",
			R"(\\)",
			R"(trail\)",
			R"(trail\\)",
			R"(C:\with space\)",
			R"(C:\with space\\)",
			R"(a\"b)",
			R"(a\\"b)",
			R"(\")",
			R"(\\")",
			R"(a\b\\c)",
			"--channel",
			"caf\xC3\xA9 na\xC3\xAFve",
		};
	}

	// Every joined line and each argument alone after the program. One bad argument cannot shift the ones after it.
	azo::vector<azo::vector<std::string>> awkward_command_lines()
	{
		const azo::vector<std::string> argv = awkward_arguments();
		azo::vector<azo::vector<std::string>> cases{ argv };
		for (const std::string & arg : std::span(argv).subspan(1))
		{
			cases.push_back({ argv.front(), arg });
		}

		return cases;
	}

	// Each byte becomes one code unit. Both splitters pass non-ASCII units through unchanged.
	std::wstring widen_bytes(std::string_view bytes)
	{
		std::wstring wide;
		for (const char c : bytes)
		{
			wide.push_back(static_cast<wchar_t>(static_cast<unsigned char>(c)));
		}

		return wide;
	}

	TEST(WindowsCommandLine, AwkwardArgumentsRoundTrip)
	{
		for (const azo::vector<std::string> & argv : awkward_command_lines())
		{
			const std::string line = azo::windows_command_line(argv);
			EXPECT_EQ(reference_split(line), argv) << line;
		}
	}

	TEST(WindowsCommandLine, SplitMatchesTheReferenceOnEveryJoinedLine)
	{
		for (const azo::vector<std::string> & argv : awkward_command_lines())
		{
			const std::string line = azo::windows_command_line(argv);
			std::vector<std::wstring> expected;
			for (const std::string & arg : reference_split(line))
			{
				expected.push_back(widen_bytes(arg));
			}

			EXPECT_EQ(azo::split_windows_command_line(widen_bytes(line)), expected) << line;
		}
	}

	TEST(WindowsCommandLine, SplitFollowsTheDocumentedCRuntimeExamples)
	{
		using lines = std::vector<std::wstring>;
		EXPECT_EQ(azo::split_windows_command_line(LR"(p "a b c" d e)"), (lines{ L"p", L"a b c", L"d", L"e" }));
		EXPECT_EQ(azo::split_windows_command_line(LR"(p "ab\"c" "\\" d)"), (lines{ L"p", L"ab\"c", L"\\", L"d" }));
		EXPECT_EQ(azo::split_windows_command_line(LR"(p a\\\b d"e f"g h)"), (lines{ L"p", LR"(a\\\b)", L"de fg", L"h" }));
		EXPECT_EQ(azo::split_windows_command_line(LR"(p a\\\"b c d)"), (lines{ L"p", LR"(a\"b)", L"c", L"d" }));
		EXPECT_EQ(azo::split_windows_command_line(LR"(p a\\\\"b c" d e)"), (lines{ L"p", LR"(a\\b c)", L"d", L"e" }));
		EXPECT_EQ(azo::split_windows_command_line(LR"(p a"b"" c d)"), (lines{ L"p", L"ab\" c d" }));
		EXPECT_EQ(azo::split_windows_command_line(LR"("C:\a b\p.exe" "open)"), (lines{ LR"(C:\a b\p.exe)", L"open" }));
		EXPECT_EQ(azo::split_windows_command_line(L"  x "), (lines{ L"", L"x" }));
		EXPECT_EQ(azo::split_windows_command_line(L""), (lines{ L"" }));
	}

	TEST(WindowsCommandLine, LeavesPlainArgumentsBareAndQuotesTheProgram)
	{
		const azo::vector<std::string> argv{ R"(C:\a b\p.exe)", R"(C:\dir\)", "--pid", "42", "a b", "" };
		EXPECT_EQ(azo::windows_command_line(argv), R"("C:\a b\p.exe" C:\dir\ --pid 42 "a b" "")");
	}

} // namespace
