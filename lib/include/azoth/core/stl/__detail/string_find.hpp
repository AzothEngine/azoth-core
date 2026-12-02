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

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/unchecked_access.hpp"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string_view>

#if AZOTH_CPU_ARM
	#include <arm_neon.h>
#elif AZOTH_CPU_X64
	#include <immintrin.h>
#endif

// NOLINTBEGIN(*-pro-bounds-pointer-arithmetic,*-pro-type-reinterpret-cast)
namespace azo::detail_stl::string_find
{
	inline constexpr std::size_t npos = static_cast<std::size_t>(-1); // NOLINT: We want npos instead of kNpos.

	class byte_set
	{
	public:
		constexpr byte_set() AZO_NOEXCEPT = default;

		constexpr explicit byte_set(std::string_view members) AZO_NOEXCEPT
		{
			for (const char member : members)
			{
				insert(member);
			}
		}

		constexpr void insert(char member) AZO_NOEXCEPT
		{
			const auto byte		= static_cast<unsigned char>(member);
			std::uint8_t & bits = at(m_bytes, byte >> 3U);
			bits				= static_cast<std::uint8_t>(bits | (1U << (byte & 7U)));
		}

		[[nodiscard]] constexpr bool contains(char member) const AZO_NOEXCEPT
		{
			const auto byte = static_cast<unsigned char>(member);

			return ((at(m_bytes, byte >> 3U) >> (byte & 7U)) & 1U) != 0;
		}

		[[nodiscard]] constexpr const std::uint8_t * bytes() const AZO_NOEXCEPT
		{
			return std::data(m_bytes);
		}

	private:
		alignas(16) std::uint8_t m_bytes[32]{}; // NOLINT(*-avoid-c-arrays)
	};

	struct probe_offsets
	{
		std::size_t first;
		std::size_t middle;
		std::size_t last;
	};

	// Prefer distinct probe bytes so runs of a repeated byte fail the filter.
	[[nodiscard]] constexpr probe_offsets pick_probes(const char * needle, std::size_t length) AZO_NOEXCEPT
	{
		probe_offsets probes
		{
			.first	= 0,
			.middle = length / 2,
			.last	= length - 1,
		};
		while (probes.last > 1 && azo::unchecked_access(needle, probes.last) == azo::unchecked_access(needle, probes.first))
		{
			--probes.last;
		}

		for (std::size_t offset = 1; offset < length; ++offset)
		{
			const std::size_t candidate = (probes.middle + offset) % length;
			if (azo::unchecked_access(needle, candidate) != azo::unchecked_access(needle, probes.first) &&
				azo::unchecked_access(needle, candidate) != azo::unchecked_access(needle, probes.last))
			{
				probes.middle = candidate;
				break;
			}
		}

		return probes;
	}

#if AZOTH_CPU_ARM || AZOTH_CPU_X64
	#define AZOTH_STRING_FIND_SIMD 1

	#if AZOTH_CPU_ARM
	struct neon_lanes
	{
		using lanes		= uint8x16_t;
		using set_table = uint8x16x2_t;

		static constexpr std::size_t count = 16;

		// vshrn packs each 16-bit pair into a byte with four mask bits per lane. Keep one.
		static constexpr unsigned bits	   = 4;
		static constexpr std::uint64_t all = 0x8888'8888'8888'8888ULL;

		[[nodiscard]] static lanes load(const char * source) AZO_NOEXCEPT
		{
			return vld1q_u8(reinterpret_cast<const std::uint8_t *>(source));
		}

		[[nodiscard]] static lanes splat(char value) AZO_NOEXCEPT
		{
			return vdupq_n_u8(static_cast<std::uint8_t>(value));
		}

		[[nodiscard]] static lanes equal(lanes left, lanes right) AZO_NOEXCEPT
		{
			return vceqq_u8(left, right);
		}

		[[nodiscard]] static lanes both(lanes left, lanes right) AZO_NOEXCEPT
		{
			return vandq_u8(left, right);
		}

