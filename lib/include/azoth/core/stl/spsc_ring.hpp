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

#include "azoth/base/config/interference.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/stl/bits.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace azo
{
	/**
	 * \brief Variable-length records. One producer calls reserve/commit and one consumer calls begin_read/end_read.
	 */
	class AZO_CORE_API spsc_byte_ring // NOLINT(clang-analyzer-optin.performance.Padding): separates producer and consumer cache lines.
	{
	public:
		/**
		 * \brief Allocates capacityBytes rounded up to a power of two (at least 64 bytes).
		 */
		explicit spsc_byte_ring(std::size_t capacityBytes);
		~spsc_byte_ring();

		spsc_byte_ring(const spsc_byte_ring &)			   = delete;
		spsc_byte_ring & operator=(const spsc_byte_ring &) = delete;
		spsc_byte_ring(spsc_byte_ring &&)				   = delete;
		spsc_byte_ring & operator=(spsc_byte_ring &&)	   = delete;

		/**
		 * \brief Producer reserves payloadBytes and gets null if full or too large. Commit once on success.
		 */
		[[nodiscard]] std::byte * reserve(const std::uint32_t payloadBytes) AZO_NOEXCEPT
		{
			const std::size_t total = align_up(HeaderBytes + payloadBytes, Align);
			if (total + Align > m_capacity) // Leave room for the wrap marker.
			{
				return nullptr;
			}

			const std::uint64_t writeSeq = m_writePos;
			const std::size_t writeIdx	 = static_cast<std::size_t>(writeSeq) & m_mask;
			const std::size_t spaceToEnd = m_capacity - writeIdx;
			const std::size_t padding	 = total > spaceToEnd ? spaceToEnd : 0;
			const std::size_t needed	 = padding + total;

			// Refresh the cached read position only when the ring looks full.
			if (m_capacity - static_cast<std::size_t>(writeSeq - m_readSeqCache) < needed)
			{
				m_readSeqCache = m_readSeq.load(std::memory_order_acquire);
				if (m_capacity - static_cast<std::size_t>(writeSeq - m_readSeqCache) < needed)
				{
					return nullptr;
				}
			}

			if (padding != 0)
			{
				writeHeader(writeIdx, WrapMarker);
			}

			const std::size_t recordIdx = (static_cast<std::size_t>(writeSeq) + padding) & m_mask;
			writeHeader(recordIdx, payloadBytes);
			m_pendingWritePos = writeSeq + needed;

			return std::span{ m_buffer, m_capacity }.subspan(recordIdx + HeaderBytes, payloadBytes).data();
		}

		/**
		 * \brief Publishes the payload of the last reserve.
		 */
		void commit() AZO_NOEXCEPT
		{
			m_writePos = m_pendingWritePos;
			m_writeSeq.store(m_writePos, std::memory_order_release);
		}

		/**
		 * \brief Returns the next payload or null data if there is none. Call end_read once per record (even zero-byte).
		 */
		[[nodiscard]] std::span<const std::byte> begin_read() AZO_NOEXCEPT
		{
			const std::uint64_t readSeq = m_readPos;
			if (readSeq == m_writeSeqCache)
			{
				m_writeSeqCache = m_writeSeq.load(std::memory_order_acquire);
				if (readSeq == m_writeSeqCache)
				{
					m_readTotal = 0;
					return {};
				}
			}

			std::size_t readIdx		 = static_cast<std::size_t>(readSeq) & m_mask;
			std::uint32_t size		 = readHeader(readIdx);
			std::size_t skippedBytes = 0;
			if (size == WrapMarker)
			{
				// The producer skipped the tail so the record starts at offset zero.
				skippedBytes = m_capacity - readIdx;
				readIdx		 = 0;
				size		 = readHeader(readIdx);
			}

			m_readTotal = skippedBytes + align_up(HeaderBytes + size, Align);

			return std::span{ m_buffer, m_capacity }.subspan(readIdx + HeaderBytes, size);
		}

		/**
		 * \brief Releases the last record.
		 */
		void end_read() AZO_NOEXCEPT
		{
			if (m_readTotal == 0)
			{
				return;
			}

			m_readPos += m_readTotal;
			m_readTotal = 0;
			m_readSeq.store(m_readPos, std::memory_order_release);
		}

		[[nodiscard]] std::size_t capacity() const AZO_NOEXCEPT;

	private:
		// Wrap markers keep records contiguous (Daugaard).
		// https://daugaard.org/blog/writing-a-fast-and-versatile-spsc-ring-buffer/
		static constexpr std::uint32_t WrapMarker = 0xFFFFFFFFu;
		static constexpr std::size_t HeaderBytes  = sizeof(std::uint32_t);
		static constexpr std::size_t Align		  = 8;

		static std::size_t roundUpPow2(std::size_t value);

		void writeHeader(std::size_t index, std::uint32_t value) const AZO_NOEXCEPT
		{
			std::memcpy(std::span{ m_buffer, m_capacity }.subspan(index, HeaderBytes).data(), &value, sizeof(value));
		}

		std::uint32_t readHeader(std::size_t index) const AZO_NOEXCEPT
		{
			std::uint32_t value = 0;
			std::memcpy(&value, std::span{ m_buffer, m_capacity }.subspan(index, HeaderBytes).data(), sizeof(value));

			return value;
		}

		static constexpr std::size_t CacheLine = DestructiveInterferenceSize;

		std::size_t m_capacity = 0; // Power of two.
		std::size_t m_mask	   = 0;
		std::byte * m_buffer   = nullptr;

		// Separate cache lines and cached positions follow Rigtorp's SPSC design.
		// https://github.com/rigtorp/SPSCQueue
		alignas(CacheLine) std::atomic<std::uint64_t> m_writeSeq{ 0 };

		// The producer owns this position and only stores to m_writeSeq.
		std::uint64_t m_writePos		= 0;
		std::uint64_t m_pendingWritePos = 0;
		std::uint64_t m_readSeqCache	= 0;

		// The consumer owns m_readPos and publishes it through m_readSeq.
		alignas(CacheLine) std::atomic<std::uint64_t> m_readSeq{ 0 };
		std::uint64_t m_readPos		  = 0;
		std::uint64_t m_writeSeqCache = 0;
		std::size_t m_readTotal		  = 0;
	};
} // namespace azo
