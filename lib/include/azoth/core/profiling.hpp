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

#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <array>

// Default callstack frames per tracked allocation.
#ifndef AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH
	#define AZOTH_CONFIG_TRACY_CALLSTACK_DEPTH 0
#endif

#ifdef AZOTH_CONFIG_ENABLE_TRACY

	#include "azoth/core/stl/hash.hpp"
	#include "azoth/core/export/api.hpp"

	#include <tracy/Tracy.hpp>

	#include <cstdint>
	#include <type_traits>

namespace azo::profiling
{
	AZO_CORE_API void enter_fiber(const char * name, std::int32_t group = 0);
	AZO_CORE_API void leave_fiber();
	AZO_CORE_API void ensure_fiber();
	[[nodiscard]] AZO_CORE_API const char * current_fiber_name() AZO_NOEXCEPT;
	[[nodiscard]] AZO_CORE_API const char * retain_fiber_name(std::uint64_t identity);

	/**
	 * \brief Returns one process-wide pointer per distinct text. Tracy keys memory pools by name pointer.
	 */
	[[nodiscard]] AZO_CORE_API const char * intern_pool_name(const char * name) AZO_NOEXCEPT;

	/**
	 * \brief Waits AZOTH_PROFILE_WAIT_FOR_CAPTURE seconds for a Tracy server. Returns whether one is attached.
	 */
	AZO_CORE_API bool await_capture() AZO_NOEXCEPT;

	/**
	 * \brief Checks finished at least once and returns false on timeout.
	 */
	[[nodiscard]] AZO_CORE_API bool poll_until(bool (*finished)() AZO_NOEXCEPT, std::uint32_t limitMilliseconds) AZO_NOEXCEPT;

	/**
	 * \brief Sets each color channel's high bit so name colors stay visible in Tracy.
	 */
	inline std::uint32_t hash_color(const char * name)
	{
		const std::uint32_t bits = hash::fnv1a32_hash(name);

		return 0x808080u | (bits & 0x7F7F7Fu);
	}

	inline const char * dynamic_zone_name(const char * name)
	{
		return name != nullptr ? name : "unnamed";
	}

	/**
	 * \brief Converts plot samples to float, double, or int64_t for Tracy.
	 */
	template <typename Value>
	constexpr auto plot_value(Value value) AZO_NOEXCEPT
	{
		if constexpr (std::is_same_v<Value, float>)
		{
			return value;
		}
		else if constexpr (std::is_floating_point_v<Value>)
		{
			return static_cast<double>(value);
		}
		else
		{
			return static_cast<std::int64_t>(value);
		}
	}

	class section_scope
	{
	public:
		section_scope(std::uint16_t category, const char * name) : m_id(tracy::Profiler::SectionEnter(category, "%s", dynamic_zone_name(name))) {}

		section_scope(section_scope const &)			 = delete;
		section_scope & operator=(section_scope const &) = delete;
		section_scope(section_scope &&)					 = delete;
		section_scope & operator=(section_scope &&)		 = delete;

		~section_scope()
		{
			tracy::Profiler::SectionLeave(m_id);
		}

	private:
		std::uint32_t m_id{};
	};
} // namespace azo::profiling

#endif

#if defined(AZOTH_CONFIG_ENABLE_TRACY) || (defined(AZOTH_CONFIG_ENABLE_APPLE_SIGNPOSTS) && defined(__APPLE__))
	#include <cstring>
#endif

// Needs clang's __builtin_os_log_format. JetBrains analyzers cannot evaluate the SDK's string static_assert.
#if defined(AZOTH_CONFIG_ENABLE_APPLE_SIGNPOSTS) && defined(__APPLE__) && defined(__clang__) && !defined(__RESHARPER__) && !defined(__CLION_IDE__)

	#define AZO_PROFILE_HAS_SIGNPOSTS 1

	#include <os/log.h>
	#include <os/signpost.h>

	#include <cstddef>
	#include <cstdio>

namespace azo::profiling
{
	inline const char * apple_signpost_string(const char * value)
	{
		return value != nullptr ? value : "";
	}

	inline os_log_t apple_signpost_log()
	{
		// NOLINTNEXTLINE(azoth-header-state): os_log_create returns one shared object per subsystem and category (os/log.h). So every image caches the same log.
		static os_log_t s_Log = os_log_create("com.azoth.engine", "points-of-interest");

		return s_Log;
	}

	class apple_signpost_interval
	{
	public:
		explicit apple_signpost_interval(const char * name, bool active = true)
		{
			os_log_t log = apple_signpost_log();
			if (active && os_signpost_enabled(log))
			{
				const char * const text	 = apple_signpost_string(name);
				const std::size_t length = std::strlen(text);
				const std::size_t copied = length < m_name.size() ? length : m_name.size() - 1;
				std::memcpy(m_name.data(), text, copied);
				m_name[copied] = '\0';
				m_id		   = os_signpost_id_generate(log);
				m_begun		   = true;
				os_signpost_interval_begin(log, m_id, "Zone", "%{public}s", m_name.data());
			}
		}

		apple_signpost_interval(apple_signpost_interval const &)			 = delete;
		apple_signpost_interval & operator=(apple_signpost_interval const &) = delete;
		apple_signpost_interval(apple_signpost_interval &&)					 = delete;
		apple_signpost_interval & operator=(apple_signpost_interval &&)		 = delete;

		~apple_signpost_interval()
		{
			if (m_begun)
			{
				os_signpost_interval_end(apple_signpost_log(), m_id, "Zone", "%{public}s", m_name.data());
			}
		}

	private:
		// Written only when the interval begins.
		std::array<char, 128> m_name;
		os_signpost_id_t m_id{};
		bool m_begun{ false };
	};

	inline void apple_signpost_named_event(const char * name, const char * text)
	{
		os_log_t log = apple_signpost_log();
		if (os_signpost_enabled(log))
		{
			std::array<char, 512> buf{};
			std::snprintf(buf.data(), buf.size(), "%s: %s", apple_signpost_string(name), apple_signpost_string(text));
			os_signpost_event_emit(log, OS_SIGNPOST_ID_EXCLUSIVE, "Event", "%{public}s", buf.data());
		}
	}

	inline void apple_signpost_message(const char * text)
	{
		os_log_t log = apple_signpost_log();
		if (os_signpost_enabled(log))
		{
			os_signpost_event_emit(log, OS_SIGNPOST_ID_EXCLUSIVE, "Message", "%{public}s", apple_signpost_string(text));
		}
	}

	inline void apple_signpost_message(const char * text, std::size_t size)
	{
		os_log_t log = apple_signpost_log();
		if (os_signpost_enabled(log))
		{
			std::array<char, 512> buf{};
			if (text != nullptr)
			{
				std::memcpy(buf.data(), text, size < buf.size() ? size : buf.size() - 1);
			}

			os_signpost_event_emit(log, OS_SIGNPOST_ID_EXCLUSIVE, "Message", "%{public}s", buf.data());
		}
	}

	inline void apple_signpost_frame()
	{
		os_log_t log = apple_signpost_log();
		if (os_signpost_enabled(log))
		{
			os_signpost_event_emit(log, OS_SIGNPOST_ID_EXCLUSIVE, "Frame");
		}
	}

	inline void apple_signpost_plot(const char * name, double value)
	{
		os_log_t log = apple_signpost_log();
		if (os_signpost_enabled(log))
		{
			os_signpost_event_emit(log, OS_SIGNPOST_ID_EXCLUSIVE, "Plot", "%{public}s=%f", apple_signpost_string(name), value);
		}
	}

	inline void apple_signpost_alloc(const void * ptr, std::size_t size, const char * pool)
	{
		os_log_t log = apple_signpost_log();
		if (os_signpost_enabled(log))
		{
			os_signpost_event_emit(log, OS_SIGNPOST_ID_EXCLUSIVE, "Alloc", "%{public}s ptr=%p size=%zu", apple_signpost_string(pool), ptr, size);
		}
	}