		[[nodiscard]] static lanes either(lanes left, lanes right) AZO_NOEXCEPT
		{
			return vorrq_u8(left, right);
		}

		[[nodiscard]] static std::uint64_t mask(lanes matches) AZO_NOEXCEPT
		{
			const uint8x8_t packed = vshrn_n_u16(vreinterpretq_u16_u8(matches), 4);

			return vget_lane_u64(vreinterpret_u64_u8(packed), 0) & 0x8888'8888'8888'8888ULL;
		}

		[[nodiscard]] static set_table load_set(const byte_set & set) AZO_NOEXCEPT
		{
			return { { vld1q_u8(set.bytes()), vld1q_u8(set.bytes() + 16) } };
		}

		[[nodiscard]] static lanes in_set(lanes haystack, const set_table & table) AZO_NOEXCEPT
		{
			const uint8x16_t rows = vqtbl2q_u8(table, vshrq_n_u8(haystack, 3));
			const uint8x16_t bits = vshlq_u8(vdupq_n_u8(1), vreinterpretq_s8_u8(vandq_u8(haystack, vdupq_n_u8(7))));

			return vtstq_u8(rows, bits);
		}
	};

	using wide_lanes = neon_lanes;
	#else
	// vpshufb zeroes lanes with index bit 7 set so each table covers only its own 16 rows.
	struct sse128_lanes
	{
		using lanes = __m128i;

		struct set_table
		{
			__m128i low;
			__m128i high;
		};

		static constexpr std::size_t count = 16;
		static constexpr unsigned bits	   = 1;
		static constexpr std::uint64_t all = (std::uint64_t{ 1 } << count) - 1;

		[[nodiscard]] static lanes load(const char * source) AZO_NOEXCEPT
		{
			return _mm_loadu_si128(reinterpret_cast<const __m128i *>(source));
		}

		[[nodiscard]] static lanes splat(char value) AZO_NOEXCEPT
		{
			return _mm_set1_epi8(value);
		}

		[[nodiscard]] static lanes equal(lanes left, lanes right) AZO_NOEXCEPT
		{
			return _mm_cmpeq_epi8(left, right);
		}

		[[nodiscard]] static lanes both(lanes left, lanes right) AZO_NOEXCEPT
		{
			return _mm_and_si128(left, right);
		}

		[[nodiscard]] static lanes either(lanes left, lanes right) AZO_NOEXCEPT
		{
			return _mm_or_si128(left, right);
		}

		[[nodiscard]] static std::uint64_t mask(lanes matches) AZO_NOEXCEPT
		{
			return static_cast<std::uint64_t>(static_cast<unsigned>(_mm_movemask_epi8(matches)));
		}

		[[nodiscard]] static set_table load_set(const byte_set & set) AZO_NOEXCEPT
		{
			return {
				.low  = _mm_load_si128(reinterpret_cast<const __m128i *>(set.bytes())),
				.high = _mm_load_si128(reinterpret_cast<const __m128i *>(set.bytes() + 16)),
			};
		}

		[[nodiscard]] static lanes in_set(lanes haystack, const set_table & table) AZO_NOEXCEPT
		{
			const __m128i row	   = _mm_and_si128(_mm_srli_epi16(haystack, 3), _mm_set1_epi8(0x1F));
			const __m128i lowRows  = _mm_shuffle_epi8(table.low, _mm_adds_epu8(row, _mm_set1_epi8(0x70)));
			const __m128i highRows = _mm_shuffle_epi8(table.high, _mm_sub_epi8(row, _mm_set1_epi8(16)));
			const __m128i bitTable = _mm_setr_epi8(1, 2, 4, 8, 16, 32, 64, -128, 0, 0, 0, 0, 0, 0, 0, 0);
			const __m128i bits	   = _mm_shuffle_epi8(bitTable, _mm_and_si128(haystack, _mm_set1_epi8(7)));

			return _mm_cmpeq_epi8(_mm_and_si128(_mm_or_si128(lowRows, highRows), bits), bits);
		}
	};

