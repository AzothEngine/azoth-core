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

#include "azoth/core/stl/hazard_pointer.hpp"

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/array.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <span>
#include <utility>

namespace azo
{
	namespace detail_hazard_pointer
	{
		namespace
		{
			constexpr std::ptrdiff_t RetireThreshold  = 1000;
			constexpr std::ptrdiff_t RecordMultiplier = 2;
			constexpr std::size_t ScanChunk			  = 64;

			constinit std::atomic<record *> g_Records{ nullptr };
			constinit std::atomic<std::ptrdiff_t> g_RecordCount{ 0 };
			constinit std::atomic<retired_object *> g_Retired{ nullptr };
			constinit std::atomic<std::ptrdiff_t> g_RetiredCount{ 0 };

			// Atomic because a fiber that migrates inside a deleter lowers it from another thread.
			thread_local constinit std::atomic t_DeleterDepth{ 0 };
			thread_local constinit bool t_PassDeferred = false;

			void push_retired(retired_object * first, retired_object * last) AZO_NOEXCEPT
			{
				retired_object * head = g_Retired.load(std::memory_order_relaxed);
				do
				{
					last->retired_next = head;
				} while (!g_Retired.compare_exchange_weak(head, first, std::memory_order_release, std::memory_order_relaxed));
			}

			[[nodiscard]] std::ptrdiff_t retire_threshold() AZO_NOEXCEPT
			{
				return std::max(RetireThreshold, RecordMultiplier * g_RecordCount.load(std::memory_order_relaxed));
			}

			std::ptrdiff_t reclaim_retired() AZO_NOEXCEPT
			{
				retired_object * candidates = g_Retired.exchange(nullptr, std::memory_order_acquire);
				if (candidates == nullptr)
				{
					return 0;
				}

				std::ptrdiff_t taken = 0;
				for (const retired_object * cursor = candidates; cursor != nullptr; cursor = cursor->retired_next)
				{
					++taken;
				}

				g_RetiredCount.fetch_sub(taken, std::memory_order_relaxed);

				// Pairs with the fence in hazard_pointer::try_protect.
				std::atomic_thread_fence(std::memory_order_seq_cst);

				retired_object * kept	  = nullptr;
				retired_object * keptTail = nullptr;
				std::ptrdiff_t keptCount  = 0;
				azo::array<const retired_object *, ScanChunk> hazards{};
				const record * slot = g_Records.load(std::memory_order_acquire);
				while (slot != nullptr && candidates != nullptr)
				{
					std::size_t count = 0;
					for (; slot != nullptr && count < hazards.size(); slot = slot->next)
					{
						if (const retired_object * hazard = slot->hazard.load(std::memory_order_acquire); hazard != nullptr)
						{
							azo::at(hazards, count++) = hazard;
						}
					}

					const std::span snapshot{ hazards.data(), count };
					std::ranges::sort(snapshot);

					retired_object ** link = &candidates;
					while (*link != nullptr)
					{
						retired_object * object = *link;
						if (std::ranges::binary_search(snapshot, static_cast<const retired_object *>(object)))
						{
							*link				 = object->retired_next;
							object->retired_next = kept;
							if (kept == nullptr)
							{
								keptTail = object;
							}

							kept = object;
							++keptCount;
						}
						else
						{
							link = &object->retired_next;
						}
					}
				}

				if (kept != nullptr)
				{
					g_RetiredCount.fetch_add(keptCount, std::memory_order_relaxed);
					push_retired(kept, keptTail);
				}

				std::atomic<int> & depth = t_DeleterDepth;
				depth.fetch_add(1, std::memory_order_relaxed);

				std::ptrdiff_t reclaimed = 0;
				while (candidates != nullptr)
				{
					retired_object * next = candidates->retired_next;
					candidates->retired_reclaim(candidates);
					candidates = next;
					++reclaimed;
				}

				depth.fetch_sub(1, std::memory_order_relaxed);

				return reclaimed;
			}

