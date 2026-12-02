#include "azoth/base/pp/discard.hpp"
#include "azoth/core/math/mat4.hpp"
#include "azoth/core/stl/array.hpp"

#include <gtest/gtest.h>

#include <bit>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <type_traits>

using namespace azo::math;

namespace
{
	template <class Matrix>
	class math_mat4_inverse : public testing::Test
	{
	public:
		using scalar = std::remove_cvref_t<decltype(Matrix{}(0, 0))>;

		static constexpr Matrix matrix()
		{
			Matrix m{};
			m(0, 1) = 2;
			m(0, 3) = 3;
			m(1, 2) = 4;
			m(2, 3) = 5;

			return m;
		}

		static constexpr Matrix expected_inverse()
		{
			Matrix m{};
			m(0, 1) = -2;
			m(0, 2) = 8;
			m(0, 3) = -43;
			m(1, 2) = -4;
			m(1, 3) = 20;
			m(2, 3) = -5;

			return m;
		}

		static void expect_same_entries(Matrix const & actual, Matrix const & expected)
		{
			for (int row = 0; row < 4; ++row)
			{
				for (int column = 0; column < 4; ++column)
				{
					using bytes = azo::array<std::byte, sizeof(scalar)>;
					EXPECT_EQ(std::bit_cast<bytes>(actual(row, column)), std::bit_cast<bytes>(expected(row, column)));
				}
			}
		}

		static void expect_failure(Matrix const & m, scalar tolerance = std::numeric_limits<scalar>::epsilon() * 4)
		{
			Matrix const sentinel = matrix();
			Matrix output		  = sentinel;
			EXPECT_FALSE(try_inverse(m, output, tolerance));
			expect_same_entries(output, sentinel);
			EXPECT_FALSE(try_inverse_transpose(m, output, tolerance));
			expect_same_entries(output, sentinel);

			Matrix aliased = m;
			EXPECT_FALSE(try_inverse(aliased, aliased, tolerance));
			expect_same_entries(aliased, m);
			EXPECT_FALSE(try_inverse_transpose(aliased, aliased, tolerance));
			expect_same_entries(aliased, m);
		}
	};

	template <class Matrix>
	constexpr bool constant_inverse()
	{
		using fixture		  = math_mat4_inverse<Matrix>;
		using scalar		  = typename fixture::scalar;
		Matrix const m		  = fixture::matrix();
		Matrix const expected = fixture::expected_inverse();
		if (inverse(m) != expected || inverse_unchecked(m) != expected || inverse_transpose(m) != transpose(expected) ||
			inverse_transpose_unchecked(m) != transpose(expected))
		{
			return false;
		}

		Matrix output{};
		if (!try_inverse(Matrix::diagonal(scalar{ 2 }), output) || output != Matrix::diagonal(scalar{ 0.5 }) ||
			!try_inverse_transpose(Matrix::diagonal(scalar{ 2 }), output) || output != Matrix::diagonal(scalar{ 0.5 }))
		{
			return false;
		}

		Matrix const sentinel = output;
		if (try_inverse(Matrix::zero(), output) || output != sentinel || try_inverse_transpose(Matrix::zero(), output) || output != sentinel)
		{
			return false;
		}

		Matrix aliased = Matrix::zero();

		return !try_inverse(aliased, aliased) && aliased == Matrix::zero() && !try_inverse_transpose(aliased, aliased) && aliased == Matrix::zero();
	}

	static_assert(constant_inverse<mat4f_t>());
	static_assert(constant_inverse<mat4d_t>());

	using mat4_inverse_types = testing::Types<mat4f_t, mat4d_t>;
	TYPED_TEST_SUITE(math_mat4_inverse, mat4_inverse_types);

	TYPED_TEST(math_mat4_inverse, AllVariantsMatchKnownNonsymmetricInverse)
	{
		using matrix		   = TypeParam;
		using scalar		   = typename TestFixture::scalar;
		matrix const m		   = TestFixture::matrix();
		matrix const expected  = TestFixture::expected_inverse();
		scalar const tolerance = std::numeric_limits<scalar>::epsilon() * scalar{ 512 };
		EXPECT_EQ(m * expected, matrix::identity());
		EXPECT_EQ(expected * m, matrix::identity());
		EXPECT_TRUE(approx_equal(inverse(m), expected, tolerance, tolerance));
		EXPECT_TRUE(approx_equal(inverse_unchecked(m), expected, tolerance, tolerance));
		EXPECT_TRUE(approx_equal(inverse_transpose(m), transpose(expected), tolerance, tolerance));
		EXPECT_TRUE(approx_equal(inverse_transpose_unchecked(m), transpose(expected), tolerance, tolerance));

		matrix output{};
		ASSERT_TRUE(try_inverse(m, output));
		EXPECT_TRUE(approx_equal(output, expected, tolerance, tolerance));
		EXPECT_TRUE(approx_equal(m * output, matrix::identity(), tolerance, tolerance));
		EXPECT_TRUE(approx_equal(output * m, matrix::identity(), tolerance, tolerance));
		ASSERT_TRUE(try_inverse_transpose(m, output));
		EXPECT_TRUE(approx_equal(output, transpose(expected), tolerance, tolerance));

		matrix aliased = m;
		ASSERT_TRUE(try_inverse(aliased, aliased));
		EXPECT_TRUE(approx_equal(aliased, expected, tolerance, tolerance));
		aliased = m;
		ASSERT_TRUE(try_inverse_transpose(aliased, aliased));
		EXPECT_TRUE(approx_equal(aliased, transpose(expected), tolerance, tolerance));
	}

