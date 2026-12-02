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
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/math/fwd.hpp"
#include "azoth/core/math/vec4.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <cstdint>
#include <limits>
#include <utility>

namespace azo::math
{
	/**
	 * \brief Four 32-bit integer lanes on a 16-byte boundary (the layout of a shader int4).
	 */
	struct alignas(16) vec4i_t
	{
		std::int32_t x{ 0 };
		std::int32_t y{ 0 };
		std::int32_t z{ 0 };
		std::int32_t w{ 0 };

		constexpr vec4i_t() = default;

		constexpr explicit vec4i_t(std::int32_t const s) : x(s), y(s), z(s), w(s) {}

		constexpr vec4i_t(std::int32_t const x, std::int32_t const y, std::int32_t const z, std::int32_t const w) : x(x), y(y), z(z), w(w) {}

		constexpr explicit vec4i_t(vec4u_t const & v) AZO_NOEXCEPT;

		explicit vec4i_t(vec4f_t const & v) AZO_NOEXCEPT;

		explicit vec4i_t(vec4d_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] explicit operator vec4f_t() const AZO_NOEXCEPT;

		[[nodiscard]] explicit operator vec4d_t() const AZO_NOEXCEPT;

		[[nodiscard]] constexpr std::int32_t & operator[](int const i) &
		{
			AZO_ASSERT(i >= 0 && i < 4);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			case 2:	 return z;
			default: return w;
			}
		}

		[[nodiscard]] constexpr std::int32_t const & operator[](int const i) const &
		{
			AZO_ASSERT(i >= 0 && i < 4);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			case 2:	 return z;
			default: return w;
			}
		}

		[[nodiscard]] constexpr std::int32_t && operator[](int const i) &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] constexpr std::int32_t const && operator[](int const i) const &&
		{
			return std::move((*this)[i]);
		}
	};

	/**
	 * \brief Four 32-bit unsigned lanes on a 16-byte boundary (the layout of a shader uint4).
	 */
	struct alignas(16) vec4u_t
	{
		std::uint32_t x{ 0 };
		std::uint32_t y{ 0 };
		std::uint32_t z{ 0 };
		std::uint32_t w{ 0 };

		constexpr vec4u_t() = default;

		constexpr explicit vec4u_t(std::uint32_t const s) : x(s), y(s), z(s), w(s) {}

		constexpr vec4u_t(std::uint32_t const x, std::uint32_t const y, std::uint32_t const z, std::uint32_t const w) : x(x), y(y), z(z), w(w) {}

		constexpr explicit vec4u_t(vec4i_t const & v) AZO_NOEXCEPT;

		explicit vec4u_t(vec4f_t const & v) AZO_NOEXCEPT;

		explicit vec4u_t(vec4d_t const & v) AZO_NOEXCEPT;

		[[nodiscard]] explicit operator vec4f_t() const AZO_NOEXCEPT;

		[[nodiscard]] explicit operator vec4d_t() const AZO_NOEXCEPT;

		[[nodiscard]] constexpr std::uint32_t & operator[](int const i) &
		{
			AZO_ASSERT(i >= 0 && i < 4);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			case 2:	 return z;
			default: return w;
			}
		}

		[[nodiscard]] constexpr std::uint32_t const & operator[](int const i) const &
		{
			AZO_ASSERT(i >= 0 && i < 4);
			switch (i)
			{
			case 0:	 return x;
			case 1:	 return y;
			case 2:	 return z;
			default: return w;
			}
		}

		[[nodiscard]] constexpr std::uint32_t && operator[](int const i) &&
		{
			return std::move((*this)[i]);
		}

		[[nodiscard]] constexpr std::uint32_t const && operator[](int const i) const &&
		{
			return std::move((*this)[i]);
		}
	};

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool operator==(vec4i_t const a, vec4i_t const b)
	{
		return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr bool operator==(vec4u_t const a, vec4u_t const b)
	{
		return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
	}
} // namespace azo::math

#include "azoth/core/math/__internal/impl/vec4i_conversions.inl"