	inline void apple_signpost_free(const void * ptr, const char * pool)
	{
		os_log_t log = apple_signpost_log();
		if (os_signpost_enabled(log))
		{
			os_signpost_event_emit(log, OS_SIGNPOST_ID_EXCLUSIVE, "Free", "%{public}s ptr=%p", apple_signpost_string(pool), ptr);
		}
	}
} // namespace azo::profiling

#endif

#if defined(AZOTH_CONFIG_ENABLE_TRACY) || defined(AZO_PROFILE_HAS_SIGNPOSTS)

	#include <cstddef>

namespace azo::profiling
{
	/**
	 * \brief Copies a runtime zone name so a temporary argument cannot dangle.
	 */
	class dynamic_name
	{
	public:
		explicit dynamic_name(const char * name) AZO_NOEXCEPT
		{
			const char * const text	 = name != nullptr ? name : "unnamed";
			const std::size_t length = std::strlen(text);
			const std::size_t copied = length < m_text.size() ? length : m_text.size() - 1;
			std::memcpy(m_text.data(), text, copied);
			m_text[copied] = '\0';
		}

		[[nodiscard]] const char * c_str() const AZO_NOEXCEPT
		{
			return m_text.data();
		}

	private:
		std::array<char, 128> m_text;
	};
} // namespace azo::profiling

#endif

// Macros keep Tracy source locations and scopes. Disabled backends expand to no-ops.
#define AZO_PROFILE_CONCAT_INNER(first, second) first##second
#define AZO_PROFILE_CONCAT(first, second)		AZO_PROFILE_CONCAT_INNER(first, second)

// One call evaluates each argument once and keeps temporaries alive for both backends. With no backend it evaluates nothing.
#if defined(AZOTH_CONFIG_ENABLE_TRACY) || defined(AZO_PROFILE_HAS_SIGNPOSTS)
	#define AZO_PROFILE_BIND(...) __VA_ARGS__
	#define AZO_PROFILE_CALL(parameters, arguments, ...)                                                                                                       \
		(                                                                                                                                                      \
			[&] parameters                                                                                                                                     \
			{                                                                                                                                                  \
				__VA_ARGS__                                                                                                                                    \
			} arguments)
#else
	#define AZO_PROFILE_BIND(...)
	#define AZO_PROFILE_CALL(parameters, arguments, ...) AZO_DISCARD(0)
#endif

// Signposts have no zone text. Evaluates nothing unless Tracy is on.
#ifdef AZOTH_CONFIG_ENABLE_TRACY
	#define AZO_PROFILE_TRACY_CALL(parameters, arguments, ...) AZO_PROFILE_CALL(parameters, arguments, __VA_ARGS__)
#else
	#define AZO_PROFILE_TRACY_CALL(parameters, arguments, ...) AZO_DISCARD(0)
#endif

// Fails to compile under an unbraced if because the alias leaves scope before the assert.
#define AZO_PROFILE_SCOPE_CHECK                                                                                                                                \
	using AZO_PROFILE_CONCAT(crnZoneNeedsBraces_, __LINE__) [[maybe_unused]] = int;                                                                            \
	static_assert(sizeof(AZO_PROFILE_CONCAT(crnZoneNeedsBraces_, __LINE__)) != 0, "a profiling zone needs a braced scope")