	struct avx2_lanes
	{
		using lanes = __m256i;

		// Each 16-byte half of the byte_set repeated in both 128-bit lanes for vpshufb.
		struct set_table
		{
			__m256i low;
			__m256i high;
		};

		static constexpr std::size_t count = 32;
		static constexpr unsigned bits	   = 1;
		static constexpr std::uint64_t all = (std::uint64_t{ 1 } << count) - 1;

		[[nodiscard]] static lanes load(const char * source) AZO_NOEXCEPT
		{
			return _mm256_loadu_si256(reinterpret_cast<const __m256i *>(source));
		}

		[[nodiscard]] static lanes splat(char value) AZO_NOEXCEPT
		{
			return _mm256_set1_epi8(value);
		}

		[[nodiscard]] static lanes equal(lanes left, lanes right) AZO_NOEXCEPT
		{
			return _mm256_cmpeq_epi8(left, right);
		}

		[[nodiscard]] static lanes both(lanes left, lanes right) AZO_NOEXCEPT
		{
			return _mm256_and_si256(left, right);
		}

		[[nodiscard]] static lanes either(lanes left, lanes right) AZO_NOEXCEPT
		{
			return _mm256_or_si256(left, right);
		}

		[[nodiscard]] static std::uint64_t mask(lanes matches) AZO_NOEXCEPT
		{
			return static_cast<std::uint64_t>(static_cast<unsigned>(_mm256_movemask_epi8(matches)));
		}

		[[nodiscard]] static set_table load_set(const byte_set & set) AZO_NOEXCEPT
		{
			const sse128_lanes::set_table narrow = sse128_lanes::load_set(set);

			return {
				.low  = _mm256_broadcastsi128_si256(narrow.low),
				.high = _mm256_broadcastsi128_si256(narrow.high),
			};
		}

		[[nodiscard]] static lanes in_set(lanes haystack, const set_table & table) AZO_NOEXCEPT
		{
			const __m256i row	   = _mm256_and_si256(_mm256_srli_epi16(haystack, 3), _mm256_set1_epi8(0x1F));
			const __m256i lowRows  = _mm256_shuffle_epi8(table.low, _mm256_adds_epu8(row, _mm256_set1_epi8(0x70)));
			const __m256i highRows = _mm256_shuffle_epi8(table.high, _mm256_sub_epi8(row, _mm256_set1_epi8(16)));
			const __m256i bitTable = _mm256_broadcastsi128_si256(_mm_setr_epi8(1, 2, 4, 8, 16, 32, 64, -128, 0, 0, 0, 0, 0, 0, 0, 0));
			const __m256i bits	   = _mm256_shuffle_epi8(bitTable, _mm256_and_si256(haystack, _mm256_set1_epi8(7)));

			return _mm256_cmpeq_epi8(_mm256_and_si256(_mm256_or_si256(lowRows, highRows), bits), bits);
		}
	};

	using wide_lanes = avx2_lanes;
	// Inputs too short for an AVX2 block use one 16-byte vector instead of a scalar loop.
	using narrow_lanes = sse128_lanes;
		#define AZOTH_STRING_FIND_NARROW 1
	#endif

	template <typename L>
	[[nodiscard]] std::size_t lowest_lane(std::uint64_t matches) AZO_NOEXCEPT
	{
		return static_cast<std::size_t>(std::countr_zero(matches)) / L::bits;
	}

	template <typename L>
	[[nodiscard]] std::size_t highest_lane(std::uint64_t matches) AZO_NOEXCEPT
	{
		return static_cast<std::size_t>(63 - std::countl_zero(matches)) / L::bits;
	}

	[[nodiscard]] inline std::uint64_t drop_highest(std::uint64_t matches) AZO_NOEXCEPT
	{
		return matches & ~std::bit_floor(matches);
	}

	// Keeps lanes below count. Callers pass under L::count so the shift stays under 64.
	template <typename L>
	[[nodiscard]] std::uint64_t keep_low_lanes(std::uint64_t matches, std::size_t count) AZO_NOEXCEPT
	{
		return matches & ((std::uint64_t{ 1 } << (count * L::bits)) - 1);
	}

