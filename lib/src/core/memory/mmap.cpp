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

#include "azoth/core/memory/mmap.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/scope_exit.hpp"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <optional>
#include <span>
#include <string_view>
#include <system_error>
#include <type_traits>

#if AZOTH_OS_WINDOWS

	#include "azoth/core/platform/win32/windows.hpp"

#else

	#include <fcntl.h>
	#include <sys/mman.h>
	#include <sys/stat.h>
	#include <unistd.h>

	#ifdef __linux__
		#include <linux/mman.h>
	#endif

	#ifdef __APPLE__
		#include <pthread.h>
	#endif

	#if !defined(MAP_ANONYMOUS) && defined(MAP_ANON)
		#define MAP_ANONYMOUS MAP_ANON
	#endif

#endif

namespace
{
	using mm = azo::mmap;

	template <typename E>
	constexpr bool has(E v, E f) AZO_NOEXCEPT
	{
		using u = std::underlying_type_t<E>;

		return (static_cast<u>(v) & static_cast<u>(f)) != 0;
	}

	struct map_result
	{
		void * addr			   = nullptr;
		std::size_t size	   = 0;
		mm::flags flags		   = mm::flags::eNone;
		std::uintptr_t handleA = 0;
		std::uintptr_t handleB = 0;
	};

	[[maybe_unused]] constexpr const char * MappingPoolName = "Virtual memory";
	[[maybe_unused]] constexpr const char * MappedPlotName	= "Virtual memory mapped";

	std::atomic<std::int64_t> g_MappedBytes{ 0 };

	void configure_mapped_plot() AZO_NOEXCEPT
	{
		[[maybe_unused]] static const bool s_Configured = []
		{
			AZO_PROFILE_PLOT_CONFIG(MappedPlotName, AZO_PROFILE_PLOT_FORMAT_MEMORY, true, true, 0x4C8CE0u);

			return true;
		}();
	}

	// A fixed mapping can replace a live one. Tracy rejects a second allocation of a live address.
	bool traces_mapping(mm::flags flags) AZO_NOEXCEPT
	{
		return !has(flags, mm::flags::eFixed) || has(flags, mm::flags::eFixedNoReplace);
	}

	void trace_map([[maybe_unused]] void const * addr, std::size_t size, mm::flags flags) AZO_NOEXCEPT
	{
		if (!traces_mapping(flags))
		{
			return;
		}

		auto const bytes						   = static_cast<std::int64_t>(size);
		[[maybe_unused]] std::int64_t const mapped = g_MappedBytes.fetch_add(bytes, std::memory_order_relaxed) + bytes;
		AZO_PROFILE_ALLOC_S(addr, size, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, MappingPoolName);
		configure_mapped_plot();
		AZO_PROFILE_PLOT(MappedPlotName, mapped);
	}

	void trace_unmap([[maybe_unused]] void const * addr, std::size_t size, mm::flags flags) AZO_NOEXCEPT
	{
		if (!traces_mapping(flags))
		{
			return;
		}

		auto const bytes						   = static_cast<std::int64_t>(size);
		[[maybe_unused]] std::int64_t const mapped = g_MappedBytes.fetch_sub(bytes, std::memory_order_relaxed) - bytes;
		AZO_PROFILE_FREE_S(addr, AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH, MappingPoolName);
		configure_mapped_plot();
		AZO_PROFILE_PLOT(MappedPlotName, mapped);
	}

	bool add_overflow_u64(std::uint64_t a, std::uint64_t b, std::uint64_t & out) AZO_NOEXCEPT
	{
		out = a + b;

		return out < a;
	}

	bool add_overflow_sz(std::size_t a, std::size_t b, std::size_t & out) AZO_NOEXCEPT
	{
		out = a + b;

		return out < a;
	}

	bool addr_aligned_to(void const * p, std::size_t align) AZO_NOEXCEPT
	{
		return (std::bit_cast<std::uintptr_t>(p) % align) == 0;
	}

	bool contains_nul(std::string_view s) AZO_NOEXCEPT
	{
		return std::ranges::any_of(s,
			[](const char c)
			{
				return c == '\0';
			});
	}

	constexpr mm::prot prot_clear(mm::prot v, mm::prot f) AZO_NOEXCEPT
	{
		return v & ~f;
	}

	constexpr bool prot_wx(mm::prot prot) AZO_NOEXCEPT
	{
		return has(prot, mm::prot::eWrite) && has(prot, mm::prot::eExec);
	}

	mm::prot prot_for_map(mm::prot prot, mm::flags flags) AZO_NOEXCEPT
	{
		if (prot_wx(prot) && has(flags, mm::flags::eAllowWriteExec))
		{
			return prot_clear(prot, mm::prot::eExec);
		}

		return prot;
	}

	mm::prot prot_for_protect(mm::prot prot, mm::flags flags) AZO_NOEXCEPT
	{
		if (prot_wx(prot) && has(flags, mm::flags::eAllowWriteExec))
		{
			return prot_clear(prot, mm::prot::eWrite);
		}

		return prot;
	}

	bool validate_no_wx(mm::prot prot, mm::flags flags, std::error_code & ec) AZO_NOEXCEPT
	{
		if (prot_wx(prot) && !has(flags, mm::flags::eAllowWriteExec))
		{
			ec = std::make_error_code(std::errc::operation_not_permitted);
			return false;
		}

		return true;
	}

	void * byte_offset_ptr(void * base, std::size_t totalBytes, std::size_t offsetBytes) AZO_NOEXCEPT
	{
		const auto bytes = std::span{ static_cast<std::byte *>(base), totalBytes };

		return bytes.subspan(offsetBytes).data();
	}

