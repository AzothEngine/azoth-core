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

#include "azoth/base/attr/flag_enum.hpp"
#include "azoth/base/config/platform.hpp"
#include "azoth/core/stl/enum_flags.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

namespace azo
{
	/**
	 * \brief Move-only memory mapping that unmaps on destruction. Errors go to std::error_code and nothing throws.
	 */
	class AZO_CORE_API mmap
	{
	public:
		/**
		 * \brief Page permissions. Writable executable memory needs eAllowWriteExec or the platform's JIT controls.
		 */
		enum class AZO_ATTR_FLAG_ENUM prot : std::uint8_t
		{
			eNone  = 0,
			eRead  = 1u << 0u,
			eWrite = 1u << 1u,
			eExec  = 1u << 2u,
		};

		/**
		 * \brief Mapping flags. Unsupported values fail creation.
		 */
		enum class AZO_ATTR_FLAG_ENUM flags : std::uint16_t
		{
			eNone	 = 0,
			eShared	 = 1u << 0u,
			ePrivate = 1u << 1u,

			eFixed = 1u << 2u,

			eAnonymous = 1u << 3u,

			eNoReserve = 1u << 4u, //!< Reserves no swap space where supported.

			ePopulate = 1u << 5u, //!< Populates pages up front where supported.

			eAllowWriteExec = 1u << 6u, //!< With both permissions requested, map drops execute and protect drops write.

			eFixedNoReplace = 1u << 7u, //!< Use with eFixed to avoid replacing an existing mapping.

			eSharedValidate = 1u << 8u, //!< Use with eShared to have the kernel validate the mapping flags.

			eSync = 1u << 9u, //!< Requests a synchronized file mapping where supported.

			eJit = 1u << 10u,
		};

		/**
		 * \brief Dirty-page flush modes. Async flush and invalidation vary by platform.
		 */
		enum class AZO_ATTR_FLAG_ENUM sync : std::uint8_t
		{
			eNone		= 0, //!< Flushes the view on Windows or calls msync with MS_SYNC on POSIX.
			eAsync		= 1u << 0u,
			eSync		= 1u << 1u,
			eInvalidate = 1u << 2u,
		};

		/**
		 * \brief OS usage hints. Success does not guarantee immediate paging or cache changes.
		 */
		enum class advice : std::uint8_t
		{
			eNormal,
			eRandom,
			eSequential,
			eWillNeed,
			eDontNeed,
			eFree,
			eDontFork,
			eDoFork,
			eDontDump,
			eDump,
			eRemove,
		};

		/**
		 * \brief POSIX file descriptor or Win32 HANDLE without platform headers.
		 */
		struct file_handle
		{
			enum class kind : std::uint8_t
			{
				eNone,
				ePosixFd,
				eWin32Handle,
			};

			file_handle::kind kind = file_handle::kind::eNone;
			std::uintptr_t value   = 0;

			[[nodiscard]] static constexpr file_handle none() AZO_NOEXCEPT
			{
				return {};
			}

			[[nodiscard]] constexpr bool valid() const AZO_NOEXCEPT
			{
				return kind != file_handle::kind::eNone;
			}
		};

		/**
		 * \brief Native overrides for what prot and flags cannot express. Disabled overrides use the portable options.
		 */
		struct native_map
		{
			bool overrideFlags = false;
			bool overrideProt  = false;

#if AZOTH_OS_WINDOWS
			std::uint32_t mappingProtect = 0;
			std::uint32_t viewAccess	 = 0;
#else
			int flags = 0;
			int prot  = 0;
#endif
		};

		struct native_protect
		{
			bool overrideProt = false;

#if AZOTH_OS_WINDOWS
			std::uint32_t protect = 0;
#else
			int prot = 0;
#endif
		};

		struct native_flush
		{
			bool overrideFlags = false;
			int flags		   = 0;
		};

		struct native_advice
		{
			int advice = 0;
		};

		struct map_options
		{
			void * addr			 = nullptr;
			std::size_t length	 = 0;
			mmap::prot prot		 = mmap::prot::eNone;
			mmap::prot maxProt	 = mmap::prot::eNone;
			mmap::flags flags	 = mmap::flags::eNone;
			file_handle file	 = file_handle::none();
			std::uint64_t offset = 0;
			native_map native{};
		};

		mmap() AZO_NOEXCEPT = default;

		~mmap() AZO_NOEXCEPT;

		mmap(mmap const &)			   = delete;
		mmap & operator=(mmap const &) = delete;

		mmap(mmap && other) AZO_NOEXCEPT;
		mmap & operator=(mmap && other) AZO_NOEXCEPT;

		[[nodiscard]] bool valid() const AZO_NOEXCEPT;
		[[nodiscard]] void * data() AZO_NOEXCEPT;
		[[nodiscard]] void const * data() const AZO_NOEXCEPT;
		[[nodiscard]] std::size_t size() const AZO_NOEXCEPT;

		/**
		 * \brief Borrowed Windows file-mapping handle, or zero.
		 */
		[[nodiscard]] std::uintptr_t native_handle_a() const AZO_NOEXCEPT;

		/**
		 * \brief Borrowed file handle or descriptor used for flushing, or zero if none is held.
		 */
		[[nodiscard]] std::uintptr_t native_handle_b() const AZO_NOEXCEPT;

		void reset() AZO_NOEXCEPT;

