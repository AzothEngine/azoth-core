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

#include "azoth/base/attr/force_inline.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/handle.hpp"
#include "azoth/core/stl/vector.hpp"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace azo
{
	/**
	 * \brief Generational slot storage addressed by handles.
	 */
	template <class Tag, class Payload>
	class slot_map final
	{
	public:
		using handle_type = handle<Tag>;

		slot_map() = default;

		explicit slot_map(const std::uint32_t baseGeneration) AZO_NOEXCEPT : m_baseGeneration(baseGeneration) {}

		/**
		 * \brief Returns a live handle. Reuses a free retired slot or grows.
		 */
		[[nodiscard]] handle_type store(Payload payload)
		{
			if (!m_free.empty())
			{
				const std::uint32_t index = m_free.back();
				m_free.pop_back();

				slot_type & slot				  = at(m_slots, index);
				[[maybe_unused]] Payload released = std::exchange(slot.payload, std::move(payload));
				slot.live						  = true;

				return handle_type{
					.index		= index,
					.generation = slot.generation,
				};
			}

			const auto index = static_cast<std::uint32_t>(m_slots.size());
			m_slots.push_back(slot_type{
				.generation = m_baseGeneration,
				.live		= true,
				.payload	= std::move(payload),
			});

			// A valid retire adds each slot once. One reserved entry per slot keeps it allocation free.
			m_free.reserve(m_slots.size());

			return handle_type{
				.index		= index,
				.generation = m_baseGeneration,
			};
		}

		/**
		 * \brief Returns the payload or null if out of bounds. validate also rejects stale or retired handles.
		 */
		[[nodiscard]] AZO_FORCE_INLINE Payload * resolve(handle_type handle, bool validate) AZO_NOEXCEPT
		{
			if (handle.index >= m_slots.size())
			{
				return nullptr;
			}

			slot_type & slot = at(m_slots, handle.index);
			if (validate && (!slot.live || slot.generation != handle.generation))
			{
				return nullptr;
			}

			return &slot.payload;
		}

		[[nodiscard]] AZO_FORCE_INLINE const Payload * resolve(handle_type handle, bool validate) const AZO_NOEXCEPT
		{
			if (handle.index >= m_slots.size())
			{
				return nullptr;
			}

			const slot_type & slot = at(m_slots, handle.index);
			if (validate && (!slot.live || slot.generation != handle.generation))
			{
				return nullptr;
			}

			return &slot.payload;
		}

		/**
		 * \brief Marks the slot dead and advances its generation. Returns false with no change if out of bounds or (with validate) stale or retired.
		 */
		[[nodiscard]] bool retire(handle_type handle, bool validate) AZO_NOEXCEPT
		{
			if (handle.index >= m_slots.size())
			{
				return false;
			}

			slot_type & slot = at(m_slots, handle.index);
			if (validate && (!slot.live || slot.generation != handle.generation))
			{
				return false;
			}

			[[maybe_unused]] Payload released = std::exchange(slot.payload, Payload{});
			slot.live						  = false;
			++slot.generation;
			m_free.push_back(handle.index);

			return true;
		}

		template <class Fn>
		void for_each_live(Fn fn)
		{
			for (slot_type & slot : m_slots)
			{
				if (slot.live)
				{
					fn(slot.payload);
				}
			}
		}

		void reset() AZO_NOEXCEPT
		{
			[[maybe_unused]] azo::vector<slot_type> released = std::exchange(m_slots, {});
			m_free.clear();
		}

		[[nodiscard]] std::size_t live_count() const AZO_NOEXCEPT
		{
			std::size_t count = 0;
			for (const slot_type & slot : m_slots)
			{
				if (slot.live)
				{
					++count;
				}
			}

			return count;
		}

	private:
		struct slot_type final
		{
			std::uint32_t generation = 0;
			bool live				 = false;
			Payload payload{};
		};

		azo::vector<slot_type> m_slots;
		azo::vector<std::uint32_t> m_free;
		std::uint32_t m_baseGeneration = 1;
	};
} // namespace azo