	TYPED_TEST(math_mat4_inverse, FailedTryVariantsPreserveOutputAndAliasedInput)
	{
		using matrix = TypeParam;
		using scalar = typename TestFixture::scalar;
		TestFixture::expect_failure(matrix::zero());
		matrix duplicate{};
		duplicate[1] = duplicate[0];
		TestFixture::expect_failure(duplicate);
		matrix nearSingular{};
		nearSingular(1, 0) = 1;
		nearSingular(1, 1) = std::numeric_limits<scalar>::epsilon();
		TestFixture::expect_failure(nearSingular);
		TestFixture::expect_failure(matrix::diagonal(std::numeric_limits<scalar>::denorm_min()));
		TestFixture::expect_failure(matrix{}, scalar{ -1 });
		for (scalar const invalid :
			{ std::numeric_limits<scalar>::infinity(), -std::numeric_limits<scalar>::infinity(), std::numeric_limits<scalar>::quiet_NaN() })
		{
			TestFixture::expect_failure(matrix{}, invalid);
			for (int row = 0; row < 4; ++row)
			{
				for (int column = 0; column < 4; ++column)
				{
					matrix nonfinite{};
					nonfinite(row, column) = invalid;
					TestFixture::expect_failure(nonfinite);
				}
			}
		}
	}

	TYPED_TEST(math_mat4_inverse, TryVariantsAcceptZeroToleranceAndExtremeUniformScale)
	{
		using matrix = TypeParam;
		using scalar = typename TestFixture::scalar;
		matrix nearSingular{};
		nearSingular(1, 0) = 1;
		nearSingular(1, 1) = std::numeric_limits<scalar>::epsilon();
		matrix output{};
		ASSERT_TRUE(try_inverse(nearSingular, output, scalar{ 0 }));
		EXPECT_EQ(nearSingular * output, matrix::identity());
		ASSERT_TRUE(try_inverse_transpose(nearSingular, output, scalar{ 0 }));
		EXPECT_EQ(nearSingular * transpose(output), matrix::identity());

		for (scalar const scale : { std::numeric_limits<scalar>::min() * scalar{ 16 }, std::numeric_limits<scalar>::max() / scalar{ 16 } })
		{
			matrix const m		   = matrix::diagonal(scale);
			scalar const tolerance = std::numeric_limits<scalar>::epsilon() * scalar{ 16 };
			ASSERT_TRUE(try_inverse(m, output));
			EXPECT_TRUE(approx_equal(m * output, matrix::identity(), tolerance, scalar{ 0 }));
			ASSERT_TRUE(try_inverse_transpose(m, output));
			EXPECT_TRUE(approx_equal(m * transpose(output), matrix::identity(), tolerance, scalar{ 0 }));
		}
	}

	TYPED_TEST(math_mat4_inverse, SingularFastInverseChecksOnlyInDebug)
	{
		using matrix = TypeParam;
#ifndef NDEBUG
		EXPECT_DEATH(AZO_DISCARD(inverse(matrix::zero())), "");
		EXPECT_DEATH(AZO_DISCARD(inverse_transpose(matrix::zero())), "");
#else
		using scalar = typename TestFixture::scalar;
		EXPECT_EXIT(
			{
				[[maybe_unused]] volatile scalar value = inverse(matrix::zero())(0, 0);
				std::_Exit(0);
			},
			testing::ExitedWithCode(0),
			"");
		EXPECT_EXIT(
			{
				[[maybe_unused]] volatile scalar value = inverse_transpose(matrix::zero())(0, 0);
				std::_Exit(0);
			},
			testing::ExitedWithCode(0),
			"");
#endif
	}

	TYPED_TEST(math_mat4_inverse, UncheckedVariantsDoNotAssertOutsideTheirDomain)
	{
		using matrix = TypeParam;
		using scalar = typename TestFixture::scalar;
		EXPECT_EXIT(
			{
				[[maybe_unused]] volatile scalar value = inverse_unchecked(matrix::zero())(0, 0);
				std::_Exit(0);
			},
			testing::ExitedWithCode(0),
			"");
		EXPECT_EXIT(
			{
				[[maybe_unused]] volatile scalar value = inverse_transpose_unchecked(matrix::zero())(0, 0);
				std::_Exit(0);
			},
			testing::ExitedWithCode(0),
			"");
	}
} // namespace