#ifdef AZOTH_CONFIG_ENABLE_TRACY

	// Fiber timelines need TRACY_FIBERS.
	#define AZO_PROFILE_TRACY_ZONE(name)                                                                                                                       \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		ZoneScopedN(name)
	#define AZO_PROFILE_TRACY_ZONE_C(name, color)                                                                                                              \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		ZoneScopedNC(name, color)
	// The crn prefix and trailing underscore avoid name collisions at the expansion site.
	#define AZO_PROFILE_TRACY_ZONE_NAME(namePtr)                                                                                                               \
		do                                                                                                                                                     \
		{                                                                                                                                                      \
			const char * crnZoneName_ = (namePtr);                                                                                                             \
			if (crnZoneName_ != nullptr)                                                                                                                       \
			{                                                                                                                                                  \
				ZoneName(crnZoneName_, std::strlen(crnZoneName_));                                                                                             \
			}                                                                                                                                                  \
		} while (false)
	#define AZO_PROFILE_TRACY_ZONE_COLOR_FROM_NAME(namePtr)                                                                                                    \
		do                                                                                                                                                     \
		{                                                                                                                                                      \
			const char * crnZoneColorName_ = (namePtr);                                                                                                        \
			if (crnZoneColorName_ != nullptr)                                                                                                                  \
			{                                                                                                                                                  \
				ZoneColor(::azo::profiling::hash_color(crnZoneColorName_));                                                                                    \
			}                                                                                                                                                  \
		} while (false)
	#define AZO_PROFILE_TRACY_ZONE_TEXT(text, size)						   ZoneText(text, size)
	#define AZO_PROFILE_TRACY_AWAIT_CAPTURE()							   ::azo::profiling::await_capture()
	#define AZO_PROFILE_TRACY_ZONE_VALUE(value)							   ZoneValue(static_cast<std::uint64_t>(value))
	#define AZO_PROFILE_TRACY_FRAME_NAMED(name)							   FrameMarkNamed(name)
	#define AZO_PROFILE_TRACY_FRAME_START(name)							   FrameMarkStart(name)
	#define AZO_PROFILE_TRACY_FRAME_END(name)							   FrameMarkEnd(name)
	#define AZO_PROFILE_TRACY_FIBER_ENTER(name)							   ::azo::profiling::enter_fiber(name)
	#define AZO_PROFILE_TRACY_FIBER_ENTER_HINT(name, group)				   ::azo::profiling::enter_fiber(name, group)
	#define AZO_PROFILE_TRACY_FIBER_LEAVE()								   ::azo::profiling::leave_fiber()
	#define AZO_PROFILE_TRACY_FRAME()									   FrameMark
	#define AZO_PROFILE_TRACY_SET_THREAD_NAME(name)						   tracy::SetThreadName(name)
	#define AZO_PROFILE_TRACY_SET_THREAD_NAME_HINT(name, group)			   tracy::SetThreadNameWithHint(name, group)
	#define AZO_PROFILE_TRACY_APP_INFO(text)							   TracyAppInfo(text, std::strlen(text))
	#define AZO_PROFILE_TRACY_MESSAGE(text)								   TracyMessageL(text)
	#define AZO_PROFILE_TRACY_PLOT(name, value)							   TracyPlot(name, ::azo::profiling::plot_value(value))
	#define AZO_PROFILE_TRACY_PLOT_FORMAT_NUMBER						   tracy::PlotFormatType::Number
	#define AZO_PROFILE_TRACY_PLOT_FORMAT_MEMORY						   tracy::PlotFormatType::Memory
	#define AZO_PROFILE_TRACY_PLOT_FORMAT_PERCENTAGE					   tracy::PlotFormatType::Percentage
	#define AZO_PROFILE_TRACY_PLOT_CONFIG(name, format, step, fill, color) TracyPlotConfig(name, format, step, fill, color)
	#define AZO_PROFILE_TRACY_ALLOC(ptr, size, pool)					   TracyAllocN(ptr, size, ::azo::profiling::intern_pool_name(pool))
	#define AZO_PROFILE_TRACY_FREE(ptr, pool)							   TracyFreeN(ptr, ::azo::profiling::intern_pool_name(pool))
	#define AZO_PROFILE_TRACY_ZONE_S(name, depth)                                                                                                              \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		SuppressVarShadowWarning(ZoneScopedNS(name, depth))
	// Tracy's zone text macros look up this name. Each runtime name gets its own statistics row.
	#define AZO_PROFILE_TRACY_SCOPED_ZONE ___tracy_scoped_zone // NOLINT(bugprone-reserved-identifier)
	#define AZO_PROFILE_TRACY_ZONE_DYNAMIC(name)                                                                                                               \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		SuppressVarShadowWarning(ZoneTransientNC(AZO_PROFILE_TRACY_SCOPED_ZONE,                                                                                \
			::azo::profiling::dynamic_zone_name(name),                                                                                                         \
			::azo::profiling::hash_color(::azo::profiling::dynamic_zone_name(name)),                                                                           \
			true))
	#define AZO_PROFILE_TRACY_ZONE_DYNAMIC_C(name, color)                                                                                                      \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		SuppressVarShadowWarning(ZoneTransientNC(AZO_PROFILE_TRACY_SCOPED_ZONE, ::azo::profiling::dynamic_zone_name(name), color, true))
	#define AZO_PROFILE_TRACY_ZONE_DYNAMIC_S(name, depth)                                                                                                      \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		SuppressVarShadowWarning(                                                                                                                              \
			ZoneTransientNS(AZO_PROFILE_TRACY_SCOPED_ZONE, ::azo::profiling::dynamic_zone_name(name), static_cast<std::int32_t>(depth), true))
	#define AZO_PROFILE_TRACY_ZONE_TEXT_F(...)								  ZoneTextF(__VA_ARGS__)
	#define AZO_PROFILE_TRACY_ZONE_NAME_F(...)								  ZoneNameF(__VA_ARGS__)
	#define AZO_PROFILE_TRACY_ZONE_COLOR(color)								  ZoneColor(color)
	#define AZO_PROFILE_TRACY_ZONE_IS_ACTIVE								  ZoneIsActive
	#define AZO_PROFILE_TRACY_SET_PROGRAM_NAME(name)						  TracySetProgramName(name)
	#define AZO_PROFILE_TRACY_IS_CONNECTED									  TracyIsConnected
	#define AZO_PROFILE_TRACY_MESSAGE_C(text, color)						  TracyMessageLC(text, color)
	#define AZO_PROFILE_TRACY_MESSAGE_TEXT(text, size)						  TracyMessage(text, size)
	#define AZO_PROFILE_TRACY_MESSAGE_TEXT_C(text, size, color)				  TracyMessageC(text, size, color)
	#define AZO_PROFILE_TRACY_MESSAGE_S(text, depth)						  TracyMessageLS(text, depth)
	#define AZO_PROFILE_TRACY_LOG(severity, color, text, size)				  TracyLogString(severity, color, TRACY_CALLSTACK, size, text)
	#define AZO_PROFILE_TRACY_LOG_S(severity, color, depth, text, size)		  TracyLogString(severity, color, depth, size, text)
	#define AZO_PROFILE_TRACY_SEVERITY_TRACE								  tracy::MessageSeverity::Trace
	#define AZO_PROFILE_TRACY_SEVERITY_DEBUG								  tracy::MessageSeverity::Debug
	#define AZO_PROFILE_TRACY_SEVERITY_INFO									  tracy::MessageSeverity::Info
	#define AZO_PROFILE_TRACY_SEVERITY_WARNING								  tracy::MessageSeverity::Warning
	#define AZO_PROFILE_TRACY_SEVERITY_ERROR								  tracy::MessageSeverity::Error
	#define AZO_PROFILE_TRACY_SEVERITY_FATAL								  tracy::MessageSeverity::Fatal
	#define AZO_PROFILE_TRACY_ALLOC_S(ptr, size, depth, pool)				  TracyAllocNS(ptr, size, depth, ::azo::profiling::intern_pool_name(pool))
	#define AZO_PROFILE_TRACY_FREE_S(ptr, depth, pool)						  TracyFreeNS(ptr, depth, ::azo::profiling::intern_pool_name(pool))
	#define AZO_PROFILE_TRACY_MEMORY_DISCARD(pool)							  TracyMemoryDiscard(::azo::profiling::intern_pool_name(pool))
	#define AZO_PROFILE_TRACY_LOCKABLE(type, varname, desc)					  TracyLockableN(type, varname, desc)
	#define AZO_PROFILE_TRACY_SHARED_LOCKABLE(type, varname, desc)			  TracySharedLockableN(type, varname, desc)
	#define AZO_PROFILE_TRACY_LOCKABLE_BASE(type)							  LockableBase(type)
	#define AZO_PROFILE_TRACY_SHARED_LOCKABLE_BASE(type)					  SharedLockableBase(type)
	#define AZO_PROFILE_TRACY_LOCK_MARK(varname)							  LockMark(varname)
	#define AZO_PROFILE_TRACY_LOCKABLE_NAME(varname, text, size)			  LockableName(varname, text, size)
	#define AZO_PROFILE_TRACY_PARAM_INT										  TracyParamTypeInt
	#define AZO_PROFILE_TRACY_PARAM_BOOL									  TracyParamTypeBool
	#define AZO_PROFILE_TRACY_PARAM_TRIGGER									  TracyParamTypeTrigger
	#define AZO_PROFILE_TRACY_PARAMETER_REGISTER(callback, data)			  TracyParameterRegister(callback, data)
	#define AZO_PROFILE_TRACY_PARAMETER_SETUP(index, name, type, value)		  TracyParameterSetup(index, name, type, value)
	#define AZO_PROFILE_TRACY_SOURCE_CALLBACK_REGISTER(callback, data)		  TracySourceCallbackRegister(callback, data)
	#define AZO_PROFILE_TRACY_FRAME_IMAGE(image, width, height, offset, flip) FrameImage(image, width, height, offset, flip)
	#define AZO_PROFILE_TRACY_SECTION_SETUP(category, name)					  TracySectionSetup(category, "%s", name)
	#define AZO_PROFILE_TRACY_SECTION(category, name) ::azo::profiling::section_scope AZO_PROFILE_CONCAT(crnSection_, __LINE__)(category, name)
	#define AZO_PROFILE_TRACY_SECTION_ENTER(category, name) tracy::Profiler::SectionEnter(category, "%s", ::azo::profiling::dynamic_zone_name(name))
	#define AZO_PROFILE_TRACY_SECTION_LEAVE(id)				tracy::Profiler::SectionLeave(id)
	#define AZO_PROFILE_TRACY_FUNCTION()                                                                                                                       \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		ZoneScoped
	#define AZO_PROFILE_TRACY_FUNCTION_C(color)                                                                                                                \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		ZoneScopedC(color)
	#define AZO_PROFILE_TRACY_FUNCTION_S(depth)                                                                                                                \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		SuppressVarShadowWarning(ZoneScopedS(depth))
	#define AZO_PROFILE_TRACY_FUNCTION_CS(color, depth)                                                                                                        \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		SuppressVarShadowWarning(ZoneScopedCS(color, depth))
	#define AZO_PROFILE_TRACY_ZONE_CS(name, color, depth)                                                                                                      \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		SuppressVarShadowWarning(ZoneScopedNCS(name, color, depth))
	#define AZO_PROFILE_TRACY_ZONE_NAMED(var, name, active)                                                                                                    \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		ZoneNamedN(var, name, active)
	#define AZO_PROFILE_TRACY_ZONE_NAMED_C(var, name, color, active)                                                                                           \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		ZoneNamedNC(var, name, color, active)
	#define AZO_PROFILE_TRACY_ZONE_NAMED_S(var, name, depth, active)                                                                                           \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		ZoneNamedNS(var, name, depth, active)
	#define AZO_PROFILE_TRACY_ZONE_NAMED_CS(var, name, color, depth, active)                                                                                   \
		::azo::profiling::ensure_fiber();                                                                                                                      \
		ZoneNamedNCS(var, name, color, depth, active)
	#define AZO_PROFILE_TRACY_ZONE_TEXT_V(var, text, size)				ZoneTextV(var, text, size)
	#define AZO_PROFILE_TRACY_ZONE_TEXT_VF(var, ...)					ZoneTextVF(var, __VA_ARGS__)
	#define AZO_PROFILE_TRACY_ZONE_NAME_V(var, text, size)				ZoneNameV(var, text, size)
	#define AZO_PROFILE_TRACY_ZONE_NAME_VF(var, ...)					ZoneNameVF(var, __VA_ARGS__)
	#define AZO_PROFILE_TRACY_ZONE_COLOR_V(var, color)					ZoneColorV(var, color)
	#define AZO_PROFILE_TRACY_ZONE_VALUE_V(var, value)					ZoneValueV(var, static_cast<std::uint64_t>(value))
	#define AZO_PROFILE_TRACY_ZONE_IS_ACTIVE_V(var)						ZoneIsActiveV(var)
	#define AZO_PROFILE_TRACY_MESSAGE_CS(text, color, depth)			TracyMessageLCS(text, color, depth)
	#define AZO_PROFILE_TRACY_MESSAGE_TEXT_S(text, size, depth)			TracyMessageS(text, size, depth)
	#define AZO_PROFILE_TRACY_MESSAGE_TEXT_CS(text, size, color, depth) TracyMessageCS(text, size, color, depth)
	#define AZO_PROFILE_TRACY_MEMORY_DISCARD_S(pool, depth)				TracyMemoryDiscardS(::azo::profiling::intern_pool_name(pool), depth)
	#define AZO_PROFILE_TRACY_PORT										TracyPort
	#define AZO_PROFILE_TRACY_SAMPLING_BEGIN()							tracy::BeginSamplingProfiling()
	#define AZO_PROFILE_TRACY_SAMPLING_END()							tracy::EndSamplingProfiling()

