#pragma once

#include "azoth/base/pp/noexcept.hpp"

namespace azo::math
{
	constexpr vec2f_t::vec2f_t(vec2d_t const & v) AZO_NOEXCEPT : x(static_cast<float>(v.x)), y(static_cast<float>(v.y)) {}

	constexpr vec2d_t::vec2d_t(vec2f_t const & v) AZO_NOEXCEPT : x(static_cast<double>(v.x)), y(static_cast<double>(v.y)) {}
} // namespace azo::math