	// Requires length >= L::count.
	template <typename L>
	[[nodiscard]] std::size_t find_byte_simd(const char * haystack, std::size_t length, char needle) AZO_NOEXCEPT
	{
		constexpr std::size_t lanes	   = L::count;
		const typename L::lanes target = L::splat(needle);
		std::size_t index			   = 0;
		for (; index + (4 * lanes) <= length; index += 4 * lanes)
		{
			const typename L::lanes first  = L::equal(L::load(haystack + index), target);
			const typename L::lanes second = L::equal(L::load(haystack + index + lanes), target);
			const typename L::lanes third  = L::equal(L::load(haystack + index + (2 * lanes)), target);
			const typename L::lanes fourth = L::equal(L::load(haystack + index + (3 * lanes)), target);
			if (L::mask(L::either(L::either(first, second), L::either(third, fourth))) != 0)
			{
				if (const std::uint64_t matches = L::mask(first))
				{
					return index + lowest_lane<L>(matches);
				}

				if (const std::uint64_t matches = L::mask(second))
				{
					return index + lanes + lowest_lane<L>(matches);
				}

				if (const std::uint64_t matches = L::mask(third))
				{
					return index + (2 * lanes) + lowest_lane<L>(matches);
				}

				return index + (3 * lanes) + lowest_lane<L>(L::mask(fourth));
			}
		}

		for (; index + lanes <= length; index += lanes)
		{
			if (const std::uint64_t matches = L::mask(L::equal(L::load(haystack + index), target)))
			{
				return index + lowest_lane<L>(matches);
			}
		}

		if (index < length)
		{
			// One overlapping load covers the tail. Length alone says which lanes to drop.
			const std::size_t start		= length - lanes;
			const std::uint64_t matches = L::mask(L::equal(L::load(haystack + start), target)) >> ((lanes - (length % lanes)) * L::bits);
			if (matches != 0)
			{
				return index + lowest_lane<L>(matches);
			}
		}

		return npos;
	}

	// Requires length >= L::count.
	template <typename L>
	[[nodiscard]] std::size_t rfind_byte_simd(const char * haystack, std::size_t length, char needle) AZO_NOEXCEPT
	{
		constexpr std::size_t lanes	   = L::count;
		const typename L::lanes target = L::splat(needle);
		std::size_t end				   = length;
		for (; end >= 4 * lanes; end -= 4 * lanes)
		{
			const char * block			   = haystack + end - (4 * lanes);
			const typename L::lanes first  = L::equal(L::load(block), target);
			const typename L::lanes second = L::equal(L::load(block + lanes), target);
			const typename L::lanes third  = L::equal(L::load(block + (2 * lanes)), target);
			const typename L::lanes fourth = L::equal(L::load(block + (3 * lanes)), target);
			if (L::mask(L::either(L::either(first, second), L::either(third, fourth))) != 0)
			{
				const std::size_t base = end - (4 * lanes);
				if (const std::uint64_t matches = L::mask(fourth))
				{
					return base + (3 * lanes) + highest_lane<L>(matches);
				}

				if (const std::uint64_t matches = L::mask(third))
				{
					return base + (2 * lanes) + highest_lane<L>(matches);
				}

				if (const std::uint64_t matches = L::mask(second))
				{
					return base + lanes + highest_lane<L>(matches);
				}

				return base + highest_lane<L>(L::mask(first));
			}
		}

		for (; end >= lanes; end -= lanes)
		{
			if (const std::uint64_t matches = L::mask(L::equal(L::load(haystack + end - lanes), target)))
			{
				return end - lanes + highest_lane<L>(matches);
			}
		}

		if (end > 0)
		{
			if (const std::uint64_t matches = keep_low_lanes<L>(L::mask(L::equal(L::load(haystack), target)), end))
			{
				return highest_lane<L>(matches);
			}
		}

		return npos;
	}