#else

	#define AZO_PROFILE_TRACY_ZONE(name)
	#define AZO_PROFILE_TRACY_ZONE_C(name, color)
	#define AZO_PROFILE_TRACY_ZONE_NAME(namePtr)
	#define AZO_PROFILE_TRACY_ZONE_COLOR_FROM_NAME(namePtr)
	#define AZO_PROFILE_TRACY_ZONE_TEXT(text, size)
	#define AZO_PROFILE_TRACY_AWAIT_CAPTURE() false
	#define AZO_PROFILE_TRACY_ZONE_VALUE(value)
	#define AZO_PROFILE_TRACY_FRAME_NAMED(name)
	#define AZO_PROFILE_TRACY_FRAME_START(name)
	#define AZO_PROFILE_TRACY_FRAME_END(name)
	#define AZO_PROFILE_TRACY_FIBER_ENTER(name)
	#define AZO_PROFILE_TRACY_FIBER_ENTER_HINT(name, group)
	#define AZO_PROFILE_TRACY_FIBER_LEAVE()
	#define AZO_PROFILE_TRACY_FRAME()
	#define AZO_PROFILE_TRACY_SET_THREAD_NAME(name)
	#define AZO_PROFILE_TRACY_SET_THREAD_NAME_HINT(name, group)
	#define AZO_PROFILE_TRACY_APP_INFO(text)
	#define AZO_PROFILE_TRACY_MESSAGE(text)
	#define AZO_PROFILE_TRACY_PLOT(name, value)
	#define AZO_PROFILE_TRACY_PLOT_FORMAT_NUMBER	 0
	#define AZO_PROFILE_TRACY_PLOT_FORMAT_MEMORY	 0
	#define AZO_PROFILE_TRACY_PLOT_FORMAT_PERCENTAGE 0
	#define AZO_PROFILE_TRACY_PLOT_CONFIG(name, format, step, fill, color)
	#define AZO_PROFILE_TRACY_ALLOC(ptr, size, pool)
	#define AZO_PROFILE_TRACY_FREE(ptr, pool)
	#define AZO_PROFILE_TRACY_ZONE_S(name, depth)
	#define AZO_PROFILE_TRACY_ZONE_DYNAMIC(name)
	#define AZO_PROFILE_TRACY_ZONE_DYNAMIC_C(name, color)
	#define AZO_PROFILE_TRACY_ZONE_DYNAMIC_S(name, depth)
	#define AZO_PROFILE_TRACY_ZONE_TEXT_F(...)
	#define AZO_PROFILE_TRACY_ZONE_NAME_F(...)
	#define AZO_PROFILE_TRACY_ZONE_COLOR(color)
	#define AZO_PROFILE_TRACY_ZONE_IS_ACTIVE false
	#define AZO_PROFILE_TRACY_SET_PROGRAM_NAME(name)
	#define AZO_PROFILE_TRACY_IS_CONNECTED false
	#define AZO_PROFILE_TRACY_MESSAGE_C(text, color)
	#define AZO_PROFILE_TRACY_MESSAGE_TEXT(text, size)
	#define AZO_PROFILE_TRACY_MESSAGE_TEXT_C(text, size, color)
	#define AZO_PROFILE_TRACY_MESSAGE_S(text, depth)
	#define AZO_PROFILE_TRACY_LOG(severity, color, text, size)
	#define AZO_PROFILE_TRACY_LOG_S(severity, color, depth, text, size)
	#define AZO_PROFILE_TRACY_SEVERITY_TRACE   0
	#define AZO_PROFILE_TRACY_SEVERITY_DEBUG   1
	#define AZO_PROFILE_TRACY_SEVERITY_INFO	   2
	#define AZO_PROFILE_TRACY_SEVERITY_WARNING 3
	#define AZO_PROFILE_TRACY_SEVERITY_ERROR   4
	#define AZO_PROFILE_TRACY_SEVERITY_FATAL   5
	#define AZO_PROFILE_TRACY_ALLOC_S(ptr, size, depth, pool)
	#define AZO_PROFILE_TRACY_FREE_S(ptr, depth, pool)
	#define AZO_PROFILE_TRACY_MEMORY_DISCARD(pool)
	#define AZO_PROFILE_TRACY_LOCKABLE(type, varname, desc)		   type varname
	#define AZO_PROFILE_TRACY_SHARED_LOCKABLE(type, varname, desc) type varname
	#define AZO_PROFILE_TRACY_LOCKABLE_BASE(type)				   type
	#define AZO_PROFILE_TRACY_SHARED_LOCKABLE_BASE(type)		   type
	#define AZO_PROFILE_TRACY_LOCK_MARK(varname)				   AZO_DISCARD(sizeof(varname))
	#define AZO_PROFILE_TRACY_LOCKABLE_NAME(varname, text, size)
	#define AZO_PROFILE_TRACY_PARAM_INT		0
	#define AZO_PROFILE_TRACY_PARAM_BOOL	1
	#define AZO_PROFILE_TRACY_PARAM_TRIGGER 2
	#define AZO_PROFILE_TRACY_PARAMETER_REGISTER(callback, data)
	#define AZO_PROFILE_TRACY_PARAMETER_SETUP(index, name, type, value)
	#define AZO_PROFILE_TRACY_SOURCE_CALLBACK_REGISTER(callback, data)
	#define AZO_PROFILE_TRACY_FRAME_IMAGE(image, width, height, offset, flip)
	#define AZO_PROFILE_TRACY_SECTION_SETUP(category, name)
	#define AZO_PROFILE_TRACY_SECTION(category, name)
	#define AZO_PROFILE_TRACY_SECTION_ENTER(category, name) 0u
	#define AZO_PROFILE_TRACY_SECTION_LEAVE(id)				AZO_DISCARD(sizeof(id))
	#define AZO_PROFILE_TRACY_FUNCTION()
	#define AZO_PROFILE_TRACY_FUNCTION_C(color)
	#define AZO_PROFILE_TRACY_FUNCTION_S(depth)
	#define AZO_PROFILE_TRACY_FUNCTION_CS(color, depth)
	#define AZO_PROFILE_TRACY_ZONE_CS(name, color, depth)
	#define AZO_PROFILE_TRACY_ZONE_NAMED(var, name, active)
	#define AZO_PROFILE_TRACY_ZONE_NAMED_C(var, name, color, active)
	#define AZO_PROFILE_TRACY_ZONE_NAMED_S(var, name, depth, active)
	#define AZO_PROFILE_TRACY_ZONE_NAMED_CS(var, name, color, depth, active)
	#define AZO_PROFILE_TRACY_ZONE_TEXT_V(var, text, size)
	#define AZO_PROFILE_TRACY_ZONE_TEXT_VF(var, ...)
	#define AZO_PROFILE_TRACY_ZONE_NAME_V(var, text, size)
	#define AZO_PROFILE_TRACY_ZONE_NAME_VF(var, ...)
	#define AZO_PROFILE_TRACY_ZONE_COLOR_V(var, color)
	#define AZO_PROFILE_TRACY_ZONE_VALUE_V(var, value)
	#define AZO_PROFILE_TRACY_ZONE_IS_ACTIVE_V(var) false
	#define AZO_PROFILE_TRACY_MESSAGE_CS(text, color, depth)
	#define AZO_PROFILE_TRACY_MESSAGE_TEXT_S(text, size, depth)
	#define AZO_PROFILE_TRACY_MESSAGE_TEXT_CS(text, size, color, depth)
	#define AZO_PROFILE_TRACY_MEMORY_DISCARD_S(pool, depth)
	#define AZO_PROFILE_TRACY_PORT 0u
	#define AZO_PROFILE_TRACY_SAMPLING_BEGIN() false
	#define AZO_PROFILE_TRACY_SAMPLING_END()   AZO_DISCARD(0)