	bool range_valid(std::size_t total, std::size_t offset, std::size_t length, std::error_code & ec) AZO_NOEXCEPT
	{
		if (length == 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

		if (std::size_t end = 0; add_overflow_sz(offset, length, end) || end > total)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

		return true;
	}

#if AZOTH_OS_WINDOWS

	std::error_code win_ec(DWORD e) AZO_NOEXCEPT
	{
		return { static_cast<int>(e), std::system_category() };
	}

	void close_native_handles(std::uintptr_t handleA, std::uintptr_t handleB) AZO_NOEXCEPT
	{
		if (handleA != 0)
		{
			CloseHandle(reinterpret_cast<HANDLE>(handleA));
		}

		if (handleB != 0)
		{
			CloseHandle(reinterpret_cast<HANDLE>(handleB));
		}
	}

	std::size_t win_page_size() AZO_NOEXCEPT
	{
		SYSTEM_INFO info{};
		GetSystemInfo(&info);

		return static_cast<std::size_t>(info.dwPageSize);
	}

	std::size_t win_granularity() AZO_NOEXCEPT
	{
		SYSTEM_INFO info{};
		GetSystemInfo(&info);

		return static_cast<std::size_t>(info.dwAllocationGranularity);
	}

	DWORD win_protect_for_virtualprotect(mm::prot prot) AZO_NOEXCEPT
	{
		bool const r = has(prot, mm::prot::eRead);
		bool const w = has(prot, mm::prot::eWrite);
		bool const x = has(prot, mm::prot::eExec);

		if (x)
		{
			if (r && w)
			{
				return PAGE_EXECUTE_READWRITE;
			}

			if (r)
			{
				return PAGE_EXECUTE_READ;
			}

			if (w)
			{
				return PAGE_EXECUTE_READWRITE;
			}

			return PAGE_EXECUTE;
		}

		if (r && w)
		{
			return PAGE_READWRITE;
		}

		if (r)
		{
			return PAGE_READONLY;
		}

		if (w)
		{
			return PAGE_READWRITE;
		}

		return PAGE_NOACCESS;
	}

	DWORD win_protect_for_mapping(mm::prot prot, bool copyOnWrite) AZO_NOEXCEPT
	{
		bool const r = has(prot, mm::prot::eRead);
		bool const w = has(prot, mm::prot::eWrite);
		bool const x = has(prot, mm::prot::eExec);

		if (copyOnWrite)
		{
			if (x)
			{
				return (r || w) ? PAGE_EXECUTE_WRITECOPY : PAGE_EXECUTE;
			}

			return (r || w) ? PAGE_WRITECOPY : PAGE_NOACCESS;
		}

		return win_protect_for_virtualprotect(prot);
	}

	DWORD win_access_for_view(mm::prot viewProt, bool copyOnWrite, bool wantExec) AZO_NOEXCEPT
	{
		DWORD access = 0;

		bool const r = has(viewProt, mm::prot::eRead);
		bool const w = has(viewProt, mm::prot::eWrite);

		if (copyOnWrite)
		{
			if (r)
			{
				access |= FILE_MAP_READ;
			}

			if (w)
			{
				access |= FILE_MAP_COPY;
			}
		}
		else
		{
			if (r)
			{
				access |= FILE_MAP_READ;
			}

			if (w)
			{
				access |= FILE_MAP_WRITE;
			}
		}

		if (!r && !w)
		{
			access |= FILE_MAP_READ;
		}

		if (wantExec)
		{
			access |= FILE_MAP_EXECUTE;
		}

		return access;
	}

	HANDLE duplicate_handle(HANDLE h, std::error_code & ec) AZO_NOEXCEPT
	{
		ec.clear();

		HANDLE dup = nullptr;
		if (DuplicateHandle(GetCurrentProcess(), h, GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS) == 0)
		{
			ec = win_ec(GetLastError());
			return nullptr;
		}

		return dup;
	}

	wchar_t * utf8_to_wide_nothrow(std::string_view s, std::error_code & ec) AZO_NOEXCEPT
	{
		ec.clear();

		if (s.empty())
		{
			auto * buf = new (std::nothrow) wchar_t[1];
			if (buf == nullptr)
			{
				ec = std::make_error_code(std::errc::not_enough_memory);
				return nullptr;
			}

			std::span<wchar_t> out{ buf, 1 };
			out.front() = L'\0';
			return buf;
		}

		int const len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0);
		if (len <= 0)
		{
			ec = win_ec(GetLastError());
			return nullptr;
		}

		auto * buf = new (std::nothrow) wchar_t[static_cast<std::size_t>(len) + 1];
		if (buf == nullptr)
		{
			ec = std::make_error_code(std::errc::not_enough_memory);
			return nullptr;
		}

		int const wrote = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), buf, len);
		if (wrote != len)
		{
			ec = win_ec(GetLastError());
			delete[] buf;
			return nullptr;
		}

		std::span<wchar_t> out{ buf, static_cast<std::size_t>(len) + 1 };
		out.back() = L'\0';

		return buf;
	}

	std::optional<map_result> map_ex_windows(
		mm::map_options const & opt, mm::file_handle file, bool anon, bool shared, bool priv, std::error_code & ec) AZO_NOEXCEPT
	{
		std::size_t const gran = mm::allocation_granularity();

		if ((opt.offset % gran) != 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		if (has(opt.flags, mm::flags::eFixed) && (opt.addr == nullptr || !addr_aligned_to(opt.addr, gran)))
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		// Private file mappings are copy-on-write. Anonymous ones need PAGE_READWRITE because PAGE_WRITECOPY fails with INVALID_HANDLE_VALUE.
		bool const copyOnWrite = priv && !anon;

		HANDLE hFile = INVALID_HANDLE_VALUE;
		if (!anon)
		{
			if (!file.valid() || file.kind != mm::file_handle::kind::eWin32Handle)
			{
				ec = std::make_error_code(std::errc::bad_file_descriptor);
				return std::nullopt;
			}

			hFile = reinterpret_cast<HANDLE>(file.value);
			if (hFile == nullptr || hFile == INVALID_HANDLE_VALUE)
			{
				ec = std::make_error_code(std::errc::bad_file_descriptor);
				return std::nullopt;
			}
		}

		std::uint64_t end = 0;
		if (add_overflow_u64(opt.offset, static_cast<std::uint64_t>(opt.length), end))
		{
			ec = std::make_error_code(std::errc::value_too_large);
			return std::nullopt;
		}

		DWORD maxHi = 0;
		DWORD maxLo = 0;
		if (anon || (has(opt.maxProt, mm::prot::eWrite) && !copyOnWrite))
		{
			maxHi = static_cast<DWORD>((end >> 32u) & 0xFFFFFFFFu);
			maxLo = static_cast<DWORD>(end & 0xFFFFFFFFu);
		}

		DWORD protect = win_protect_for_mapping(opt.maxProt, copyOnWrite);
		if (protect == PAGE_NOACCESS)
		{
			protect = PAGE_READONLY;
		}

		if (opt.native.mappingProtect != 0)
		{
			DWORD const nat = static_cast<DWORD>(opt.native.mappingProtect);
			if (nat == PAGE_NOACCESS)
			{
				ec = std::make_error_code(std::errc::invalid_argument);
				return std::nullopt;
			}

			protect = nat;
		}

		HANDLE const hMap = CreateFileMappingW(hFile, nullptr, protect, maxHi, maxLo, nullptr);
		if (hMap == nullptr)
		{
			ec = win_ec(GetLastError());
			return std::nullopt;
		}

		auto closeMap = azo::make_scope_exit(
			[hMap] AZO_NOEXCEPT
			{
				CloseHandle(hMap);
			});

		mm::prot const viewProt = opt.maxProt;
		bool const wantExec		= has(viewProt, mm::prot::eExec);

		DWORD viewAccess = win_access_for_view(viewProt, copyOnWrite, wantExec);
		if (opt.native.viewAccess != 0)
		{
			viewAccess = static_cast<DWORD>(opt.native.viewAccess);
		}

		DWORD const offHi = static_cast<DWORD>((opt.offset >> 32u) & 0xFFFFFFFFu);
		DWORD const offLo = static_cast<DWORD>(opt.offset & 0xFFFFFFFFu);

		void * base = nullptr;
		if (has(opt.flags, mm::flags::eFixed))
		{
			base = MapViewOfFileEx(hMap, viewAccess, offHi, offLo, opt.length, opt.addr);
		}
		else
		{
			base = MapViewOfFile(hMap, viewAccess, offHi, offLo, opt.length);
		}

		if (base == nullptr)
		{
			ec = win_ec(GetLastError());
			return std::nullopt;
		}

		auto unmapView = azo::make_scope_exit(
			[base] AZO_NOEXCEPT
			{
				UnmapViewOfFile(base);
			});

		mm::prot const initialProt = prot_for_map(opt.prot, opt.flags);
		DWORD const initialWinProt = win_protect_for_virtualprotect(initialProt);

		DWORD oldProt = 0;
		if (VirtualProtect(base, opt.length, initialWinProt, &oldProt) == 0)
		{
			ec = win_ec(GetLastError());
			return std::nullopt;
		}

		map_result r{};
		r.addr	  = base;
		r.size	  = opt.length;
		r.flags	  = opt.flags;
		r.handleA = reinterpret_cast<std::uintptr_t>(hMap);

		bool const writableForFlush = !anon && shared && !copyOnWrite && has(opt.maxProt, mm::prot::eWrite);
		if (writableForFlush)
		{
			std::error_code dupEc;
			HANDLE const dup = duplicate_handle(hFile, dupEc);

			if (dupEc)
			{
				ec = dupEc;
				return std::nullopt;
			}

			r.handleB = reinterpret_cast<std::uintptr_t>(dup);
		}

		unmapView.release();
		closeMap.release();

		return r;
	}

#else

	std::error_code posix_ec(int e) AZO_NOEXCEPT
	{
		return { e, std::generic_category() };
	}

	void close_sync_descriptor(std::uintptr_t handleB) AZO_NOEXCEPT
	{
		if (handleB != 0)
		{
			// ReSharper disable once CppRedundantQualifier
			close(static_cast<int>(handleB));
		}
	}

	#ifdef __APPLE__
	// Fall back to fsync only when the descriptor does not support F_FULLFSYNC.
	bool sync_descriptor(std::uintptr_t handleB, std::error_code & ec) AZO_NOEXCEPT
	{
		int const fd = static_cast<int>(handleB);
		int full	 = 0;
		do
		{
			full = fcntl(fd, F_FULLFSYNC);
		} while (full == -1 && errno == EINTR);

		if (full != -1)
		{
			return true;
		}

		if (errno != ENOTSUP && errno != ENOTTY && errno != EINVAL)
		{
			ec = posix_ec(errno);
			return false;
		}

		int synced = 0;
		do
		{
			synced = fsync(fd);
		} while (synced != 0 && errno == EINTR);

		if (synced != 0)
		{
			ec = posix_ec(errno);
			return false;
		}

		return true;
	}
	#endif

	std::size_t posix_page_size() AZO_NOEXCEPT
	{
		// ReSharper disable once CppRedundantQualifier
		long const v = sysconf(_SC_PAGESIZE);
		if (v <= 0)
		{
			return 4096;
		}

		return static_cast<std::size_t>(v);
	}

	unsigned int posix_prot_bits(mm::prot prot) AZO_NOEXCEPT
	{
		unsigned int p = 0;

		constexpr auto kRead  = static_cast<unsigned int>(PROT_READ);
		constexpr auto kWrite = static_cast<unsigned int>(PROT_WRITE);
		constexpr auto kExec  = static_cast<unsigned int>(PROT_EXEC);

		if (has(prot, mm::prot::eRead))
		{
			p |= kRead;
		}

		if (has(prot, mm::prot::eWrite))
		{
			p |= kWrite;
		}

		if (has(prot, mm::prot::eExec))
		{
			p |= kExec;
		}

		return p;
	}

	bool apply_posix_native_prot(unsigned int & bits, mm::native_map const & native, std::error_code & ec) AZO_NOEXCEPT
	{
		ec.clear();

		if (native.prot == 0)
		{
			return true;
		}

		if (native.prot < 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

		auto const nat = static_cast<unsigned int>(native.prot);
		if (native.overrideProt)
		{
			bits = nat;
		}
		else
		{
			bits |= nat;
		}

		return true;
	}

	bool apply_posix_native_protect(unsigned int & bits, mm::native_protect const & native, std::error_code & ec) AZO_NOEXCEPT
	{
		ec.clear();

		if (native.prot == 0)
		{
			return true;
		}

		if (native.prot < 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

		auto const nat = static_cast<unsigned int>(native.prot);
		if (native.overrideProt)
		{
			bits = nat;
		}
		else
		{
			bits |= nat;
		}

		return true;
	}

	bool enforce_posix_no_wx_map(unsigned int & bits, bool allowWriteExec, std::error_code & ec) AZO_NOEXCEPT
	{
		constexpr auto kWrite = static_cast<unsigned int>(PROT_WRITE);
		constexpr auto kExec  = static_cast<unsigned int>(PROT_EXEC);

		bool const wx = (bits & kWrite) != 0u && (bits & kExec) != 0u;
		if (!wx)
		{
			return true;
		}

		if (!allowWriteExec)
		{
			ec = std::make_error_code(std::errc::operation_not_permitted);
			return false;
		}

		bits &= ~kExec;

		return true;
	}

	bool enforce_posix_no_wx_protect(unsigned int & bits, bool allowWriteExec, std::error_code & ec) AZO_NOEXCEPT
	{
		constexpr auto kWrite = static_cast<unsigned int>(PROT_WRITE);
		constexpr auto kExec  = static_cast<unsigned int>(PROT_EXEC);

		bool const wx = (bits & kWrite) != 0u && (bits & kExec) != 0u;
		if (!wx)
		{
			return true;
		}

		if (!allowWriteExec)
		{
			ec = std::make_error_code(std::errc::operation_not_permitted);
			return false;
		}

		bits &= ~kWrite;

		return true;
	}

	int posix_flags(mm::flags flags, std::error_code & ec) AZO_NOEXCEPT
	{
		ec.clear();

		unsigned int f = 0;

		bool const shared = has(flags, mm::flags::eShared);
		bool const priv	  = has(flags, mm::flags::ePrivate);

		if (shared && priv)
		{
			return -1;
		}

		if (!shared && !priv)
		{
			return -1;
		}

		if (has(flags, mm::flags::eSharedValidate))
		{
	#ifdef MAP_SHARED_VALIDATE
			if (!shared)
			{
				return -1;
			}

			f |= static_cast<unsigned int>(MAP_SHARED_VALIDATE);
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return -2;
	#endif
		}
		// ReSharper disable once CppRedundantElseKeywordInsideCompoundStatement
		else
		{
			f |= static_cast<unsigned int>(shared ? MAP_SHARED : MAP_PRIVATE);
		}

		if (has(flags, mm::flags::eFixedNoReplace))
		{
	#ifdef MAP_FIXED_NOREPLACE
			if (!has(flags, mm::flags::eFixed))
			{
				return -1;
			}

			f |= static_cast<unsigned int>(MAP_FIXED_NOREPLACE);
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return -2;
	#endif
		}
		// ReSharper disable once CppRedundantElseKeywordInsideCompoundStatement
		else if (has(flags, mm::flags::eFixed))
		{
			f |= static_cast<unsigned int>(MAP_FIXED);
		}

		if (has(flags, mm::flags::eAnonymous))
		{
			f |= static_cast<unsigned int>(MAP_ANONYMOUS);
		}

	#ifdef MAP_NORESERVE
		if (has(flags, mm::flags::eNoReserve))
		{
			f |= static_cast<unsigned int>(MAP_NORESERVE);
		}
	#else
		if (has(flags, mm::flags::eNoReserve))
		{
			ec = std::make_error_code(std::errc::not_supported);
			return -2;
		}
	#endif

	#ifdef MAP_POPULATE
		if (has(flags, mm::flags::ePopulate))
		{
			f |= static_cast<unsigned int>(MAP_POPULATE);
		}
	#else
		if (has(flags, mm::flags::ePopulate))
		{
			ec = std::make_error_code(std::errc::not_supported);
			return -2;
		}
	#endif

		if (has(flags, mm::flags::eSync))
		{
	#ifdef MAP_SYNC
			f |= static_cast<unsigned int>(MAP_SYNC);
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return -2;
	#endif
		}

		if (has(flags, mm::flags::eJit))
		{
	#if defined(__APPLE__) && defined(MAP_JIT)
			f |= static_cast<unsigned int>(MAP_JIT);
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return -2;
	#endif
		}

		return static_cast<int>(f);
	}

	char * copy_path_nothrow(std::string_view s, std::error_code & ec) AZO_NOEXCEPT
	{
		ec.clear();

		auto * buf = new (std::nothrow) char[s.size() + 1]; // NOLINT(*-owning-memory)
		if (buf == nullptr)
		{
			ec = std::make_error_code(std::errc::not_enough_memory);
			return nullptr;
		}

		std::span const out{ buf, s.size() + 1 };
		std::ranges::copy(s, out.begin());
		out.back() = '\0';

		return buf;
	}

	// NOLINTNEXTLINE(*-function-cognitive-complexity)
	std::optional<map_result> map_ex_posix(mm::map_options const & opt, mm::file_handle file, bool anon, std::error_code & ec) AZO_NOEXCEPT
	{
		std::size_t const page = mm::page_size();

		if (opt.offset % page != 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		if (has(opt.flags, mm::flags::eFixed) && (opt.addr == nullptr || !addr_aligned_to(opt.addr, page)))
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		std::error_code flagsEc;
		int const f = posix_flags(opt.flags, flagsEc);
		if (f == -1)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		if (f == -2)
		{
			ec = flagsEc ? flagsEc : std::make_error_code(std::errc::not_supported);
			return std::nullopt;
		}

		auto fBits = static_cast<unsigned int>(f);

		if (opt.native.flags != 0)
		{
			if (opt.native.flags < 0)
			{
				ec = std::make_error_code(std::errc::invalid_argument);
				return std::nullopt;
			}

			auto const nat = static_cast<unsigned int>(opt.native.flags);
			if (opt.native.overrideFlags)
			{
				fBits = nat;
			}
			else
			{
				fBits |= nat;
			}
		}

		int const fFinal = static_cast<int>(fBits);

		int fd = -1;
		if (!anon)
		{
			if (!file.valid() || file.kind != mm::file_handle::kind::ePosixFd)
			{
				ec = std::make_error_code(std::errc::bad_file_descriptor);
				return std::nullopt;
			}

			fd = static_cast<int>(file.value);
			if (fd < 0)
			{
				ec = std::make_error_code(std::errc::bad_file_descriptor);
				return std::nullopt;
			}
		}

		bool const allowWriteExec = has(opt.flags, mm::flags::eAllowWriteExec);

		unsigned int maxBits = posix_prot_bits(opt.maxProt);
		if (!apply_posix_native_prot(maxBits, opt.native, ec))
		{
			return std::nullopt;
		}

		if (!enforce_posix_no_wx_map(maxBits, allowWriteExec, ec))
		{
			return std::nullopt;
		}

		int const pMax = static_cast<int>(maxBits);

		void * const base = mmap(opt.addr, opt.length, pMax, fFinal, fd, static_cast<off_t>(opt.offset));
		if (base == MAP_FAILED)
		{
			ec = posix_ec(errno);
			return std::nullopt;
		}

		mm::prot const initialProt = prot_for_map(opt.prot, opt.flags);
		unsigned int initBits	   = posix_prot_bits(initialProt);

		// ReSharper disable once CppDFAConstantConditions
		if (!apply_posix_native_prot(initBits, opt.native, ec))
		{
			munmap(base, opt.length);
			return std::nullopt;
		}

		if (!enforce_posix_no_wx_protect(initBits, allowWriteExec, ec))
		{
			munmap(base, opt.length);
			return std::nullopt;
		}

	#ifdef __APPLE__
		if (has(opt.flags, mm::flags::eJit))
		{
			constexpr auto kWrite = static_cast<unsigned int>(PROT_WRITE);
			bool const wantWrite  = (initBits & kWrite) != 0u;
			pthread_jit_write_protect_np(wantWrite ? 0 : 1);
		}
	#endif

		if (initBits != maxBits)
		{
			int const pInit = static_cast<int>(initBits);

			if (mprotect(base, opt.length, pInit) != 0)
			{
				ec = posix_ec(errno);

				munmap(base, opt.length);
				return std::nullopt;
			}
		}

		map_result r{};
		r.addr	= base;
		r.size	= opt.length;
		r.flags = opt.flags;

	#ifdef __APPLE__
		// Apple's msync stops at the drive cache. Keep a descriptor so eSync can use F_FULLFSYNC.
		bool const writableForFlush = !anon && (fBits & static_cast<unsigned int>(MAP_SHARED)) != 0u && (maxBits & static_cast<unsigned int>(PROT_WRITE)) != 0u;
		if (writableForFlush)
		{
			// At least 1 because zero in handleB means no descriptor.
			int const dup = fcntl(fd, F_DUPFD_CLOEXEC, 1);
			if (dup < 0)
			{
				ec = posix_ec(errno);

				munmap(base, opt.length);
				return std::nullopt;
			}

			r.handleB = static_cast<std::uintptr_t>(dup);
		}
	#endif

		return r;
	}

#endif
} // namespace

namespace azo
{
	mmap::~mmap() AZO_NOEXCEPT
	{
		reset();
	}

	mmap::mmap(mmap && other) AZO_NOEXCEPT
	{
		*this = static_cast<mmap &&>(other);
	}

	mmap & mmap::operator=(mmap && other) AZO_NOEXCEPT
	{
		if (this == &other)
		{
			return *this;
		}

		reset();

		m_addr	  = other.m_addr;
		m_size	  = other.m_size;
		m_flags	  = other.m_flags;
		m_handleA = other.m_handleA;
		m_handleB = other.m_handleB;

		other.m_addr	= nullptr;
		other.m_size	= 0;
		other.m_flags	= mmap::flags::eNone;
		other.m_handleA = 0;
		other.m_handleB = 0;

		return *this;
	}

	bool mmap::valid() const AZO_NOEXCEPT
	{
		return m_addr != nullptr && m_size != 0;
	}

	void * mmap::data() AZO_NOEXCEPT
	{
		return m_addr;
	}

	void const * mmap::data() const AZO_NOEXCEPT
	{
		return m_addr;
	}

	std::size_t mmap::size() const AZO_NOEXCEPT
	{
		return m_size;
	}

	std::uintptr_t mmap::native_handle_a() const AZO_NOEXCEPT
	{
		return m_handleA;
	}

	std::uintptr_t mmap::native_handle_b() const AZO_NOEXCEPT
	{
		return m_handleB;
	}

	void mmap::reset() AZO_NOEXCEPT
	{
		if (!valid())
		{
			m_addr	  = nullptr;
			m_size	  = 0;
			m_flags	  = mmap::flags::eNone;
			m_handleA = 0;
			m_handleB = 0;
			return;
		}

		AZO_PROFILE_ZONE("mmap unmap");
		trace_unmap(m_addr, m_size, m_flags);

#if AZOTH_OS_WINDOWS
		UnmapViewOfFile(m_addr);
		close_native_handles(m_handleA, m_handleB);
#else
		// ReSharper disable once CppRedundantQualifier
		munmap(m_addr, m_size);
		close_sync_descriptor(m_handleB);
#endif

		m_addr	  = nullptr;
		m_size	  = 0;
		m_flags	  = mmap::flags::eNone;
		m_handleA = 0;
		m_handleB = 0;
	}

	bool mmap::protect(mmap::prot prot, std::error_code & ec) AZO_NOEXCEPT
	{
		return protect_ex(prot, native_protect{}, ec);
	}

	bool mmap::protect_ex(mmap::prot prot, native_protect native, std::error_code & ec) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("mmap protect");
		AZO_PROFILE_ZONE_VALUE(m_size);
		ec.clear();

		if (!valid())
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

		if (!validate_no_wx(prot, m_flags, ec))
		{
			return false;
		}

		mmap::prot const effective = prot_for_protect(prot, m_flags);

#if AZOTH_OS_WINDOWS
		DWORD protect = win_protect_for_virtualprotect(effective);
		if (native.protect != 0)
		{
			protect = static_cast<DWORD>(native.protect);
		}

		DWORD oldProt = 0;
		if (VirtualProtect(m_addr, m_size, protect, &oldProt) == 0)
		{
			ec = win_ec(GetLastError());
			return false;
		}

		return true;
#else
		unsigned int bits = posix_prot_bits(effective);

		if (!apply_posix_native_protect(bits, native, ec))
		{
			return false;
		}

		if (!enforce_posix_no_wx_protect(bits, has(m_flags, mmap::flags::eAllowWriteExec), ec))
		{
			return false;
		}

		if (mprotect(m_addr, m_size, static_cast<int>(bits)) != 0)
		{
			ec = posix_ec(errno);
			return false;
		}

		return true;
#endif
	}

	bool mmap::flush(std::error_code & ec) AZO_NOEXCEPT
	{
		return flush_range(0, m_size, mmap::sync::eSync, ec);
	}

	bool mmap::flush_range(std::size_t offset, std::size_t length, mmap::sync sync, std::error_code & ec) AZO_NOEXCEPT
	{
		return flush_range_ex(offset, length, sync, native_flush{}, ec);
	}

	bool mmap::flush_range_ex(std::size_t offset, std::size_t length, mmap::sync sync, native_flush native, std::error_code & ec) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("mmap flush");
		AZO_PROFILE_ZONE_VALUE(length);
		ec.clear();

		if (!valid())
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

		if (!range_valid(m_size, offset, length, ec))
		{
			return false;
		}

		void * const base = byte_offset_ptr(m_addr, m_size, offset);

#if AZOTH_OS_WINDOWS
		if (FlushViewOfFile(base, length) == 0)
		{
			ec = win_ec(GetLastError());
			return false;
		}

		if (has(sync, mmap::sync::eSync) && m_handleB != 0)
		{
			if (FlushFileBuffers(reinterpret_cast<HANDLE>(m_handleB)) == 0)
			{
				ec = win_ec(GetLastError());
				return false;
			}
		}

		[[maybe_unused]] native_flush const unusedNative = native;
		return true;
#else
		int flags = MS_SYNC;
		if (has(sync, mmap::sync::eAsync))
		{
			flags = MS_ASYNC;
		}

		if (has(sync, mmap::sync::eInvalidate))
		{
			flags |= MS_INVALIDATE; // NOLINT(*-signed-bitwise)
		}

		if (native.overrideFlags)
		{
			flags = native.flags;
		}
		else if (native.flags != 0)
		{
			flags |= native.flags; // NOLINT(*-signed-bitwise)
		}

		const std::size_t pageOffset = offset % page_size();
		void * const syncBase		 = static_cast<char *>(base) - pageOffset;
		const std::size_t syncLen	 = length + pageOffset;

		if (msync(syncBase, syncLen, flags) != 0)
		{
			ec = posix_ec(errno);
			return false;
		}

	#ifdef __APPLE__
		if (has(sync, mmap::sync::eSync) && m_handleB != 0 && !sync_descriptor(m_handleB, ec))
		{
			return false;
		}
	#endif

		return true;
#endif
	}

	bool mmap::advise(mmap::advice advice, std::error_code & ec) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("mmap advise");
		AZO_PROFILE_ZONE_VALUE(m_size);
		ec.clear();

		if (!valid())
		{
			return true;
		}

#if AZOTH_OS_WINDOWS
		[[maybe_unused]] mmap::advice const unusedAdvice = advice;
		ec												 = std::make_error_code(std::errc::not_supported);
		return false;
#else
		int a = 0;
		switch (advice)
		{
		case mmap::advice::eNormal:		a = MADV_NORMAL; break;
		case mmap::advice::eRandom:		a = MADV_RANDOM; break;
		case mmap::advice::eSequential: a = MADV_SEQUENTIAL; break;
		case mmap::advice::eWillNeed:	a = MADV_WILLNEED; break;
		case mmap::advice::eDontNeed:	a = MADV_DONTNEED; break;
		case mmap::advice::eFree:
	#ifdef MADV_FREE
			a = MADV_FREE;
			break;
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return false;
	#endif
		case mmap::advice::eDontFork: // NOLINT(*-branch-clone)
	#ifdef MADV_DONTFORK
			a = MADV_DONTFORK;
			break;
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return false;
	#endif
		case mmap::advice::eDoFork:
	#ifdef MADV_DOFORK
			a = MADV_DOFORK;
			break;
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return false;
	#endif
		case mmap::advice::eDontDump:
	#ifdef MADV_DONTDUMP
			a = MADV_DONTDUMP;
			break;
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return false;
	#endif
		case mmap::advice::eDump:
	#ifdef MADV_DODUMP
			a = MADV_DODUMP;
			break;
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return false;
	#endif
		case mmap::advice::eRemove:
	#ifdef MADV_REMOVE
			a = MADV_REMOVE;
			break;
	#else
			ec = std::make_error_code(std::errc::not_supported);
			return false;
	#endif
		default: ec = std::make_error_code(std::errc::invalid_argument); return false;
		}

		if (madvise(m_addr, m_size, a) != 0)
		{
			ec = posix_ec(errno);
			return false;
		}

		return true;
#endif
	}

	bool mmap::advise_native(native_advice native, std::error_code & ec) const AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("mmap advise native");
		AZO_PROFILE_ZONE_VALUE(m_size);
		ec.clear();

		if (!valid())
		{
			return true;
		}

#if AZOTH_OS_WINDOWS
		[[maybe_unused]] native_advice const unusedNative = native;
		ec												  = std::make_error_code(std::errc::not_supported);
		return false;
#else
		if (madvise(m_addr, m_size, native.advice) != 0)
		{
			ec = posix_ec(errno);
			return false;
		}

		return true;
#endif
	}

	bool mmap::lock(std::error_code & ec) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("mmap lock");
		AZO_PROFILE_ZONE_VALUE(m_size);
		ec.clear();

		if (!valid())
		{
			return true;
		}

