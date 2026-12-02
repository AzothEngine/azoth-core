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
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/math/__detail/scalar_math.hpp"
#include "azoth/core/stl/array.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <type_traits>
#include <utility>

namespace azo::math::detail_math
{
	template <int Dimension, class Matrix>
	[[nodiscard]] AZO_FORCE_INLINE constexpr decltype(auto) inverse_entry(Matrix & matrix, int const column, int const row) AZO_NOEXCEPT_EXPR(matrix[column][row])
	{
		if constexpr (Dimension == 4)
		{
			return matrix[row][column];
		}
		else
		{
			return matrix[column][row];
		}
	}

	template <int Dimension, class Matrix, class Scalar>
	[[nodiscard]] AZO_FORCE_INLINE constexpr bool eliminate_column(
		Matrix & coefficients, Matrix & inverted, azo::array<Scalar, Dimension> & rowScales, int const column, Scalar const relativeTolerance)
	{
		int pivotRow = column;
		Scalar pivotRatio{};
		for (int row = column; row < Dimension; ++row)
		{
			Scalar const ratio = abs(inverse_entry<Dimension>(coefficients, column, row)) / rowScales[static_cast<std::size_t>(row)];
			if (ratio > pivotRatio)
			{
				pivotRatio = ratio;
				pivotRow   = row;
			}
		}

		if (!(pivotRatio > relativeTolerance))
		{
			return false;
		}

		if (pivotRow != column)
		{
			for (int entry = 0; entry < Dimension; ++entry)
			{
				std::swap(inverse_entry<Dimension>(coefficients, entry, column), inverse_entry<Dimension>(coefficients, entry, pivotRow));
				std::swap(inverse_entry<Dimension>(inverted, entry, column), inverse_entry<Dimension>(inverted, entry, pivotRow));
			}

			std::swap(rowScales[static_cast<std::size_t>(column)], rowScales[static_cast<std::size_t>(pivotRow)]);
		}

		Scalar const pivot = inverse_entry<Dimension>(coefficients, column, column);
		for (int entry = 0; entry < Dimension; ++entry)
		{
			inverse_entry<Dimension>(coefficients, entry, column) /= pivot;
			inverse_entry<Dimension>(inverted, entry, column) /= pivot;
		}

		for (int row = 0; row < Dimension; ++row)
		{
			if (row == column)
			{
				continue;
			}

			Scalar const factor = inverse_entry<Dimension>(coefficients, column, row);
			for (int entry = 0; entry < Dimension; ++entry)
			{
				inverse_entry<Dimension>(coefficients, entry, row) -= factor * inverse_entry<Dimension>(coefficients, entry, column);
				inverse_entry<Dimension>(inverted, entry, row) -= factor * inverse_entry<Dimension>(inverted, entry, column);
			}
		}

		return true;
	}

	template <int Dimension, class Matrix>
	[[nodiscard]] constexpr std::optional<Matrix> try_inverse(Matrix const & matrix, std::remove_cvref_t<decltype(matrix(0, 0))> const relativeTolerance)
	{
		if (!(relativeTolerance >= 0) || !is_finite(relativeTolerance))
		{
			return std::nullopt;
		}

		using scalar		= std::remove_cvref_t<decltype(matrix(0, 0))>;
		Matrix coefficients = matrix;
		Matrix inverted{};
		azo::array<scalar, Dimension> rowScales{};
		for (int row = 0; row < Dimension; ++row)
		{
			for (int column = 0; column < Dimension; ++column)
			{
				scalar const entry = matrix[column][row];
				if (!is_finite(entry))
				{
					return std::nullopt;
				}

				inverse_entry<Dimension>(coefficients, column, row) = entry;

				rowScales[static_cast<std::size_t>(row)] = (std::max)(rowScales[static_cast<std::size_t>(row)], abs(entry));
			}

			if (rowScales[static_cast<std::size_t>(row)] == 0)
			{
				return std::nullopt;
			}
		}

		for (int column = 0; column < Dimension; ++column)
		{
			if (!eliminate_column<Dimension>(coefficients, inverted, rowScales, column, relativeTolerance))
			{
				return std::nullopt;
			}
		}

		Matrix inverse{};
		for (int column = 0; column < Dimension; ++column)
		{
			for (int row = 0; row < Dimension; ++row)
			{
				if (!is_finite(inverse_entry<Dimension>(coefficients, column, row)) || !is_finite(inverse_entry<Dimension>(inverted, column, row)))
				{
					return std::nullopt;
				}

				inverse[column][row] = inverse_entry<Dimension>(inverted, column, row);
			}
		}

		return inverse;
	}
} // namespace azo::math::detail_math