			[[nodiscard]] bool defer_inside_deleter() AZO_NOEXCEPT
			{
				if (t_DeleterDepth.load(std::memory_order_relaxed) == 0)
				{
					return false;
				}

				t_PassDeferred = true;

				return true;
			}

			void drain() AZO_NOEXCEPT
			{
				if (defer_inside_deleter())
				{
					return;
				}

				while (reclaim_retired() != 0)
				{
				}

				t_PassDeferred = false;
			}
		} // namespace

		retired_object::retired_object(const retired_object & /*other*/) AZO_NOEXCEPT {}

		retired_object::retired_object(retired_object && /*other*/) AZO_NOEXCEPT {}

		// NOLINTNEXTLINE(bugprone-unhandled-self-assignment): assignment never touches the bookkeeping.
		retired_object & retired_object::operator=(const retired_object & /*other*/) AZO_NOEXCEPT
		{
			return *this;
		}

		retired_object & retired_object::operator=(retired_object && /*other*/) AZO_NOEXCEPT
		{
			return *this;
		}

		record * acquire_record()
		{
			for (record * slot = g_Records.load(std::memory_order_acquire); slot != nullptr; slot = slot->next)
			{
				bool expected = false;
				if (!slot->active.load(std::memory_order_relaxed) &&
					slot->active.compare_exchange_strong(expected, true, std::memory_order_acquire, std::memory_order_relaxed))
				{
					return slot;
				}
			}

			auto * fresh = new record(); // NOLINT(*-owning-memory): records live for the rest of the process.
			fresh->active.store(true, std::memory_order_relaxed);
			record * head = g_Records.load(std::memory_order_relaxed);

			do
			{
				fresh->next = head;
			} while (!g_Records.compare_exchange_weak(head, fresh, std::memory_order_release, std::memory_order_relaxed));

			g_RecordCount.fetch_add(1, std::memory_order_relaxed);

			return fresh;
		}

		void release_record(record * owned) AZO_NOEXCEPT
		{
			owned->hazard.store(nullptr, std::memory_order_release);
			owned->active.store(false, std::memory_order_release);
		}

		void retire(retired_object * object) AZO_NOEXCEPT
		{
			push_retired(object, object);

			if (g_RetiredCount.fetch_add(1, std::memory_order_relaxed) + 1 < retire_threshold())
			{
				return;
			}

			if (defer_inside_deleter())
			{
				return;
			}

			do
			{
				t_PassDeferred = false;
				reclaim_retired();
			} while (t_PassDeferred);
		}
	} // namespace detail_hazard_pointer

	hazard_pointer::hazard_pointer(hazard_pointer && other) AZO_NOEXCEPT : m_record(std::exchange(other.m_record, nullptr)) {}

	hazard_pointer & hazard_pointer::operator=(hazard_pointer && other) AZO_NOEXCEPT
	{
		if (this != &other)
		{
			if (m_record != nullptr)
			{
				detail_hazard_pointer::release_record(m_record);
			}

			m_record = std::exchange(other.m_record, nullptr);
		}

		return *this;
	}

	hazard_pointer::~hazard_pointer()
	{
		if (m_record != nullptr)
		{
			detail_hazard_pointer::release_record(m_record);
		}
	}

	bool hazard_pointer::empty() const AZO_NOEXCEPT
	{
		return m_record == nullptr;
	}

	void hazard_pointer::swap(hazard_pointer & other) AZO_NOEXCEPT
	{
		std::swap(m_record, other.m_record);
	}

	hazard_pointer::hazard_pointer(detail_hazard_pointer::record * owned) AZO_NOEXCEPT : m_record(owned) {}

	hazard_pointer make_hazard_pointer()
	{
		return hazard_pointer(detail_hazard_pointer::acquire_record());
	}

	void swap(hazard_pointer & a, hazard_pointer & b) AZO_NOEXCEPT
	{
		a.swap(b);
	}

	void hazard_pointer_reclaim() AZO_NOEXCEPT
	{
		detail_hazard_pointer::drain();
	}
} // namespace azo