	// A block reads up to base + needleLength + L::count - 2. The loop bounds keep that in range.
	template <typename L, bool ProbeMiddle>
	[[nodiscard]] std::size_t find_simd(const char * haystack, std::size_t length, const char * needle, std::size_t needleLength) AZO_NOEXCEPT
	{
		constexpr std::size_t lanes	   = L::count;
		const probe_offsets probes	   = pick_probes(needle, needleLength);
		const typename L::lanes first  = L::splat(azo::unchecked_access(needle, probes.first));
		const typename L::lanes middle = L::splat(azo::unchecked_access(needle, probes.middle));
		const typename L::lanes last   = L::splat(azo::unchecked_access(needle, probes.last));
		const auto probe			   = [&](std::size_t base)
		{
			const char * block			 = haystack + base;
			const typename L::lanes ends = L::both(L::equal(L::load(block + probes.first), first), L::equal(L::load(block + probes.last), last));
			if constexpr (ProbeMiddle)
			{
				return L::both(ends, L::equal(L::load(block + probes.middle), middle));
			}
			else
			{
				return ends;
			}
		};

		const auto verify = [&](std::size_t base, std::uint64_t matches)
		{
			while (matches != 0)
			{
				const std::size_t candidate = base + lowest_lane<L>(matches);
				if (std::memcmp(haystack + candidate, needle, needleLength) == 0)
				{
					return candidate;
				}

				matches &= matches - 1;
			}

			return npos;
		};

		std::size_t index = 0;
		for (; index + needleLength + (2 * lanes) - 1 <= length; index += 2 * lanes)
		{
			const typename L::lanes low	 = probe(index);
			const typename L::lanes high = probe(index + lanes);
			if (L::mask(L::either(low, high)) == 0)
			{
				continue;
			}

			if (const std::size_t found = verify(index, L::mask(low)); found != npos)
			{
				return found;
			}

			if (const std::size_t found = verify(index + lanes, L::mask(high)); found != npos)
			{
				return found;
			}
		}

		for (; index + needleLength + lanes - 1 <= length; index += lanes)
		{
			if (const std::size_t found = verify(index, L::mask(probe(index))); found != npos)
			{
				return found;
			}
		}

		for (; index + needleLength <= length; ++index)
		{
			const char * candidate = haystack + index;
			if (azo::unchecked_access(candidate, probes.first) == azo::unchecked_access(needle, probes.first) &&
				azo::unchecked_access(candidate, probes.last) == azo::unchecked_access(needle, probes.last) &&
				std::memcmp(candidate, needle, needleLength) == 0)
			{
				return index;
			}
		}

		return npos;
	}

	template <typename L>
	[[nodiscard]] std::size_t rfind_simd(const char * haystack, std::size_t length, const char * needle, std::size_t needleLength) AZO_NOEXCEPT
	{
		constexpr std::size_t lanes	   = L::count;
		const probe_offsets probes	   = pick_probes(needle, needleLength);
		const typename L::lanes first  = L::splat(azo::unchecked_access(needle, probes.first));
		const typename L::lanes middle = L::splat(azo::unchecked_access(needle, probes.middle));
		const typename L::lanes last   = L::splat(azo::unchecked_access(needle, probes.last));

		// Candidates below remaining are still unchecked.
		std::size_t remaining = length - needleLength + 1;
		for (; remaining >= lanes; remaining -= lanes)
		{
			const std::size_t base = remaining - lanes;
			const char * block	   = haystack + base;
			std::uint64_t matches  = L::mask(L::both(L::both(L::equal(L::load(block + probes.first), first), L::equal(L::load(block + probes.middle), middle)),
				L::equal(L::load(block + probes.last), last)));
			while (matches != 0)
			{
				const std::size_t candidate = base + highest_lane<L>(matches);
				if (std::memcmp(haystack + candidate, needle, needleLength) == 0)
				{
					return candidate;
				}

				matches = drop_highest(matches);
			}
		}

		while (remaining > 0)
		{
			const char * candidate = haystack + --remaining;
			if (azo::unchecked_access(candidate, probes.first) == azo::unchecked_access(needle, probes.first) &&
				azo::unchecked_access(candidate, probes.last) == azo::unchecked_access(needle, probes.last) &&
				std::memcmp(candidate, needle, needleLength) == 0)
			{
				return remaining;
			}
		}

		return npos;
	}

