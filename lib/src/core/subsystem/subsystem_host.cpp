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

#include "azoth/core/subsystem/subsystem_host.hpp"

#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/bit_vector.hpp"
#include "azoth/core/stl/flat_hash_map.hpp"
#include "azoth/core/stl/vector.hpp"

#include <algorithm>
#include <cstddef>
#include <ranges>
#include <span>
#include <string_view>
#include <utility>

namespace azo
{
	namespace
	{
		using provider_map = azo::flat_hash_map<subsystem_service, azo::vector<std::size_t>>;

		provider_map collect_providers(const azo::vector<subsystem_desc> & registered)
		{
			provider_map providers;
			std::size_t index = 0;
			for (const subsystem_desc & desc : registered)
			{
				for (const subsystem_service service : desc.providedServices)
				{
					providers[service].push_back(index);
				}

				++index;
			}

			return providers;
		}

		bool every_requirement_has_provider(const azo::vector<subsystem_desc> & registered, const provider_map & providers)
		{
			return std::ranges::all_of(registered,
				[&providers](const subsystem_desc & desc)
				{
					return std::ranges::all_of(desc.requiredServices,
						[&providers](const subsystem_service service)
						{
							return providers.contains(service);
						});
				});
		}

		bool dependencies_placed(std::size_t index, const subsystem_desc & desc, const provider_map & providers, const azo::bit_vector & placed)
		{
			return std::ranges::all_of(desc.requiredServices,
				[&](const subsystem_service service)
				{
					// A subsystem that provides a service it also requires does not depend on itself.
					return std::ranges::all_of(providers.at(service),
						[&](const std::size_t dependency)
						{
							return dependency == index || placed.test(dependency);
						});
				});
		}
	} // namespace

	void subsystem_host::add(subsystem_desc desc)
	{
		m_registered.push_back(std::move(desc));
	}

	bool subsystem_host::resolve(azo::vector<std::size_t> & order)
	{
		AZO_PROFILE_ZONE("SubsystemHost::resolve");
		order.clear();
		const std::size_t count = m_registered.size();
		AZO_PROFILE_ZONE_VALUE(count);

		const provider_map providers = collect_providers(m_registered);

		if (!every_requirement_has_provider(m_registered, providers))
		{
			m_error = "a subsystem requires a service that no subsystem provides";
			return false;
		}

		// Restart the scan after each placement to break dependency ties in registration order.
		azo::bit_vector placed(count);
		order.reserve(count);
		while (order.size() < count)
		{
			bool progressed = false;
			for (std::size_t i = 0; i < count; ++i)
			{
				if (placed.test(i) || !dependencies_placed(i, at(m_registered, i), providers, placed))
				{
					continue;
				}

				placed.set(i);
				order.push_back(i);
				progressed = true;
				break;
			}

			if (!progressed)
			{
				m_error = "a dependency cycle prevents ordering the subsystems";
				return false;
			}
		}

		return true;
	}

	bool subsystem_host::start_all()
	{
		AZO_PROFILE_ZONE("SubsystemHost::start_all");
		AZO_PROFILE_SECTION_SETUP(AZO_PROFILE_CATEGORY_SUBSYSTEM, "Subsystems");
		m_error = nullptr;

		if (!m_started.empty())
		{
			// Repeated start_all must not double-initialize subsystems. shut_down_all permits a restart.
			return true;
		}

		azo::vector<std::size_t> order;
		if (!resolve(order))
		{
			return false;
		}

		m_started.clear();
		m_started.reserve(order.size());
		for (const std::size_t index : order)
		{
			subsystem_desc & desc = at(m_registered, index);
			bool ok				  = true;
			if (desc.start)
			{
				AZO_PROFILE_SECTION(AZO_PROFILE_CATEGORY_SUBSYSTEM, desc.name);
				AZO_PROFILE_ZONE("Subsystem start");
				AZO_PROFILE_ZONE_TEXT_F("%s", desc.name != nullptr ? desc.name : "unnamed");
				ok = desc.start();
			}

			if (!ok)
			{
				m_error = "a subsystem failed to start";
				AZO_PROFILE_MESSAGE_C("subsystem start failed, unwinding", 0xE0563Bu);

				// Stop successfully started subsystems in reverse order.
				for (const std::size_t index : std::views::reverse(m_started))
				{
					subsystem_desc & started = at(m_registered, index);
					if (started.stop)
					{
						AZO_PROFILE_ZONE("Subsystem stop");
						AZO_PROFILE_ZONE_TEXT_F("%s", started.name != nullptr ? started.name : "unnamed");
						started.stop();
					}
				}

				m_started.clear();
				return false;
			}

			m_started.push_back(index);
		}

		return true;
	}

	void subsystem_host::shut_down_all()
	{
		AZO_PROFILE_ZONE("SubsystemHost::shut_down_all");
		AZO_PROFILE_ZONE_VALUE(m_started.size());
		for (const std::size_t index : std::views::reverse(m_started))
		{
			subsystem_desc & desc = at(m_registered, index);
			if (desc.stop)
			{
				AZO_PROFILE_SECTION(AZO_PROFILE_CATEGORY_SUBSYSTEM, desc.name);
				AZO_PROFILE_ZONE("Subsystem stop");
				AZO_PROFILE_ZONE_TEXT_F("%s", desc.name != nullptr ? desc.name : "unnamed");
				desc.stop();
			}
		}

		m_started.clear();
	}

	std::size_t subsystem_host::registered_count() const AZO_NOEXCEPT
	{
		return m_registered.size();
	}

	std::size_t subsystem_host::started_count() const AZO_NOEXCEPT
	{
		return m_started.size();
	}

	const char * subsystem_host::last_error() const AZO_NOEXCEPT
	{
		return m_error;
	}

	std::span<const std::size_t> subsystem_host::start_order() const AZO_NOEXCEPT
	{
		return m_started;
	}

	std::size_t subsystem_host::count() const AZO_NOEXCEPT
	{
		return m_registered.size();
	}

	std::string_view subsystem_host::name_at(std::size_t index) const AZO_NOEXCEPT
	{
		return index < m_registered.size() && azo::at(m_registered, index).name != nullptr ? std::string_view(azo::at(m_registered, index).name)
																						   : std::string_view{};
	}

	bool subsystem_host::is_started(std::size_t index) const AZO_NOEXCEPT
	{
		return std::ranges::contains(m_started, index);
	}

} // namespace azo
