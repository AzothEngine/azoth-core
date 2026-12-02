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

// IWYU pragma: private, include "azoth/core/math/mat3.hpp"

#pragma once

#include "azoth/core/debug/assert.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/math/fwd.hpp" // IWYU pragma: export
#include "azoth/core/math/vec3.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/array.hpp"

#include <cstddef>
#include <utility>

namespace azo::math
{
	/**
	 * \brief Column-major with packed vec3 columns and scalar arithmetic.
	 */
	struct mat3f_t
	{
		azo::array<vec3f_t, 3> col{ vec3f_t{ 1, 0, 0 }, vec3f_t{ 0, 1, 0 }, vec3f_t{ 0, 0, 1 } };

		constexpr mat3f_t() = default;

		constexpr explicit mat3f_t(mat3d_t const & v) AZO_NOEXCEPT;

		explicit mat3f_t(mat4f_t const & m) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(mat3f_t const &) const = default;

		constexpr mat3f_t(vec3f_t const c0, vec3f_t const c1, vec3f_t const c2) : col{ c0, c1, c2 } {}

		[[nodiscard]] constexpr vec3f_t & operator[](int const c) &
		{
			AZO_ASSERT(c >= 0 && c < 3);

			return at(col, static_cast<std::size_t>(c));
		}

		[[nodiscard]] constexpr vec3f_t const & operator[](int const c) const &
		{
			AZO_ASSERT(c >= 0 && c < 3);

			return at(col, static_cast<std::size_t>(c));
		}

		[[nodiscard]] constexpr vec3f_t && operator[](int const c) &&
		{
			return std::move((*this)[c]);
		}

		[[nodiscard]] constexpr vec3f_t const && operator[](int const c) const &&
		{
			return std::move((*this)[c]);
		}

		// Element at row r and column c.
		[[nodiscard]] constexpr float const & operator()(int const r, int const c) const &
		{
			AZO_ASSERT(r >= 0 && r < 3 && c >= 0 && c < 3);

			return at(col, static_cast<std::size_t>(c))[r];
		}

		[[nodiscard]] constexpr float & operator()(int const r, int const c) &
		{
			AZO_ASSERT(r >= 0 && r < 3 && c >= 0 && c < 3);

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

		[[nodiscard]] static constexpr mat3f_t zero()
		{
			return { vec3f_t{}, vec3f_t{}, vec3f_t{} };
		}

		[[nodiscard]] static constexpr mat3f_t diagonal(vec3f_t const diagonal)
		{
			return { vec3f_t{ diagonal.x, 0, 0 }, vec3f_t{ 0, diagonal.y, 0 }, vec3f_t{ 0, 0, diagonal.z } };
		}

		[[nodiscard]] static constexpr mat3f_t diagonal(float const diagonal)
		{
			return mat3f_t::diagonal(vec3f_t{ diagonal });
		}

		[[nodiscard]] static constexpr mat3f_t identity()
		{
			return {};
		}
	};

	/**
	 * \brief Column-major with packed vec3 columns and scalar arithmetic.
	 */
	struct mat3d_t
	{
		azo::array<vec3d_t, 3> col{ vec3d_t{ 1, 0, 0 }, vec3d_t{ 0, 1, 0 }, vec3d_t{ 0, 0, 1 } };

		constexpr mat3d_t() = default;

		constexpr explicit mat3d_t(mat3f_t const & v) AZO_NOEXCEPT;

		explicit mat3d_t(mat4d_t const & m) AZO_NOEXCEPT;

		[[nodiscard]] constexpr bool operator==(mat3d_t const &) const = default;

		constexpr mat3d_t(vec3d_t const c0, vec3d_t const c1, vec3d_t const c2) : col{ c0, c1, c2 } {}

		[[nodiscard]] constexpr vec3d_t & operator[](int const c) &
		{
			AZO_ASSERT(c >= 0 && c < 3);

			return at(col, static_cast<std::size_t>(c));
		}

		[[nodiscard]] constexpr vec3d_t const & operator[](int const c) const &
		{
			AZO_ASSERT(c >= 0 && c < 3);

			return at(col, static_cast<std::size_t>(c));
		}

		[[nodiscard]] constexpr vec3d_t && operator[](int const c) &&
		{
			return std::move((*this)[c]);
		}

		[[nodiscard]] constexpr vec3d_t const && operator[](int const c) const &&
		{
			return std::move((*this)[c]);
		}

		// Element at row r and column c.
		[[nodiscard]] constexpr double const & operator()(int const r, int const c) const &
		{
			AZO_ASSERT(r >= 0 && r < 3 && c >= 0 && c < 3);

			return at(col, static_cast<std::size_t>(c))[r];
		}

		[[nodiscard]] constexpr double & operator()(int const r, int const c) &
		{
			AZO_ASSERT(r >= 0 && r < 3 && c >= 0 && c < 3);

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

		[[nodiscard]] static constexpr mat3d_t zero()
		{
			return { vec3d_t{}, vec3d_t{}, vec3d_t{} };
		}

		[[nodiscard]] static constexpr mat3d_t diagonal(vec3d_t const diagonal)
		{
			return { vec3d_t{ diagonal.x, 0, 0 }, vec3d_t{ 0, diagonal.y, 0 }, vec3d_t{ 0, 0, diagonal.z } };
		}

		[[nodiscard]] static constexpr mat3d_t diagonal(double const diagonal)
		{
			return mat3d_t::diagonal(vec3d_t{ diagonal });
		}

		[[nodiscard]] static constexpr mat3d_t identity()
		{
			return {};
		}
	};

} // namespace azo::math