	// Requires length >= L::count.
	template <typename L>
	[[nodiscard]] std::size_t find_in_set_simd(const char * haystack, std::size_t length, const byte_set & set, bool wanted) AZO_NOEXCEPT
	{
		constexpr std::size_t lanes = L::count;
		const auto table			= L::load_set(set);
		// Flipping the mask once per block keeps the wanted test out of the vector loop.
		const std::uint64_t flip = wanted ? 0 : L::all;
		const auto hits			 = [&](const char * block)
		{
			return L::mask(L::in_set(L::load(block), table)) ^ flip;
		};

		std::size_t index = 0;
		for (; index + lanes <= length; index += lanes)
		{
			if (const std::uint64_t matches = hits(haystack + index))
			{
				return index + lowest_lane<L>(matches);
			}
		}

		if (index < length)
		{
			// One overlapping load covers the tail. Length alone says which lanes to drop.
			const std::size_t start = length - lanes;
			if (const std::uint64_t matches = hits(haystack + start) >> ((lanes - (length % lanes)) * L::bits))
			{
				return index + lowest_lane<L>(matches);
			}
		}

		return npos;
	}

	// Requires length >= L::count.
	template <typename L>
	[[nodiscard]] std::size_t rfind_in_set_simd(const char * haystack, std::size_t length, const byte_set & set, bool wanted) AZO_NOEXCEPT
	{
		constexpr std::size_t lanes = L::count;
		const auto table			= L::load_set(set);
		// Flipping the mask once per block keeps the wanted test out of the vector loop.
		const std::uint64_t flip = wanted ? 0 : L::all;
		const auto hits			 = [&](const char * block)
		{
			return L::mask(L::in_set(L::load(block), table)) ^ flip;
		};

		std::size_t end = length;
		for (; end >= lanes; end -= lanes)
		{
			if (const std::uint64_t matches = hits(haystack + end - lanes))
			{
				return end - lanes + highest_lane<L>(matches);
			}
		}

		if (end > 0)
		{
			if (const std::uint64_t matches = keep_low_lanes<L>(hits(haystack), end))
			{
				return highest_lane<L>(matches);
			}
		}

		return npos;
	}
#endif

	[[nodiscard]] constexpr std::size_t find_byte(const char * haystack, std::size_t length, char needle) AZO_NOEXCEPT
	{
#if AZOTH_STRING_FIND_SIMD
		if !consteval
		{
			if (length >= wide_lanes::count)
			{
				return find_byte_simd<wide_lanes>(haystack, length, needle);
			}
	#if AZOTH_STRING_FIND_NARROW
			if (length >= narrow_lanes::count)
			{
				return find_byte_simd<narrow_lanes>(haystack, length, needle);
			}
	#endif
		}
#endif
		for (std::size_t index = 0; index < length; ++index)
		{
			if (azo::unchecked_access(haystack, index) == needle)
			{
				return index;
			}
		}
		return npos;
	}

	[[nodiscard]] constexpr std::size_t rfind_byte(const char * haystack, std::size_t length, char needle) AZO_NOEXCEPT
	{
#if AZOTH_STRING_FIND_SIMD
		if !consteval
		{
			if (length >= wide_lanes::count)
			{
				return rfind_byte_simd<wide_lanes>(haystack, length, needle);
			}
	#if AZOTH_STRING_FIND_NARROW
			if (length >= narrow_lanes::count)
			{
				return rfind_byte_simd<narrow_lanes>(haystack, length, needle);
			}
	#endif
		}
#endif
		while (length > 0)
		{
			if (azo::unchecked_access(haystack, --length) == needle)
			{
				return length;
			}
		}

		return npos;
	}