#endif

#ifdef AZO_PROFILE_HAS_SIGNPOSTS

	// AZO_PROFILE_CONCAT appends __LINE__ to crnSignpostZone_.
	#define AZO_PROFILE_APPLE_ZONE(name)			 ::azo::profiling::apple_signpost_interval AZO_PROFILE_CONCAT(crnSignpostZone_, __LINE__)(name)
	#define AZO_PROFILE_APPLE_ZONE_C(name, color)	 AZO_PROFILE_APPLE_ZONE(name)
	#define AZO_PROFILE_APPLE_ZONE_IF(name, active)	   ::azo::profiling::apple_signpost_interval AZO_PROFILE_CONCAT(crnSignpostZone_, __LINE__)(name, active)
	#define AZO_PROFILE_APPLE_ZONE_NAME(namePtr)	 ::azo::profiling::apple_signpost_named_event("ZoneName", namePtr)
	#define AZO_PROFILE_APPLE_FRAME()				 ::azo::profiling::apple_signpost_frame()
	#define AZO_PROFILE_APPLE_SET_THREAD_NAME(name)	 ::azo::profiling::apple_signpost_named_event("ThreadName", name)
	#define AZO_PROFILE_APPLE_APP_INFO(text)		 ::azo::profiling::apple_signpost_named_event("AppInfo", text)
	#define AZO_PROFILE_APPLE_MESSAGE(text)			 ::azo::profiling::apple_signpost_message(text)
	#define AZO_PROFILE_APPLE_MESSAGE_TEXT(text, size) ::azo::profiling::apple_signpost_message(text, static_cast<std::size_t>(size))
	#define AZO_PROFILE_APPLE_PLOT(name, value)		 ::azo::profiling::apple_signpost_plot(name, static_cast<double>(value))
	#define AZO_PROFILE_APPLE_ALLOC(ptr, size, pool) ::azo::profiling::apple_signpost_alloc(ptr, size, pool)
	#define AZO_PROFILE_APPLE_FREE(ptr, pool)		 ::azo::profiling::apple_signpost_free(ptr, pool)

#else

	#define AZO_PROFILE_APPLE_ZONE(name)
	#define AZO_PROFILE_APPLE_ZONE_C(name, color)
	#define AZO_PROFILE_APPLE_ZONE_IF(name, active)
	#define AZO_PROFILE_APPLE_ZONE_NAME(namePtr)
	#define AZO_PROFILE_APPLE_FRAME()
	#define AZO_PROFILE_APPLE_SET_THREAD_NAME(name)
	#define AZO_PROFILE_APPLE_APP_INFO(text)
	#define AZO_PROFILE_APPLE_MESSAGE(text)
	#define AZO_PROFILE_APPLE_MESSAGE_TEXT(text, size)
	#define AZO_PROFILE_APPLE_PLOT(name, value)
	#define AZO_PROFILE_APPLE_ALLOC(ptr, size, pool)
	#define AZO_PROFILE_APPLE_FREE(ptr, pool)

#endif

#if defined(AZO_PROFILE_HAS_SIGNPOSTS) && defined(AZOTH_CONFIG_ENABLE_TRACY)
	#define AZO_PROFILE_APPLE_FIBER_ENTER(name) ::azo::profiling::apple_signpost_named_event("FiberEnter", name)
#else
	#define AZO_PROFILE_APPLE_FIBER_ENTER(name)
#endif

// Opens a named profiling zone for the enclosing scope.
#define AZO_PROFILE_ZONE(name)                                                                                                                                 \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_ZONE(name);                                                                                                                              \
	AZO_PROFILE_APPLE_ZONE(name)

// Opens a named profiling zone with a fixed RGB color.
#define AZO_PROFILE_ZONE_C(name, color)                                                                                                                        \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_ZONE_C(name, color);                                                                                                                     \
	AZO_PROFILE_APPLE_ZONE_C(name, color)

#define AZO_PROFILE_ZONE_COLOR_FROM_NAME(namePtr) AZO_PROFILE_TRACY_ZONE_COLOR_FROM_NAME(namePtr)

// Attaches data to the active Tracy zone.
#define AZO_PROFILE_ZONE_TEXT(text, size)                                                                                                                      \
	AZO_PROFILE_TRACY_CALL(([[maybe_unused]] const char * const crnProfileText_, [[maybe_unused]] const auto crnProfileSize_),                                 \
		(text, size),                                                                                                                                          \
		if (crnProfileSize_ != 0) { AZO_PROFILE_TRACY_ZONE_TEXT(crnProfileText_, crnProfileSize_); })
#define AZO_PROFILE_ZONE_VALUE(value)	  AZO_PROFILE_TRACY_ZONE_VALUE(value)

// Idle wait zones flood a trace. They need AZOTH_CONFIG_PROFILE_IDLE_WAITS.
#ifdef AZOTH_CONFIG_PROFILE_IDLE_WAITS
	#define AZO_PROFILE_IDLE_ZONE(name)		   AZO_PROFILE_ZONE(name)
	#define AZO_PROFILE_IDLE_ZONE_VALUE(value) AZO_PROFILE_ZONE_VALUE(value)
#else
	#define AZO_PROFILE_IDLE_ZONE(name)
	#define AZO_PROFILE_IDLE_ZONE_VALUE(value)
#endif

// Marks or brackets secondary frame sets in Tracy.
#define AZO_PROFILE_FRAME_NAMED(name) AZO_PROFILE_TRACY_FRAME_NAMED(name)
#define AZO_PROFILE_FRAME_START(name) AZO_PROFILE_TRACY_FRAME_START(name)
#define AZO_PROFILE_FRAME_END(name)	  AZO_PROFILE_TRACY_FRAME_END(name)

#define AZO_PROFILE_ZONE_NAME(namePtr)                                                                                                                         \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileName_), (namePtr), AZO_PROFILE_TRACY_ZONE_NAME(crnProfileName_);                           \
		AZO_PROFILE_APPLE_ZONE_NAME(crnProfileName_);)

