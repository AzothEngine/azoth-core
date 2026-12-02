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

// IWYU pragma: private, include "azoth/core/math/mat4.hpp"

#pragma once

#include "azoth/core/debug/assert.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/math/fwd.hpp" // IWYU pragma: export
#include "azoth/core/math/vec4.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/array.hpp"

#include <cstddef>
#include <utility>

namespace azo::math
{
	/**
	 * \brief Column-major with contiguous vec4 columns. Use M * v and post-multiply.
	 */
	struct alignas(16) mat4f_t
	{
		azo::array<vec4f_t, 4> col
		{
			vec4f_t{ 1, 0, 0, 0 },
			vec4f_t{ 0, 1, 0, 0 },
			vec4f_t{ 0, 0, 1, 0 },
			vec4f_t{ 0, 0, 0, 1 },
		};

		constexpr mat4f_t() = default;

		constexpr explicit mat4f_t(mat4d_t const & v) AZO_NOEXCEPT;

		explicit mat4f_t(mat3f_t const & m) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(mat4f_t const &) const = default;

		constexpr mat4f_t(vec4f_t const c0, vec4f_t const c1, vec4f_t const c2, vec4f_t const c3)
			: col{
				  c0,
				  c1,
				  c2,
				  c3,
			  }
		{
		}

		[[nodiscard]] constexpr vec4f_t & operator[](int const c) &
		{
			AZO_ASSERT(c >= 0 && c < 4);

			return at(col, static_cast<std::size_t>(c));
		}

		[[nodiscard]] constexpr vec4f_t const & operator[](int const c) const &
		{
			AZO_ASSERT(c >= 0 && c < 4);

			return at(col, static_cast<std::size_t>(c));
		}

		[[nodiscard]] constexpr vec4f_t && operator[](int const c) &&
		{
			return std::move((*this)[c]);
		}

		[[nodiscard]] constexpr vec4f_t const && operator[](int const c) const &&
		{
			return std::move((*this)[c]);
		}

		// Element at row r and column c.
		[[nodiscard]] constexpr float const & operator()(int const r, int const c) const &
		{
			AZO_ASSERT(r >= 0 && r < 4 && c >= 0 && c < 4);

			return at(col, static_cast<std::size_t>(c))[r];
		}

		[[nodiscard]] constexpr float & operator()(int const r, int const c) &
		{
			AZO_ASSERT(r >= 0 && r < 4 && c >= 0 && c < 4);

			return at(col, static_cast<std::size_t>(c))[r];
		}

		[[nodiscard]] constexpr float operator()(int const r, int const c) &&
		{
			return (*this)(r, c);
		}

		[[nodiscard]] constexpr float operator()(int const r, int const c) const &&
		{
			return (*this)(r, c);
		}

		[[nodiscard]] static constexpr mat4f_t zero()
		{
			return { vec4f_t{}, vec4f_t{}, vec4f_t{}, vec4f_t{} };
		}

		[[nodiscard]] static constexpr mat4f_t diagonal(vec4f_t const diagonal)
		{
			return { vec4f_t{ diagonal.x, 0, 0, 0 }, vec4f_t{ 0, diagonal.y, 0, 0 }, vec4f_t{ 0, 0, diagonal.z, 0 }, vec4f_t{ 0, 0, 0, diagonal.w } };
		}

		[[nodiscard]] static constexpr mat4f_t diagonal(float const diagonal)
		{
			return mat4f_t::diagonal(vec4f_t{ diagonal });
		}

		[[nodiscard]] static constexpr mat4f_t identity()
		{
			return {};
		}
	};

	/**
	 * \brief Column-major with contiguous vec4 columns. Use M * v and post-multiply.
	 */
	struct alignas(32) mat4d_t
	{
		azo::array<vec4d_t, 4> col
		{
			vec4d_t{ 1, 0, 0, 0 },
			vec4d_t{ 0, 1, 0, 0 },
			vec4d_t{ 0, 0, 1, 0 },
			vec4d_t{ 0, 0, 0, 1 },
		};

		constexpr mat4d_t() = default;

		constexpr explicit mat4d_t(mat4f_t const & v) AZO_NOEXCEPT;

		explicit mat4d_t(mat3d_t const & m) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(mat4d_t const &) const = default;

		constexpr mat4d_t(vec4d_t const c0, vec4d_t const c1, vec4d_t const c2, vec4d_t const c3)
			: col{
				  c0,
				  c1,
				  c2,
				  c3,
			  }
		{
		}

		[[nodiscard]] constexpr vec4d_t & operator[](int const c) &
		{
			AZO_ASSERT(c >= 0 && c < 4);

			return at(col, static_cast<std::size_t>(c));
		}

		[[nodiscard]] constexpr vec4d_t const & operator[](int const c) const &
		{
			AZO_ASSERT(c >= 0 && c < 4);

			return at(col, static_cast<std::size_t>(c));
		}

		[[nodiscard]] constexpr vec4d_t && operator[](int const c) &&
		{
			return std::move((*this)[c]);
		}

		[[nodiscard]] constexpr vec4d_t const && operator[](int const c) const &&
		{
			return std::move((*this)[c]);
		}

		// Element at row r and column c.
		[[nodiscard]] constexpr double const & operator()(int const r, int const c) const &
		{
			AZO_ASSERT(r >= 0 && r < 4 && c >= 0 && c < 4);

			return at(col, static_cast<std::size_t>(c))[r];
		}

		[[nodiscard]] constexpr double & operator()(int const r, int const c) &
		{
			AZO_ASSERT(r >= 0 && r < 4 && c >= 0 && c < 4);

			return at(col, static_cast<std::size_t>(c))[r];
		}

		[[nodiscard]] constexpr double operator()(int const r, int const c) &&
		{
			return (*this)(r, c);
		}

		[[nodiscard]] constexpr double operator()(int const r, int const c) const &&
		{
			return (*this)(r, c);
		}

		[[nodiscard]] static constexpr mat4d_t zero()
		{
			return { vec4d_t{}, vec4d_t{}, vec4d_t{}, vec4d_t{} };
		}

		[[nodiscard]] static constexpr mat4d_t diagonal(vec4d_t const diagonal)
		{
			return { vec4d_t{ diagonal.x, 0, 0, 0 }, vec4d_t{ 0, diagonal.y, 0, 0 }, vec4d_t{ 0, 0, diagonal.z, 0 }, vec4d_t{ 0, 0, 0, diagonal.w } };
		}

		[[nodiscard]] static constexpr mat4d_t diagonal(double const diagonal)
		{
			return mat4d_t::diagonal(vec4d_t{ diagonal });
		}

		[[nodiscard]] static constexpr mat4d_t identity()
		{
			return {};
		}
	};

} // namespace azo::math
