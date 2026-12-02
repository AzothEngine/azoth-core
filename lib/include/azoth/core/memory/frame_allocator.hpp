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

#include "azoth/base/attr/visible_type.hpp"
#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/memory/linear_arena.hpp"
#include "azoth/core/stl/array.hpp"
#include "azoth/core/stl/memory_resource.hpp"

#include <cstddef>
#include <cstdio>
#include <optional>

namespace azo
{
	/**
	 * \brief Allocations last until their frame slot is reused, which must wait for all CPU and GPU access to finish.
	 */
	template <unsigned MaxFrameCount>
	class AZO_ATTR_VISIBLE_TYPE frame_allocator final : public memory_resource
	{
		static_assert(MaxFrameCount >= 1, "frame_allocator requires at least one frame");

	public:
		struct block_size
		{
			std::size_t value;
		};

		/**
		 * \brief Reports each slot to its own profiler pool unless profileName is null. No other live allocator may share the name.
		 */
		explicit frame_allocator(
			unsigned frameCount, std::size_t bytesPerFrame, std::size_t baseAlignment = alignof(std::max_align_t), const char * profileName = nullptr)
			: m_bytesPerFrame(bytesPerFrame),
			  m_alignment(baseAlignment)
		{
			AZO_ENFORCE(frameCount >= 1 && frameCount <= MaxFrameCount, "frame_allocator frameCount out of range", frameCount, MaxFrameCount);
			AZO_ENFORCE(bytesPerFrame > 0, "frame_allocator bytesPerFrame must be non-zero", bytesPerFrame);
			AZO_ENFORCE((baseAlignment & (baseAlignment - 1)) == 0, "frame_allocator base alignment must be a power of two", baseAlignment);
			for (unsigned frame = 0; frame < frameCount; ++frame)
			{
				at(m_arenas, frame).emplace(bytesPerFrame, baseAlignment, slotProfilePool(frame, profileName));
			}

			m_frameCount = frameCount;
		}

		frame_allocator(frame_allocator const &)			 = delete;
		frame_allocator & operator=(frame_allocator const &) = delete;

		frame_allocator(frame_allocator &&)				= delete;
		frame_allocator & operator=(frame_allocator &&) = delete;

		~frame_allocator() = default;

		/**
		 * \brief Advances to the next slot and resets it for reuse.
		 */
		void begin_frame()
		{
			m_currentFrame = (m_currentFrame + 1) % frame_count();
			currentArena().reset();
		}

		// NOLINTBEGIN(*-template-virtual-member-function): both bodies are valid for every MaxFrameCount.
		[[nodiscard]] void * allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) AZO_NOEXCEPT override
		{
			AZO_ENFORCE((alignment & (alignment - 1)) == 0, "frame_allocator::allocate alignment must be a power of two", alignment);
			AZO_ENFORCE(alignment <= m_alignment, "frame_allocator::allocate alignment must be <= base alignment", alignment, m_alignment);

			void * ptr = currentArena().allocate(size, alignment);
			AZO_ENFORCE(ptr != nullptr, "frame_allocator::allocate out of memory", size, alignment, m_bytesPerFrame, m_currentFrame);

			return ptr;
		}

		void deallocate(void * /*pointer*/, std::size_t /*size*/, std::size_t /*alignment*/) AZO_NOEXCEPT override {}

		// NOLINTEND(*-template-virtual-member-function)

		/**
		 * \brief Constructs in the current slot. Reset does not run the destructor.
		 */
		template <typename T, typename... Args>
		[[nodiscard]] T * make(Args &&... args)
		{
			return currentArena().template make<T>(AZO_FWD(args)...);
		}

		/**
		 * \brief Reserves storage for count elements without running their constructors.
		 */
		template <typename T>
		[[nodiscard]] T * allocate_array(std::size_t count)
		{
			return currentArena().template allocate_array<T>(count);
		}

		[[nodiscard]] std::size_t bytes_per_frame() const AZO_NOEXCEPT
		{
			return m_bytesPerFrame;
		}

		[[nodiscard]] std::size_t used_this_frame() const AZO_NOEXCEPT
		{
			return currentArena().used();
		}

		[[nodiscard]] std::size_t remaining_this_frame() const AZO_NOEXCEPT
		{
			return currentArena().remaining();
		}

		[[nodiscard]] unsigned current_frame_index() const AZO_NOEXCEPT
		{
			return m_currentFrame;
		}

		void trace_usage(const char * name) const AZO_NOEXCEPT
		{
			currentArena().trace_usage(name);
		}

		[[nodiscard]] unsigned frame_count() const AZO_NOEXCEPT
		{
			return m_frameCount;
		}

	private:
		// Each slot resets on its own and needs its own profiler pool.
		[[nodiscard]] const char * slotProfilePool([[maybe_unused]] unsigned frame, [[maybe_unused]] const char * profileName) AZO_NOEXCEPT
		{
#ifdef AZOTH_CONFIG_ENABLE_TRACY
			if (profileName != nullptr)
			{
				auto & pool = at(m_profilePools, frame);
				std::snprintf(pool.data(), pool.size(), "%s %u", profileName, frame);

				return pool.data();
			}
#endif

			return nullptr;
		}

		[[nodiscard]] linear_arena & currentArena() AZO_NOEXCEPT
		{
			// NOLINTNEXTLINE(bugprone-unchecked-optional-access). The constructor emplaces every frame below m_frameCount.
			return *at(m_arenas, m_currentFrame);
		}

		[[nodiscard]] linear_arena const & currentArena() const AZO_NOEXCEPT
		{
			// NOLINTNEXTLINE(bugprone-unchecked-optional-access). The constructor emplaces every frame below m_frameCount.
			return *at(m_arenas, m_currentFrame);
		}

#ifdef AZOTH_CONFIG_ENABLE_TRACY
		azo::array<azo::array<char, 64>, MaxFrameCount> m_profilePools{};
#endif
		azo::array<std::optional<linear_arena>, MaxFrameCount> m_arenas;
		unsigned m_frameCount{ 0 };
		std::size_t m_bytesPerFrame{ 0 };
		std::size_t m_alignment{ alignof(std::max_align_t) };
		unsigned m_currentFrame{ 0 };
	};
} // namespace azo