// Brackets a fiber run segment across fiber switches.
#define AZO_PROFILE_FIBER_ENTER(name)                                                                                                                          \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileName_), (name), AZO_PROFILE_TRACY_FIBER_ENTER(crnProfileName_);                            \
		AZO_PROFILE_APPLE_FIBER_ENTER(crnProfileName_);)
#define AZO_PROFILE_FIBER_LEAVE() AZO_PROFILE_TRACY_FIBER_LEAVE()

// Marks a frame boundary.
#define AZO_PROFILE_FRAME() AZO_PROFILE_CALL((), (), AZO_PROFILE_TRACY_FRAME(); AZO_PROFILE_APPLE_FRAME();)

#define AZO_PROFILE_SET_THREAD_NAME(name)                                                                                                                      \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileName_), (name), AZO_PROFILE_TRACY_SET_THREAD_NAME(crnProfileName_);                        \
		AZO_PROFILE_APPLE_SET_THREAD_NAME(crnProfileName_);)
// The group hint keeps related threads together on the Tracy timeline.
#define AZO_PROFILE_SET_THREAD_NAME_HINT(name, group)                                                                                                          \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileName_), (name), AZO_PROFILE_TRACY_SET_THREAD_NAME_HINT(crnProfileName_, group);            \
		AZO_PROFILE_APPLE_SET_THREAD_NAME(crnProfileName_);)

// Attaches a one-time label to the capture.
#define AZO_PROFILE_APP_INFO(text)                                                                                                                             \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_), (text), AZO_PROFILE_TRACY_APP_INFO(crnProfileText_);                               \
		AZO_PROFILE_APPLE_APP_INFO(crnProfileText_);)

#define AZO_PROFILE_MESSAGE(text)                                                                                                                              \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_), (text), AZO_PROFILE_TRACY_MESSAGE(crnProfileText_);                                \
		AZO_PROFILE_APPLE_MESSAGE(crnProfileText_);)

#define AZO_PROFILE_PLOT(name, value)                                                                                                                          \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileName_, [[maybe_unused]] const auto crnProfileValue_),                                      \
		(name, value),                                                                                                                                         \
		AZO_PROFILE_TRACY_PLOT(crnProfileName_, crnProfileValue_);                                                                                             \
		AZO_PROFILE_APPLE_PLOT(crnProfileName_, crnProfileValue_);)

// Sets the Tracy plot display for later samples with the same name.
#define AZO_PROFILE_PLOT_FORMAT_NUMBER							 AZO_PROFILE_TRACY_PLOT_FORMAT_NUMBER
#define AZO_PROFILE_PLOT_FORMAT_MEMORY							 AZO_PROFILE_TRACY_PLOT_FORMAT_MEMORY
#define AZO_PROFILE_PLOT_FORMAT_PERCENTAGE						 AZO_PROFILE_TRACY_PLOT_FORMAT_PERCENTAGE
#define AZO_PROFILE_PLOT_CONFIG(name, format, step, fill, color) AZO_PROFILE_TRACY_PLOT_CONFIG(name, format, step, fill, color)

// Tracks an allocation in a named pool. Skips null because Tracy ends the capture on a repeated address.
#define AZO_PROFILE_ALLOC(ptr, size, pool)                                                                                                                     \
	AZO_PROFILE_CALL(                                                                                                                                          \
		([[maybe_unused]] const auto crnProfilePtr_, [[maybe_unused]] const auto crnProfileSize_, [[maybe_unused]] const char * const crnProfilePool_),        \
		(ptr, size, pool),                                                                                                                                     \
		if (crnProfilePtr_ == nullptr) { return; } AZO_PROFILE_TRACY_ALLOC(crnProfilePtr_, crnProfileSize_, crnProfilePool_);                                  \
		AZO_PROFILE_APPLE_ALLOC(crnProfilePtr_, crnProfileSize_, crnProfilePool_);)
#define AZO_PROFILE_FREE(ptr, pool)                                                                                                                            \
	AZO_PROFILE_CALL(([[maybe_unused]] const auto crnProfilePtr_, [[maybe_unused]] const char * const crnProfilePool_),                                        \
		(ptr, pool),                                                                                                                                           \
		AZO_PROFILE_TRACY_FREE(crnProfilePtr_, crnProfilePool_);                                                                                               \
		AZO_PROFILE_APPLE_FREE(crnProfilePtr_, crnProfilePool_);)

// Opens a zone that also captures a callstack of the given depth.
#define AZO_PROFILE_ZONE_S(name, depth)                                                                                                                        \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_ZONE_S(name, depth);                                                                                                                     \
	AZO_PROFILE_APPLE_ZONE(name)

// Opens a zone named at runtime. Use it for names that are not string literals.
#define AZO_PROFILE_ZONE_DYNAMIC(namePtr)                                                                                                                      \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_BIND([[maybe_unused]] const ::azo::profiling::dynamic_name AZO_PROFILE_CONCAT(crnDynamicZoneName_, __LINE__){ (namePtr) });                    \
	AZO_PROFILE_TRACY_ZONE_DYNAMIC(AZO_PROFILE_CONCAT(crnDynamicZoneName_, __LINE__).c_str());                                                                 \
	AZO_PROFILE_APPLE_ZONE(AZO_PROFILE_CONCAT(crnDynamicZoneName_, __LINE__).c_str())
#define AZO_PROFILE_ZONE_DYNAMIC_C(namePtr, color)                                                                                                             \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_BIND([[maybe_unused]] const ::azo::profiling::dynamic_name AZO_PROFILE_CONCAT(crnDynamicZoneName_, __LINE__){ (namePtr) });                    \
	AZO_PROFILE_TRACY_ZONE_DYNAMIC_C(AZO_PROFILE_CONCAT(crnDynamicZoneName_, __LINE__).c_str(), color);                                                        \
	AZO_PROFILE_APPLE_ZONE(AZO_PROFILE_CONCAT(crnDynamicZoneName_, __LINE__).c_str())

// Printf-style text and name for the active Tracy zone.
#define AZO_PROFILE_ZONE_TEXT_F(...)  AZO_PROFILE_TRACY_ZONE_TEXT_F(__VA_ARGS__)
#define AZO_PROFILE_ZONE_NAME_F(...)  AZO_PROFILE_TRACY_ZONE_NAME_F(__VA_ARGS__)
#define AZO_PROFILE_ZONE_COLOR(color) AZO_PROFILE_TRACY_ZONE_COLOR(color)
// True while the active zone records. Guard costly zone text with it.
#define AZO_PROFILE_ZONE_IS_ACTIVE AZO_PROFILE_TRACY_ZONE_IS_ACTIVE

// The group hint keeps related fibers together on the Tracy timeline.
#define AZO_PROFILE_FIBER_ENTER_HINT(name, group)                                                                                                              \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileName_), (name), AZO_PROFILE_TRACY_FIBER_ENTER_HINT(crnProfileName_, group);                \
		AZO_PROFILE_APPLE_FIBER_ENTER(crnProfileName_);)

#define AZO_PROFILE_SET_PROGRAM_NAME(name) AZO_PROFILE_TRACY_SET_PROGRAM_NAME(name)
// True while a Tracy server is attached.
#define AZO_PROFILE_IS_CONNECTED AZO_PROFILE_TRACY_IS_CONNECTED

// Literal message with an RGB color.
#define AZO_PROFILE_MESSAGE_C(text, color)                                                                                                                     \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_), (text), AZO_PROFILE_TRACY_MESSAGE_C(crnProfileText_, color);                       \
		AZO_PROFILE_APPLE_MESSAGE(crnProfileText_);)

