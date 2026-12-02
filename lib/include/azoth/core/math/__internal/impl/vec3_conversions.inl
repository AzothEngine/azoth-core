#pragma once

#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	constexpr vec3f_t::vec3f_t(vec3d_t const & v) AZO_NOEXCEPT : x(static_cast<float>(v.x)), y(static_cast<float>(v.y)), z(static_cast<float>(v.z)) {}

	constexpr vec3d_t::vec3d_t(vec3f_t const & v) AZO_NOEXCEPT : x(static_cast<double>(v.x)), y(static_cast<double>(v.y)), z(static_cast<double>(v.z)) {}
} // namespace azo::math