#if AZOTH_OS_WINDOWS
		if (VirtualLock(m_addr, static_cast<SIZE_T>(m_size)) == 0)
		{
			ec = win_ec(GetLastError());
			return false;
		}

		return true;
#else
		if (mlock(m_addr, m_size) != 0)
		{
			ec = posix_ec(errno);
			return false;
		}

		return true;
#endif
	}

	bool mmap::unlock(std::error_code & ec) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("mmap unlock");
		AZO_PROFILE_ZONE_VALUE(m_size);
		ec.clear();

		if (!valid())
		{
			return true;
		}

#if AZOTH_OS_WINDOWS
		if (VirtualUnlock(m_addr, static_cast<SIZE_T>(m_size)) == 0)
		{
			ec = win_ec(GetLastError());
			return false;
		}

		return true;
#else
		if (munlock(m_addr, m_size) != 0)
		{
			ec = posix_ec(errno);
			return false;
		}

		return true;
#endif
	}

	// NOLINTNEXTLINE(*-convert-member-functions-to-static,readability-make-member-function-const): mremap moves the base on Linux.
	bool mmap::remap(std::size_t newSize, bool mayMove, std::error_code & ec) AZO_NOEXCEPT
	{
		ec.clear();

		if (!valid())
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

		if (newSize == 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

#if AZOTH_OS_WINDOWS
		[[maybe_unused]] bool const unusedMayMove = mayMove;
		ec										  = std::make_error_code(std::errc::not_supported);
		return false;
#else
	#if defined(__linux__) && defined(MREMAP_MAYMOVE)
		int const flags = mayMove ? MREMAP_MAYMOVE : 0;

		AZO_PROFILE_ZONE("mmap remap");
		trace_unmap(m_addr, m_size, m_flags);

		// ReSharper disable once CppRedundantQualifier
		void * const out = ::mremap(m_addr, m_size, newSize, flags);
		if (out == MAP_FAILED)
		{
			ec = posix_ec(errno);
			trace_map(m_addr, m_size, m_flags);
			return false;
		}

		m_addr = out;
		m_size = newSize;
		trace_map(m_addr, m_size, m_flags);
		return true;
	#else
		[[maybe_unused]] bool const unusedMayMove = mayMove;
		ec										  = std::make_error_code(std::errc::not_supported);
		return false;
	#endif
#endif
	}

	bool mmap::unmap_range(std::size_t offset, std::size_t length, std::error_code & ec) AZO_NOEXCEPT
	{
		ec.clear();

		if (!valid())
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

		if (!range_valid(m_size, offset, length, ec))
		{
			return false;
		}

		std::size_t const page = page_size();
		if ((offset % page) != 0 || (length % page) != 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return false;
		}

		bool const isPrefix = offset == 0;
		bool const isSuffix = (offset + length) == m_size;

		if (!isPrefix && !isSuffix)
		{
			ec = std::make_error_code(std::errc::not_supported);
			return false;
		}

		AZO_PROFILE_ZONE("mmap unmap");

#if AZOTH_OS_WINDOWS
		// UnmapViewOfFile always releases the whole view. Reject partial unmaps.
		if (!isPrefix || !isSuffix)
		{
			ec = std::make_error_code(std::errc::not_supported);
			return false;
		}

		trace_unmap(m_addr, m_size, m_flags);
		if (UnmapViewOfFile(m_addr) == 0)
		{
			ec = win_ec(GetLastError());
			trace_map(m_addr, m_size, m_flags);
			return false;
		}

		close_native_handles(m_handleA, m_handleB);
		m_addr	  = nullptr;
		m_size	  = 0;
		m_flags	  = mmap::flags::eNone;
		m_handleA = 0;
		m_handleB = 0;
		return true;
#else
		void * const base	 = byte_offset_ptr(m_addr, m_size, offset);
		void * const newBase = byte_offset_ptr(m_addr, m_size, length);

		trace_unmap(m_addr, m_size, m_flags);

		if (munmap(base, length) != 0)
		{
			ec = posix_ec(errno);
			trace_map(m_addr, m_size, m_flags);
			return false;
		}

		if (isPrefix)
		{
			m_addr = newBase;
			m_size -= length;
		}
		else
		{
			m_size -= length;
		}

		if (m_size == 0)
		{
			close_sync_descriptor(m_handleB);
			m_addr	  = nullptr;
			m_flags	  = mmap::flags::eNone;
			m_handleA = 0;
			m_handleB = 0;
		}
		else
		{
			trace_map(m_addr, m_size, m_flags);
		}

		return true;
#endif
	}

	// NOLINTNEXTLINE(*-convert-member-functions-to-static)
	bool mmap::jit_write_protect(bool enabled, std::error_code & ec) AZO_NOEXCEPT
	{
		ec.clear();

#if AZOTH_OS_WINDOWS
		[[maybe_unused]] bool const unusedEnabled = enabled;
		ec										  = std::make_error_code(std::errc::not_supported);
		return false;
#else
	#ifdef __APPLE__
		pthread_jit_write_protect_np(enabled ? 1 : 0);
		return true;
	#else
		[[maybe_unused]] bool const unusedEnabled = enabled;
		ec										  = std::make_error_code(std::errc::not_supported);
		return false;
	#endif
#endif
	}

	std::size_t mmap::page_size() AZO_NOEXCEPT
	{
#if AZOTH_OS_WINDOWS
		return win_page_size();
#else
		return posix_page_size();
#endif
	}

	std::size_t mmap::allocation_granularity() AZO_NOEXCEPT
	{
#if AZOTH_OS_WINDOWS
		return win_granularity();
#else
		return page_size();
#endif
	}

	std::optional<mmap> mmap::map(
		void * addr, std::size_t length, mmap::prot prot, mmap::flags flags, file_handle file, std::uint64_t offset, std::error_code & ec) AZO_NOEXCEPT
	{
		map_options opt{};
		opt.addr	= addr;
		opt.length	= length;
		opt.prot	= prot;
		opt.maxProt = prot;
		opt.flags	= flags;
		opt.file	= file;
		opt.offset	= offset;

		return map_ex(opt, ec);
	}

	std::optional<mmap> mmap::map_ex(map_options const & opt, std::error_code & ec) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("mmap map");

		ec.clear();

		if (!validate_no_wx(opt.prot, opt.flags, ec))
		{
			return std::nullopt;
		}

		if (!validate_no_wx(opt.maxProt, opt.flags, ec))
		{
			return std::nullopt;
		}

#if AZOTH_OS_WINDOWS
		mmap::flags const unsupported = mmap::flags::eSharedValidate | mmap::flags::eFixedNoReplace | mmap::flags::eNoReserve | mmap::flags::ePopulate |
										mmap::flags::eSync | mmap::flags::eJit;

		if (has(opt.flags, unsupported))
		{
			ec = std::make_error_code(std::errc::not_supported);
			return std::nullopt;
		}
#endif

		if (opt.length == 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		bool const shared = has(opt.flags, mmap::flags::eShared);
		bool const priv	  = has(opt.flags, mmap::flags::ePrivate);

		if ((shared && priv) || (!shared && !priv))
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		bool const anon		   = has(opt.flags, mmap::flags::eAnonymous);
		file_handle const file = anon ? file_handle::none() : opt.file;

#if AZOTH_OS_WINDOWS
		auto r = map_ex_windows(opt, file, anon, shared, priv, ec);
		if (!r)
		{
			return std::nullopt;
		}
#else
		[[maybe_unused]] bool const unusedShared = shared;
		[[maybe_unused]] bool const unusedPriv	 = priv;
		auto r									 = map_ex_posix(opt, file, anon, ec);
		if (!r)
		{
			return std::nullopt;
		}
#endif

		mmap out{};
		out.m_addr	  = r->addr;
		out.m_size	  = r->size;
		out.m_flags	  = r->flags;
		out.m_handleA = r->handleA;
		out.m_handleB = r->handleB;
		trace_map(out.m_addr, out.m_size, out.m_flags);

		return out;
	}

	std::optional<mmap> mmap::map_anonymous(void * addr, std::size_t length, mmap::prot prot, mmap::flags flags, std::error_code & ec) AZO_NOEXCEPT
	{
		flags |= mmap::flags::eAnonymous;

		return map(addr, length, prot, flags, file_handle::none(), 0, ec);
	}

	std::optional<mmap> mmap::map_file_path(
		void * addr, std::string_view pathUtf8, std::size_t length, mmap::prot prot, mmap::flags flags, std::uint64_t offset, std::error_code & ec) AZO_NOEXCEPT
	{
		AZO_PROFILE_ZONE("mmap map file");
		if (!pathUtf8.empty())
		{
			AZO_PROFILE_ZONE_TEXT(pathUtf8.data(), pathUtf8.size());
		}

		ec.clear();

		if (!validate_no_wx(prot, flags, ec))
		{
			return std::nullopt;
		}

		if (pathUtf8.empty() || contains_nul(pathUtf8))
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

#if AZOTH_OS_WINDOWS
		wchar_t * wpath = utf8_to_wide_nothrow(pathUtf8, ec);
		if (wpath == nullptr)
		{
			return std::nullopt;
		}

		DWORD desiredAccess = GENERIC_READ;
		if (has(prot, mmap::prot::eWrite))
		{
			desiredAccess |= GENERIC_WRITE;
		}

		HANDLE const hFile =
			CreateFileW(wpath, desiredAccess, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

		delete[] wpath;

		if (hFile == INVALID_HANDLE_VALUE)
		{
			ec = win_ec(GetLastError());
			return std::nullopt;
		}

		auto const closeFile = make_scope_exit(
			[hFile] AZO_NOEXCEPT
			{
				CloseHandle(hFile);
			});

		LARGE_INTEGER fileSize{};
		if (GetFileSizeEx(hFile, &fileSize) == 0)
		{
			ec = win_ec(GetLastError());
			return std::nullopt;
		}

		if (fileSize.QuadPart < 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		std::uint64_t const size64 = static_cast<std::uint64_t>(fileSize.QuadPart);
		if (offset > size64)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		std::uint64_t desiredLen64 = 0;
		if (length == 0)
		{
			desiredLen64 = size64 - offset;
		}
		else
		{
			std::uint64_t end = 0;
			if (add_overflow_u64(offset, static_cast<std::uint64_t>(length), end) || end > size64)
			{
				ec = std::make_error_code(std::errc::invalid_argument);
				return std::nullopt;
			}

			desiredLen64 = static_cast<std::uint64_t>(length);
		}

		if (desiredLen64 == 0 || desiredLen64 > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		file_handle fh{};
		fh.kind	 = file_handle::kind::eWin32Handle;
		fh.value = reinterpret_cast<std::uintptr_t>(hFile);

		return map(addr, static_cast<std::size_t>(desiredLen64), prot, flags, fh, offset, ec);
#else
		char const * path = copy_path_nothrow(pathUtf8, ec);
		if (path == nullptr)
		{
			return std::nullopt;
		}

		int oflags = O_RDONLY;
		if (has(prot, mmap::prot::eWrite))
		{
			oflags = O_RDWR;
		}

		int const fd = open(path, oflags);
		delete[] path; // NOLINT(*-owning-memory)

		if (fd < 0)
		{
			ec = posix_ec(errno);
			return std::nullopt;
		}

		auto const closeFile = make_scope_exit(
			[fd] AZO_NOEXCEPT
			{
				close(fd);
			});

		struct stat st{};
		if (fstat(fd, &st) != 0)
		{
			ec = posix_ec(errno);
			return std::nullopt;
		}

		if (st.st_size < 0)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		auto const size64 = static_cast<std::uint64_t>(st.st_size);

		if (offset > size64)
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		std::uint64_t desiredLen64 = 0;
		if (length == 0)
		{
			desiredLen64 = size64 - offset;
		}
		else
		{
			if (std::uint64_t end = 0; add_overflow_u64(offset, length, end) || end > size64)
			{
				ec = std::make_error_code(std::errc::invalid_argument);
				return std::nullopt;
			}

			desiredLen64 = static_cast<std::uint64_t>(length);
		}

		if (desiredLen64 == 0 || desiredLen64 > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
		{
			ec = std::make_error_code(std::errc::invalid_argument);
			return std::nullopt;
		}

		file_handle fh{};
		fh.kind	 = file_handle::kind::ePosixFd;
		fh.value = static_cast<std::uintptr_t>(fd);

		return map(addr, desiredLen64, prot, flags, fh, offset, ec);
#endif
	}
} // namespace azo