// Runtime message text. Tracy copies size bytes.
#define AZO_PROFILE_MESSAGE_TEXT(text, size)                                                                                                                   \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_, [[maybe_unused]] const auto crnProfileSize_),                                       \
		(text, size),                                                                                                                                          \
		AZO_PROFILE_TRACY_MESSAGE_TEXT(crnProfileText_, crnProfileSize_);                                                                                      \
		AZO_PROFILE_APPLE_MESSAGE_TEXT(crnProfileText_, crnProfileSize_);)
#define AZO_PROFILE_MESSAGE_TEXT_C(text, size, color)                                                                                                          \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_, [[maybe_unused]] const auto crnProfileSize_),                                       \
		(text, size),                                                                                                                                          \
		AZO_PROFILE_TRACY_MESSAGE_TEXT_C(crnProfileText_, crnProfileSize_, color);                                                                             \
		AZO_PROFILE_APPLE_MESSAGE_TEXT(crnProfileText_, crnProfileSize_);)

// Literal message with a callstack.
#define AZO_PROFILE_MESSAGE_S(text, depth)                                                                                                                     \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_), (text), AZO_PROFILE_TRACY_MESSAGE_S(crnProfileText_, depth);                       \
		AZO_PROFILE_APPLE_MESSAGE(crnProfileText_);)

// Severity-tagged log line for Tracy's message filter.
#define AZO_PROFILE_SEVERITY_TRACE							  AZO_PROFILE_TRACY_SEVERITY_TRACE
#define AZO_PROFILE_SEVERITY_DEBUG							  AZO_PROFILE_TRACY_SEVERITY_DEBUG
#define AZO_PROFILE_SEVERITY_INFO							  AZO_PROFILE_TRACY_SEVERITY_INFO
#define AZO_PROFILE_SEVERITY_WARNING						  AZO_PROFILE_TRACY_SEVERITY_WARNING
#define AZO_PROFILE_SEVERITY_ERROR							  AZO_PROFILE_TRACY_SEVERITY_ERROR
#define AZO_PROFILE_SEVERITY_FATAL							  AZO_PROFILE_TRACY_SEVERITY_FATAL
#define AZO_PROFILE_LOG(severity, color, text, size)                                                                                                           \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_, [[maybe_unused]] const auto crnProfileSize_),                                       \
		(text, size),                                                                                                                                          \
		AZO_PROFILE_TRACY_LOG(severity, color, crnProfileText_, crnProfileSize_);                                                                              \
		AZO_PROFILE_APPLE_MESSAGE_TEXT(crnProfileText_, crnProfileSize_);)
#define AZO_PROFILE_LOG_S(severity, color, depth, text, size)                                                                                                  \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_, [[maybe_unused]] const auto crnProfileSize_),                                       \
		(text, size),                                                                                                                                          \
		AZO_PROFILE_TRACY_LOG_S(severity, color, depth, crnProfileText_, crnProfileSize_);                                                                     \
		AZO_PROFILE_APPLE_MESSAGE_TEXT(crnProfileText_, crnProfileSize_);)

// Allocation events with a callstack of the given depth.
#define AZO_PROFILE_ALLOC_S(ptr, size, depth, pool)                                                                                                            \
	AZO_PROFILE_CALL(                                                                                                                                          \
		([[maybe_unused]] const auto crnProfilePtr_, [[maybe_unused]] const auto crnProfileSize_, [[maybe_unused]] const char * const crnProfilePool_),        \
		(ptr, size, pool),                                                                                                                                     \
		if (crnProfilePtr_ == nullptr) { return; } AZO_PROFILE_TRACY_ALLOC_S(crnProfilePtr_, crnProfileSize_, depth, crnProfilePool_);                         \
		AZO_PROFILE_APPLE_ALLOC(crnProfilePtr_, crnProfileSize_, crnProfilePool_);)
#define AZO_PROFILE_FREE_S(ptr, depth, pool)                                                                                                                   \
	AZO_PROFILE_CALL(([[maybe_unused]] const auto crnProfilePtr_, [[maybe_unused]] const char * const crnProfilePool_),                                        \
		(ptr, pool),                                                                                                                                           \
		AZO_PROFILE_TRACY_FREE_S(crnProfilePtr_, depth, crnProfilePool_);                                                                                      \
		AZO_PROFILE_APPLE_FREE(crnProfilePtr_, crnProfilePool_);)

// Frees every live allocation in a pool at once (arena reset).
#define AZO_PROFILE_MEMORY_DISCARD(pool) AZO_PROFILE_TRACY_MEMORY_DISCARD(pool)

// Declares a lock Tracy tracks for contention. The type needs lock and unlock and try_lock.
#define AZO_PROFILE_LOCKABLE(type, varname, desc)		 AZO_PROFILE_TRACY_LOCKABLE(type, varname, desc)
#define AZO_PROFILE_SHARED_LOCKABLE(type, varname, desc) AZO_PROFILE_TRACY_SHARED_LOCKABLE(type, varname, desc)

// The wrapped lock type to name in guards such as std::lock_guard.
#define AZO_PROFILE_LOCKABLE_BASE(type)				   AZO_PROFILE_TRACY_LOCKABLE_BASE(type)
#define AZO_PROFILE_SHARED_LOCKABLE_BASE(type)		   AZO_PROFILE_TRACY_SHARED_LOCKABLE_BASE(type)
#define AZO_PROFILE_LOCK_MARK(varname)                                                                                                                         \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_LOCK_MARK(varname)
#define AZO_PROFILE_LOCKABLE_NAME(varname, text, size) AZO_PROFILE_TRACY_LOCKABLE_NAME(varname, text, size)

// Live tunables in the Tracy server. The callback takes void * data and uint32_t index and int32_t value.
#define AZO_PROFILE_PARAM_INT								  AZO_PROFILE_TRACY_PARAM_INT
#define AZO_PROFILE_PARAM_BOOL								  AZO_PROFILE_TRACY_PARAM_BOOL
#define AZO_PROFILE_PARAM_TRIGGER							  AZO_PROFILE_TRACY_PARAM_TRIGGER
#define AZO_PROFILE_PARAMETER_REGISTER(callback, data)		  AZO_PROFILE_TRACY_PARAMETER_REGISTER(callback, data)
#define AZO_PROFILE_PARAMETER_SETUP(index, name, type, value) AZO_PROFILE_TRACY_PARAMETER_SETUP(index, name, type, value)

// Supplies source text Tracy cannot read from disk.
#define AZO_PROFILE_SOURCE_CALLBACK_REGISTER(callback, data) AZO_PROFILE_TRACY_SOURCE_CALLBACK_REGISTER(callback, data)

// Attaches an RGBA8 thumbnail to the frame. Width and height must be multiples of 4.
#define AZO_PROFILE_FRAME_IMAGE(image, width, height, offset, flip) AZO_PROFILE_TRACY_FRAME_IMAGE(image, width, height, offset, flip)

// SECTION_SETUP names a category. SECTION marks the enclosing scope as a program phase.
#define AZO_PROFILE_CATEGORY_LIFECYCLE			  1
#define AZO_PROFILE_CATEGORY_LEVEL				  2
#define AZO_PROFILE_CATEGORY_SUBSYSTEM			  3
#define AZO_PROFILE_SECTION_SETUP(category, name) AZO_PROFILE_TRACY_SECTION_SETUP(category, name)
#define AZO_PROFILE_SECTION(category, name)                                                                                                                    \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_SECTION(category, name)

// A section that outlives its scope. ENTER returns the id that LEAVE takes.
#define AZO_PROFILE_SECTION_ENTER(category, name) AZO_PROFILE_TRACY_SECTION_ENTER(category, name)
#define AZO_PROFILE_SECTION_LEAVE(id)			  AZO_PROFILE_TRACY_SECTION_LEAVE(id)