	[[nodiscard]] constexpr std::size_t find(const char * haystack, std::size_t length, const char * needle, std::size_t needleLength) AZO_NOEXCEPT
	{
		if (needleLength == 0)
		{
			return 0;
		}

		if (needleLength > length)
		{
			return npos;
		}

		if (needleLength == 1)
		{
			return find_byte(haystack, length, *needle);
		}
#if AZOTH_STRING_FIND_SIMD
		if !consteval
		{
	#if AZOTH_STRING_FIND_NARROW
			if (length - needleLength + 1 < 2 * wide_lanes::count)
			{
				return needleLength == 2 ? find_simd<narrow_lanes, false>(haystack, length, needle, needleLength)
										 : find_simd<narrow_lanes, true>(haystack, length, needle, needleLength);
			}
	#endif
			return needleLength == 2 ? find_simd<wide_lanes, false>(haystack, length, needle, needleLength)
									 : find_simd<wide_lanes, true>(haystack, length, needle, needleLength);
		}
#endif
		return std::string_view(haystack, length).find(std::string_view(needle, needleLength));
	}

	[[nodiscard]] constexpr std::size_t rfind(const char * haystack, std::size_t length, const char * needle, std::size_t needleLength) AZO_NOEXCEPT
	{
		if (needleLength == 0)
		{
			return length;
		}

		if (needleLength > length)
		{
			return npos;
		}

		if (needleLength == 1)
		{
			return rfind_byte(haystack, length, *needle);
		}
#if AZOTH_STRING_FIND_SIMD
		if !consteval
		{
	#if AZOTH_STRING_FIND_NARROW
			if (length - needleLength + 1 < 2 * wide_lanes::count)
			{
				return rfind_simd<narrow_lanes>(haystack, length, needle, needleLength);
			}
	#endif
			return rfind_simd<wide_lanes>(haystack, length, needle, needleLength);
		}
#endif
		return std::string_view(haystack, length).rfind(std::string_view(needle, needleLength));
	}

	// Returns the first index whose membership in the set equals wanted.
	[[nodiscard]] constexpr std::size_t find_in_set(const char * haystack, std::size_t length, const byte_set & set, bool wanted) AZO_NOEXCEPT
	{
#if AZOTH_STRING_FIND_SIMD
		if !consteval
		{
			if (length >= wide_lanes::count)
			{
				return find_in_set_simd<wide_lanes>(haystack, length, set, wanted);
			}
	#if AZOTH_STRING_FIND_NARROW
			if (length >= narrow_lanes::count)
			{
				return find_in_set_simd<narrow_lanes>(haystack, length, set, wanted);
			}
	#endif
		}
#endif
		for (std::size_t index = 0; index < length; ++index)
		{
			if (set.contains(azo::unchecked_access(haystack, index)) == wanted)
			{
				return index;
			}
		}

		return npos;
	}

	[[nodiscard]] constexpr std::size_t rfind_in_set(const char * haystack, std::size_t length, const byte_set & set, bool wanted) AZO_NOEXCEPT
	{
#if AZOTH_STRING_FIND_SIMD
		if !consteval
		{
			if (length >= wide_lanes::count)
			{
				return rfind_in_set_simd<wide_lanes>(haystack, length, set, wanted);
			}
	#if AZOTH_STRING_FIND_NARROW
			if (length >= narrow_lanes::count)
			{
				return rfind_in_set_simd<narrow_lanes>(haystack, length, set, wanted);
			}
	#endif
		}
#endif
		while (length > 0)
		{
			if (set.contains(azo::unchecked_access(haystack, --length)) == wanted)
			{
				return length;
			}
		}

		return npos;
	}
} // namespace azo::detail_stl::string_find

#undef AZOTH_STRING_FIND_SIMD
#undef AZOTH_STRING_FIND_NARROW
// NOLINTEND(*-pro-bounds-pointer-arithmetic,*-pro-type-reinterpret-cast)