		[[nodiscard]] bool protect(mmap::prot prot, std::error_code & ec) AZO_NOEXCEPT;

		[[nodiscard]] bool protect_ex(mmap::prot prot, native_protect native, std::error_code & ec) AZO_NOEXCEPT;

		[[nodiscard]] bool flush(std::error_code & ec) AZO_NOEXCEPT;

		/**
		 * \brief Flushes a byte range relative to data().
		 */
		[[nodiscard]] bool flush_range(std::size_t offset, std::size_t length, mmap::sync sync, std::error_code & ec) AZO_NOEXCEPT;

		[[nodiscard]] bool flush_range_ex(std::size_t offset, std::size_t length, mmap::sync sync, native_flush native, std::error_code & ec) AZO_NOEXCEPT;

		[[nodiscard]] bool advise(mmap::advice advice, std::error_code & ec) AZO_NOEXCEPT;

		[[nodiscard]] bool advise_native(native_advice native, std::error_code & ec) const AZO_NOEXCEPT;

		/**
		 * \brief Locks pages in memory. May fail from OS limits or privileges or lack of support.
		 */
		[[nodiscard]] bool lock(std::error_code & ec) AZO_NOEXCEPT;

		[[nodiscard]] bool unlock(std::error_code & ec) AZO_NOEXCEPT;

		/**
		 * \brief Resizes where remapping is supported. With mayMove the base may move and invalidate cached pointers.
		 */
		[[nodiscard]] bool remap(std::size_t newSize, bool mayMove, std::error_code & ec) AZO_NOEXCEPT;

		/**
		 * \brief Unmaps a page-aligned range. POSIX allows a prefix or suffix and Windows only the whole view.
		 */
		[[nodiscard]] bool unmap_range(std::size_t offset, std::size_t length, std::error_code & ec) AZO_NOEXCEPT;

		/**
		 * \brief Sets this thread's JIT write protection on Apple platforms. Unsupported elsewhere.
		 */
		[[nodiscard]] bool jit_write_protect(bool enabled, std::error_code & ec) AZO_NOEXCEPT;

		[[nodiscard]] static std::size_t page_size() AZO_NOEXCEPT;

		/**
		 * \brief Required offset alignment. May exceed page_size.
		 */
		[[nodiscard]] static std::size_t allocation_granularity() AZO_NOEXCEPT;

		/**
		 * \brief Maps a file or handle. Length and offset must meet platform alignment rules.
		 */
		[[nodiscard]] static std::optional<mmap> map(
			void * addr, std::size_t length, mmap::prot prot, mmap::flags flags, file_handle file, std::uint64_t offset, std::error_code & ec) AZO_NOEXCEPT;

		[[nodiscard]] static std::optional<mmap> map_ex(map_options const & opt, std::error_code & ec) AZO_NOEXCEPT;

		/**
		 * \brief Maps memory with no file. Fails with invalid_argument unless flags has exactly one of ePrivate and eShared.
		 */
		[[nodiscard]] static std::optional<mmap> map_anonymous(
			void * addr, std::size_t length, mmap::prot prot, mmap::flags flags, std::error_code & ec) AZO_NOEXCEPT;

		/**
		 * \brief Maps a file by UTF-8 name. Closes the file object it opened before returning.
		 */
		[[nodiscard]] static std::optional<mmap> map_file_path(void * addr, std::string_view pathUtf8, std::size_t length, mmap::prot prot, mmap::flags flags,
			std::uint64_t offset, std::error_code & ec) AZO_NOEXCEPT;

		[[nodiscard]] static constexpr bool prot_has(mmap::prot v, mmap::prot f) AZO_NOEXCEPT
		{
			using u = std::underlying_type_t<mmap::prot>;

			return (std::to_underlying(v) & std::to_underlying(f)) != 0;
		}

		[[nodiscard]] static constexpr bool flags_has(mmap::flags v, mmap::flags f) AZO_NOEXCEPT
		{
			using u = std::underlying_type_t<mmap::flags>;

			return (std::to_underlying(v) & std::to_underlying(f)) != 0;
		}

		[[nodiscard]] static constexpr bool sync_has(mmap::sync v, mmap::sync f) AZO_NOEXCEPT
		{
			using u = std::underlying_type_t<mmap::sync>;

			return (std::to_underlying(v) & std::to_underlying(f)) != 0;
		}

	private:
		void * m_addr		= nullptr;
		std::size_t m_size	= 0;
		mmap::flags m_flags = mmap::flags::eNone;

		std::uintptr_t m_handleA = 0;
		std::uintptr_t m_handleB = 0;
	};

	template <typename E>
	concept mmap_bitmask_enum = std::is_enum_v<E> && (std::same_as<E, mmap::prot> || std::same_as<E, mmap::flags> || std::same_as<E, mmap::sync>);

	AZO_ENABLE_ENUM_BITWISE(mmap::prot)
	AZO_ENABLE_ENUM_BITWISE(mmap::flags)
	AZO_ENABLE_ENUM_BITWISE(mmap::sync)

	template <mmap_bitmask_enum E>
	[[nodiscard]] constexpr bool has(E v, E f) AZO_NOEXCEPT
	{
		using u = std::underlying_type_t<E>;

		return (static_cast<u>(v) & static_cast<u>(f)) != 0;
	}
} // namespace azo