// Opens a zone named after the enclosing function.
#define AZO_PROFILE_FUNCTION()                                                                                                                                 \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_FUNCTION();                                                                                                                              \
	AZO_PROFILE_APPLE_ZONE(__func__)
#define AZO_PROFILE_FUNCTION_C(color)                                                                                                                          \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_FUNCTION_C(color);                                                                                                                       \
	AZO_PROFILE_APPLE_ZONE(__func__)
#define AZO_PROFILE_FUNCTION_S(depth)                                                                                                                          \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_FUNCTION_S(depth);                                                                                                                       \
	AZO_PROFILE_APPLE_ZONE(__func__)
#define AZO_PROFILE_FUNCTION_CS(color, depth)                                                                                                                  \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_FUNCTION_CS(color, depth);                                                                                                               \
	AZO_PROFILE_APPLE_ZONE(__func__)

// Opens a colored zone that also captures a callstack of the given depth.
#define AZO_PROFILE_ZONE_CS(name, color, depth)                                                                                                                \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_TRACY_ZONE_CS(name, color, depth);                                                                                                             \
	AZO_PROFILE_APPLE_ZONE(name)

// Opens a runtime-named zone with a callstack.
#define AZO_PROFILE_ZONE_DYNAMIC_S(namePtr, depth)                                                                                                             \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_BIND([[maybe_unused]] const ::azo::profiling::dynamic_name AZO_PROFILE_CONCAT(crnDynamicZoneName_, __LINE__){ (namePtr) });                    \
	AZO_PROFILE_TRACY_ZONE_DYNAMIC_S(AZO_PROFILE_CONCAT(crnDynamicZoneName_, __LINE__).c_str(), depth);                                                        \
	AZO_PROFILE_APPLE_ZONE(AZO_PROFILE_CONCAT(crnDynamicZoneName_, __LINE__).c_str())

// Binds the zone to var so one scope can hold several. Records nothing if active is false.
#define AZO_PROFILE_ZONE_NAMED(var, name, active)                                                                                                              \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_BIND([[maybe_unused]] const bool AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__) = (active));                                                     \
	AZO_PROFILE_TRACY_ZONE_NAMED(var, name, AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__));                                                                     \
	AZO_PROFILE_APPLE_ZONE_IF(name, AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__))
#define AZO_PROFILE_ZONE_NAMED_C(var, name, color, active)                                                                                                     \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_BIND([[maybe_unused]] const bool AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__) = (active));                                                     \
	AZO_PROFILE_TRACY_ZONE_NAMED_C(var, name, color, AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__));                                                            \
	AZO_PROFILE_APPLE_ZONE_IF(name, AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__))
#define AZO_PROFILE_ZONE_NAMED_S(var, name, depth, active)                                                                                                     \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_BIND([[maybe_unused]] const bool AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__) = (active));                                                     \
	AZO_PROFILE_TRACY_ZONE_NAMED_S(var, name, depth, AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__));                                                            \
	AZO_PROFILE_APPLE_ZONE_IF(name, AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__))
#define AZO_PROFILE_ZONE_NAMED_CS(var, name, color, depth, active)                                                                                             \
	AZO_PROFILE_SCOPE_CHECK;                                                                                                                                   \
	AZO_PROFILE_BIND([[maybe_unused]] const bool AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__) = (active));                                                     \
	AZO_PROFILE_TRACY_ZONE_NAMED_CS(var, name, color, depth, AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__));                                                    \
	AZO_PROFILE_APPLE_ZONE_IF(name, AZO_PROFILE_CONCAT(crnZoneActive_, __LINE__))

// Per-instance data for a zone opened with AZO_PROFILE_ZONE_NAMED.
#define AZO_PROFILE_ZONE_TEXT_V(var, text, size)                                                                                                               \
	AZO_PROFILE_TRACY_CALL(([[maybe_unused]] const char * const crnProfileText_, [[maybe_unused]] const auto crnProfileSize_),                                 \
		(text, size),                                                                                                                                          \
		if (crnProfileSize_ != 0) { AZO_PROFILE_TRACY_ZONE_TEXT_V(var, crnProfileText_, crnProfileSize_); })
#define AZO_PROFILE_ZONE_TEXT_VF(var, ...)		 AZO_PROFILE_TRACY_ZONE_TEXT_VF(var, __VA_ARGS__)
#define AZO_PROFILE_ZONE_NAME_V(var, text, size) AZO_PROFILE_TRACY_ZONE_NAME_V(var, text, size)
#define AZO_PROFILE_ZONE_NAME_VF(var, ...)		 AZO_PROFILE_TRACY_ZONE_NAME_VF(var, __VA_ARGS__)
#define AZO_PROFILE_ZONE_COLOR_V(var, color)	 AZO_PROFILE_TRACY_ZONE_COLOR_V(var, color)
#define AZO_PROFILE_ZONE_VALUE_V(var, value)	 AZO_PROFILE_TRACY_ZONE_VALUE_V(var, value)
#define AZO_PROFILE_ZONE_IS_ACTIVE_V(var)		 AZO_PROFILE_TRACY_ZONE_IS_ACTIVE_V(var)

// Messages that also capture a callstack.
#define AZO_PROFILE_MESSAGE_CS(text, color, depth)                                                                                                             \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_), (text), AZO_PROFILE_TRACY_MESSAGE_CS(crnProfileText_, color, depth);               \
		AZO_PROFILE_APPLE_MESSAGE(crnProfileText_);)
#define AZO_PROFILE_MESSAGE_TEXT_S(text, size, depth)                                                                                                          \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_, [[maybe_unused]] const auto crnProfileSize_),                                       \
		(text, size),                                                                                                                                          \
		AZO_PROFILE_TRACY_MESSAGE_TEXT_S(crnProfileText_, crnProfileSize_, depth);                                                                             \
		AZO_PROFILE_APPLE_MESSAGE_TEXT(crnProfileText_, crnProfileSize_);)
#define AZO_PROFILE_MESSAGE_TEXT_CS(text, size, color, depth)                                                                                                  \
	AZO_PROFILE_CALL(([[maybe_unused]] const char * const crnProfileText_, [[maybe_unused]] const auto crnProfileSize_),                                       \
		(text, size),                                                                                                                                          \
		AZO_PROFILE_TRACY_MESSAGE_TEXT_CS(crnProfileText_, crnProfileSize_, color, depth);                                                                     \
		AZO_PROFILE_APPLE_MESSAGE_TEXT(crnProfileText_, crnProfileSize_);)

// Arena reset that records where it happened.
#define AZO_PROFILE_MEMORY_DISCARD_S(pool, depth) AZO_PROFILE_TRACY_MEMORY_DISCARD_S(pool, depth)

// The port the Tracy client listens on. Zero until the socket binds.
#define AZO_PROFILE_PORT AZO_PROFILE_TRACY_PORT

// Thread and fiber groups. Tracy draws each group together on the timeline.
#define AZO_PROFILE_THREAD_GROUP_NONE	  0
#define AZO_PROFILE_THREAD_GROUP_JOBS	  1
#define AZO_PROFILE_THREAD_GROUP_IO		  2
#define AZO_PROFILE_THREAD_GROUP_SERVICE  3
#define AZO_PROFILE_THREAD_GROUP_BLOCKING 4

// Brackets callstack sampling. Needs AZOTH_CONFIG_TRACY_MANUAL_SAMPLING and BEGIN returns false where unsupported.
#define AZO_PROFILE_SAMPLING_BEGIN() AZO_PROFILE_TRACY_SAMPLING_BEGIN()
#define AZO_PROFILE_SAMPLING_END()	 AZO_PROFILE_TRACY_SAMPLING_END()

// Waits for a capture. Call once at start-up.
#define AZO_PROFILE_AWAIT_CAPTURE() AZO_PROFILE_TRACY_AWAIT_CAPTURE()
