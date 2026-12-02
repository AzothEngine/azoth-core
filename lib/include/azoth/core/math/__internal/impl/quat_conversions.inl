#pragma once

#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	constexpr quatf_t::quatf_t(quatd_t const & v) AZO_NOEXCEPT
		: x(static_cast<float>(v.x)),
		  y(static_cast<float>(v.y)),
		  z(static_cast<float>(v.z)),
		  w(static_cast<float>(v.w))
	{
	}

	constexpr quatd_t::quatd_t(quatf_t const & v) AZO_NOEXCEPT
		: x(static_cast<double>(v.x)),
		  y(static_cast<double>(v.y)),
		  z(static_cast<double>(v.z)),
		  w(static_cast<double>(v.w))
	{
	}
} // namespace azo::math