namespace azo::math
{

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator+(vec4i_t const a, vec4i_t const b)
	{
		return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator-(vec4i_t const a, vec4i_t const b)
	{
		return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t operator+(vec4u_t const a, vec4u_t const b)
	{
		return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t operator-(vec4u_t const a, vec4u_t const b)
	{
		return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator*(vec4i_t const a, vec4i_t const b)
	{
		return { a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator*(vec4i_t const a, std::int32_t const b)
	{
		return { a.x * b, a.y * b, a.z * b, a.w * b };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator/(vec4i_t const a, vec4i_t const b)
	{
		constexpr auto minimum = std::numeric_limits<std::int32_t>::lowest();
		if (b.x == 0 || b.y == 0 || b.z == 0 || b.w == 0 || (b.x == -1 && a.x == minimum) || (b.y == -1 && a.y == minimum) || (b.z == -1 && a.z == minimum) ||
			(b.w == -1 && a.w == minimum)) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0 && b.y != 0 && b.z != 0 && b.w != 0 && (b.x != -1 || a.x != minimum) && (b.y != -1 || a.y != minimum) &&
						(b.z != -1 || a.z != minimum) && (b.w != -1 || a.w != minimum));
		}

		return { a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator/(vec4i_t const a, std::int32_t const b)
	{
		constexpr auto minimum = std::numeric_limits<std::int32_t>::lowest();
		if (b == 0 || (b == -1 && (a.x == minimum || a.y == minimum || a.z == minimum || a.w == minimum))) [[unlikely]]
		{
			AZO_ENFORCE(b != 0 && (b != -1 || (a.x != minimum && a.y != minimum && a.z != minimum && a.w != minimum)));
		}

		return { a.x / b, a.y / b, a.z / b, a.w / b };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator%(vec4i_t const a, vec4i_t const b)
	{
		constexpr auto minimum = std::numeric_limits<std::int32_t>::lowest();
		if (b.x == 0 || b.y == 0 || b.z == 0 || b.w == 0 || (b.x == -1 && a.x == minimum) || (b.y == -1 && a.y == minimum) || (b.z == -1 && a.z == minimum) ||
			(b.w == -1 && a.w == minimum)) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0 && b.y != 0 && b.z != 0 && b.w != 0 && (b.x != -1 || a.x != minimum) && (b.y != -1 || a.y != minimum) &&
						(b.z != -1 || a.z != minimum) && (b.w != -1 || a.w != minimum));
		}

		return { a.x % b.x, a.y % b.y, a.z % b.z, a.w % b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator%(vec4i_t const a, std::int32_t const b)
	{
		constexpr auto minimum = std::numeric_limits<std::int32_t>::lowest();
		if (b == 0 || (b == -1 && (a.x == minimum || a.y == minimum || a.z == minimum || a.w == minimum))) [[unlikely]]
		{
			AZO_ENFORCE(b != 0 && (b != -1 || (a.x != minimum && a.y != minimum && a.z != minimum && a.w != minimum)));
		}

		return { a.x % b, a.y % b, a.z % b, a.w % b };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator*(std::int32_t const s, vec4i_t const a)
	{
		return a * s;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t operator-(vec4i_t const a)
	{
		return { -a.x, -a.y, -a.z, -a.w };
	}

	AZO_FORCE_INLINE constexpr vec4i_t & operator+=(vec4i_t & a, vec4i_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4i_t & operator-=(vec4i_t & a, vec4i_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4i_t & operator*=(vec4i_t & a, vec4i_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4i_t & operator*=(vec4i_t & a, std::int32_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4i_t & operator/=(vec4i_t & a, vec4i_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4i_t & operator/=(vec4i_t & a, std::int32_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4i_t & operator%=(vec4i_t & a, vec4i_t const b)
	{
		a = a % b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4i_t & operator%=(vec4i_t & a, std::int32_t const b)
	{
		a = a % b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t (min)(vec4i_t const a, vec4i_t const b)
	{
		return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z, a.w < b.w ? a.w : b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4i_t (max)(vec4i_t const a, vec4i_t const b)
	{
		return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z, a.w > b.w ? a.w : b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t operator*(vec4u_t const a, vec4u_t const b)
	{
		return { a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t operator*(vec4u_t const a, std::uint32_t const b)
	{
		return { a.x * b, a.y * b, a.z * b, a.w * b };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t operator/(vec4u_t const a, vec4u_t const b)
	{
		if (b.x == 0u || b.y == 0u || b.z == 0u || b.w == 0u) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0u && b.y != 0u && b.z != 0u && b.w != 0u);
		}

		return { a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t operator/(vec4u_t const a, std::uint32_t const b)
	{
		if (b == 0u) [[unlikely]]
		{
			AZO_ENFORCE((b != 0u));
		}

		return { a.x / b, a.y / b, a.z / b, a.w / b };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t operator%(vec4u_t const a, vec4u_t const b)
	{
		if (b.x == 0u || b.y == 0u || b.z == 0u || b.w == 0u) [[unlikely]]
		{
			AZO_ENFORCE(b.x != 0u && b.y != 0u && b.z != 0u && b.w != 0u);
		}

		return { a.x % b.x, a.y % b.y, a.z % b.z, a.w % b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t operator%(vec4u_t const a, std::uint32_t const b)
	{
		if (b == 0u) [[unlikely]]
		{
			AZO_ENFORCE((b != 0u));
		}

		return { a.x % b, a.y % b, a.z % b, a.w % b };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t operator*(std::uint32_t const s, vec4u_t const a)
	{
		return a * s;
	}

	AZO_FORCE_INLINE constexpr vec4u_t & operator+=(vec4u_t & a, vec4u_t const b)
	{
		a = a + b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4u_t & operator-=(vec4u_t & a, vec4u_t const b)
	{
		a = a - b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4u_t & operator*=(vec4u_t & a, vec4u_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4u_t & operator*=(vec4u_t & a, std::uint32_t const b)
	{
		a = a * b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4u_t & operator/=(vec4u_t & a, vec4u_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4u_t & operator/=(vec4u_t & a, std::uint32_t const b)
	{
		a = a / b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4u_t & operator%=(vec4u_t & a, vec4u_t const b)
	{
		a = a % b;

		return a;
	}

	AZO_FORCE_INLINE constexpr vec4u_t & operator%=(vec4u_t & a, std::uint32_t const b)
	{
		a = a % b;

		return a;
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t (min)(vec4u_t const a, vec4u_t const b)
	{
		return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z, a.w < b.w ? a.w : b.w };
	}

	[[nodiscard]] AZO_FORCE_INLINE constexpr vec4u_t (max)(vec4u_t const a, vec4u_t const b)
	{
		return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z, a.w > b.w ? a.w : b.w };
	}

} // namespace azo::math
