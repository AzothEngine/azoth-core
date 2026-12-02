#pragma once

#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	inline vec3i_t::vec3i_t(vec3f_t const & v) AZO_NOEXCEPT
		: x(static_cast<std::int32_t>(v.x)),
		  y(static_cast<std::int32_t>(v.y)),
		  z(static_cast<std::int32_t>(v.z))
	{
	}

	inline vec3i_t::vec3i_t(vec3d_t const & v) AZO_NOEXCEPT
		: x(static_cast<std::int32_t>(v.x)),
		  y(static_cast<std::int32_t>(v.y)),
		  z(static_cast<std::int32_t>(v.z))
	{
	}

	inline vec3i_t::operator vec3f_t() const AZO_NOEXCEPT
	{
		return { static_cast<float>(x), static_cast<float>(y), static_cast<float>(z) };
	}

	inline vec3i_t::operator vec3d_t() const AZO_NOEXCEPT
	{
		return { static_cast<double>(x), static_cast<double>(y), static_cast<double>(z) };
	}
} // namespace azo::math
