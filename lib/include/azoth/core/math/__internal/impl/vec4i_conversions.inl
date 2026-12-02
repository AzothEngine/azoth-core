#pragma once

#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	constexpr vec4i_t::vec4i_t(vec4u_t const & v) AZO_NOEXCEPT
		: x(static_cast<std::int32_t>(v.x)),
		  y(static_cast<std::int32_t>(v.y)),
		  z(static_cast<std::int32_t>(v.z)),
		  w(static_cast<std::int32_t>(v.w))
	{
	}

	constexpr vec4u_t::vec4u_t(vec4i_t const & v) AZO_NOEXCEPT
		: x(static_cast<std::uint32_t>(v.x)),
		  y(static_cast<std::uint32_t>(v.y)),
		  z(static_cast<std::uint32_t>(v.z)),
		  w(static_cast<std::uint32_t>(v.w))
	{
	}

	inline vec4i_t::vec4i_t(vec4f_t const & v) AZO_NOEXCEPT
		: x(static_cast<std::int32_t>(v.x)),
		  y(static_cast<std::int32_t>(v.y)),
		  z(static_cast<std::int32_t>(v.z)),
		  w(static_cast<std::int32_t>(v.w))
	{
	}

	inline vec4i_t::vec4i_t(vec4d_t const & v) AZO_NOEXCEPT
		: x(static_cast<std::int32_t>(v.x)),
		  y(static_cast<std::int32_t>(v.y)),
		  z(static_cast<std::int32_t>(v.z)),
		  w(static_cast<std::int32_t>(v.w))
	{
	}

	inline vec4i_t::operator vec4f_t() const AZO_NOEXCEPT
	{
		return { static_cast<float>(x), static_cast<float>(y), static_cast<float>(z), static_cast<float>(w) };
	}

	inline vec4i_t::operator vec4d_t() const AZO_NOEXCEPT
	{
		return { static_cast<double>(x), static_cast<double>(y), static_cast<double>(z), static_cast<double>(w) };
	}

	inline vec4u_t::vec4u_t(vec4f_t const & v) AZO_NOEXCEPT
		: x(static_cast<std::uint32_t>(v.x)),
		  y(static_cast<std::uint32_t>(v.y)),
		  z(static_cast<std::uint32_t>(v.z)),
		  w(static_cast<std::uint32_t>(v.w))
	{
	}

	inline vec4u_t::vec4u_t(vec4d_t const & v) AZO_NOEXCEPT
		: x(static_cast<std::uint32_t>(v.x)),
		  y(static_cast<std::uint32_t>(v.y)),
		  z(static_cast<std::uint32_t>(v.z)),
		  w(static_cast<std::uint32_t>(v.w))
	{
	}

	inline vec4u_t::operator vec4f_t() const AZO_NOEXCEPT
	{
		return { static_cast<float>(x), static_cast<float>(y), static_cast<float>(z), static_cast<float>(w) };
	}

	inline vec4u_t::operator vec4d_t() const AZO_NOEXCEPT
	{
		return { static_cast<double>(x), static_cast<double>(y), static_cast<double>(z), static_cast<double>(w) };
	}
} // namespace azo::math
