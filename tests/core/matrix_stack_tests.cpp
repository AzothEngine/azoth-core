#include "azoth/core/math/matrix_stack.hpp"

#include <gtest/gtest.h>

#include <concepts>
#include <cstddef>
#include <limits>
#include <memory>
#include <numbers>
#include <type_traits>
#include <utility>

using namespace azo::math;

namespace
{
	template <class T>
	concept stack_scalar = requires { typename matrix_stack_t<T>; };

	static_assert(stack_scalar<float> && stack_scalar<double>);
	static_assert(!stack_scalar<int> && !stack_scalar<long double>);
	static_assert(std::same_as<matrix_stack_t<>::matrix_type, mat4f_t>);
	static_assert(std::same_as<matrix_stack_t<float>::vector_type, vec3f_t>);
	static_assert(std::same_as<matrix_stack_t<float>::quaternion_type, quatf_t>);
	static_assert(std::same_as<matrix_stack_t<double>::matrix_type, mat4d_t>);
	static_assert(std::same_as<matrix_stack_t<double>::vector_type, vec3d_t>);
	static_assert(std::same_as<matrix_stack_t<double>::quaternion_type, quatd_t>);
	static_assert(std::same_as<decltype(std::declval<matrix_stack_t<> &>().get_top()), mat4f_t const &>);
	static_assert(std::same_as<decltype(std::declval<matrix_stack_t<> const &>().get_top()), mat4f_t const &>);

	template <class T>
	constexpr bool constant_stack()
	{
		using matrix = typename matrix_stack_t<T>::matrix_type;
		matrix_stack_t<T> stack{ 0 };
		stack.push();
		stack.translate(T{ 2 }, T{ 3 }, T{ 4 });
		if (stack.size() != 2 || stack.get_top()(0, 3) != T{ 2 } || stack.get_top()(1, 3) != T{ 3 } || stack.get_top()(2, 3) != T{ 4 })
		{
			return false;
		}

		stack.push();
		stack.scale_local(T{ 2 }, T{ 3 }, T{ 4 });
		stack.pop();
		if (stack.size() != 2 || stack.get_top()(0, 0) != T{ 1 } || stack.get_top()(0, 3) != T{ 2 })
		{
			return false;
		}

		stack.pop();
		stack.pop();

		return stack.size() == 1 && stack.get_top() == matrix::identity();
	}

	static_assert(constant_stack<float>());
	static_assert(constant_stack<double>());

	template <class T>
	class math_matrix_stack : public testing::Test
	{
	public:
		using stack		 = matrix_stack_t<T>;
		using matrix	 = typename stack::matrix_type;
		using vector	 = typename stack::vector_type;
		using quaternion = typename stack::quaternion_type;
		using point		 = std::conditional_t<std::same_as<T, float>, vec4f_t, vec4d_t>;

		static matrix translated()
		{
			typename math_matrix_stack::matrix matrix{};
			matrix(0, 3) = 10;
			matrix(1, 3) = 20;
			matrix(2, 3) = 30;

			return matrix;
		}

		static matrix level_matrix(std::size_t level)
		{
			typename math_matrix_stack::matrix matrix{};
			matrix(0, 3) = static_cast<T>(level);
			matrix(1, 3) = static_cast<T>(level * 2);
			matrix(2, 3) = -static_cast<T>(level);

			return matrix;
		}

		static void expect_point(typename math_matrix_stack::stack const & stack, vector const expected)
		{
			point const actual = stack.get_top() * point{ 1, 2, 3, 1 };
			T const tolerance  = std::numeric_limits<T>::epsilon() * T{ 512 };
			EXPECT_NEAR(actual.x, expected.x, tolerance);
			EXPECT_NEAR(actual.y, expected.y, tolerance);
			EXPECT_NEAR(actual.z, expected.z, tolerance);
			EXPECT_NEAR(actual.w, T{ 1 }, tolerance);
		}

		template <class WorldOperation, class LocalOperation>
		static void expect_rotation(WorldOperation world, LocalOperation local, vector const worldPoint, vector const localPoint)
		{
			typename math_matrix_stack::stack stack;
			stack.load_matrix(translated());
			world(stack);
			expect_point(stack, worldPoint);
			stack.load_matrix(translated());
			local(stack);
			expect_point(stack, localPoint);
		}
	};

	using stack_types = testing::Types<float, double>;
	TYPED_TEST_SUITE(math_matrix_stack, stack_types);

	TYPED_TEST(math_matrix_stack, IdentityAndBasePopPreserveOneLevel)
	{
		using matrix = typename TestFixture::matrix;
		typename TestFixture::stack defaultStack;
		EXPECT_EQ(defaultStack.size(), 1u);
		EXPECT_EQ(defaultStack.get_top(), matrix::identity());
		for (std::size_t const initialCapacity : { 0u, 1u, 2u, 16u })
		{
			typename TestFixture::stack stack{ initialCapacity };
			EXPECT_EQ(stack.size(), 1u);
			EXPECT_EQ(stack.get_top(), matrix::identity());
			stack.load_matrix(TestFixture::translated());
			stack.pop();
			stack.pop();
			EXPECT_EQ(stack.size(), 1u);
			EXPECT_EQ(stack.get_top(), TestFixture::translated());

			stack.load_identity();
			EXPECT_EQ(stack.get_top(), matrix::identity());
		}
	}

	TYPED_TEST(math_matrix_stack, GrowthDuplicatesTopAndRestoresEveryLevel)
	{
		typename TestFixture::stack stack{ 0 };
		auto const * top = std::addressof(stack.get_top());
		for (std::size_t level = 1; level <= 257; ++level)
		{
			stack.push();
			EXPECT_EQ(stack.size(), level + 1);
			EXPECT_EQ(stack.get_top(), TestFixture::level_matrix(level - 1));

			stack.load_matrix(TestFixture::level_matrix(level));
			EXPECT_EQ(std::addressof(stack.get_top()), top);
		}

		for (std::size_t level = 257; level > 0; --level)
		{
			EXPECT_EQ(stack.get_top(), TestFixture::level_matrix(level));

			stack.pop();
			EXPECT_EQ(stack.size(), level);
			EXPECT_EQ(std::addressof(stack.get_top()), top);
		}

		EXPECT_EQ(stack.get_top(), TestFixture::level_matrix(0));
		stack.push();
		stack.load_identity();
		stack.pop();
		EXPECT_EQ(stack.size(), 1u);
	}

	TYPED_TEST(math_matrix_stack, CopiesOwnIndependentSavedLevels)
	{
		using stack = typename TestFixture::stack;
		stack original{ 1 };
		original.load_matrix(TestFixture::level_matrix(1));
		original.push();
		original.load_matrix(TestFixture::level_matrix(2));
		stack copied{ original };
		stack assigned;
		assigned.push();
		assigned.push();
		assigned = original;
		original.load_matrix(TestFixture::level_matrix(3));
		for (stack * copy : { std::addressof(copied), std::addressof(assigned) })
		{
			EXPECT_EQ(copy->size(), 2u);
			EXPECT_EQ(copy->get_top(), TestFixture::level_matrix(2));
			copy->pop();
			EXPECT_EQ(copy->get_top(), TestFixture::level_matrix(1));
			copy->load_identity();
		}

		EXPECT_EQ(original.get_top(), TestFixture::level_matrix(3));
		stack & same = original;
		original	 = same;
		EXPECT_EQ(original.size(), 2u);
		EXPECT_EQ(original.get_top(), TestFixture::level_matrix(3));

		original.pop();
		EXPECT_EQ(original.get_top(), TestFixture::level_matrix(1));
	}

	TYPED_TEST(math_matrix_stack, MovesRetainSourceTopAndAllowReuseAndSelfMove)
	{
		using stack = typename TestFixture::stack;
		stack source{ 1 };
		source.load_matrix(TestFixture::level_matrix(1));
		source.push();
		source.load_matrix(TestFixture::level_matrix(2));
		stack moved{ std::move(source) };
		EXPECT_EQ(source.size(), 1u);
		EXPECT_EQ(source.get_top(), TestFixture::level_matrix(2));
		source.push();
		source.load_identity();
		source.pop();
		EXPECT_EQ(source.get_top(), TestFixture::level_matrix(2));
		EXPECT_EQ(moved.size(), 2u);
		EXPECT_EQ(moved.get_top(), TestFixture::level_matrix(2));

		stack assigned;
		assigned.push();
		assigned.push();
		assigned = std::move(moved);
		EXPECT_EQ(moved.size(), 1u);
		EXPECT_EQ(moved.get_top(), TestFixture::level_matrix(2));
		moved.push();
		moved.load_identity();
		moved.pop();
		EXPECT_EQ(moved.get_top(), TestFixture::level_matrix(2));
		EXPECT_EQ(assigned.size(), 2u);
		EXPECT_EQ(assigned.get_top(), TestFixture::level_matrix(2));
		stack & same = assigned;
		assigned	 = std::move(same);
		EXPECT_EQ(assigned.size(), 2u);
		EXPECT_EQ(assigned.get_top(), TestFixture::level_matrix(2));

		assigned.pop();
		EXPECT_EQ(assigned.get_top(), TestFixture::level_matrix(1));
	}

	TYPED_TEST(math_matrix_stack, MatrixMultiplicationDistinguishesWorldAndLocalOrder)
	{
		using matrix = typename TestFixture::matrix;
		typename TestFixture::stack stack;
		matrix scaling{};
		scaling(0, 0) = 2;
		scaling(1, 1) = 3;
		scaling(2, 2) = 4;
		stack.load_matrix(TestFixture::translated());
		stack.multiply_matrix(scaling);
		TestFixture::expect_point(stack, { 22, 66, 132 });
		stack.load_matrix(TestFixture::translated());
		stack.multiply_matrix_local(scaling);
		TestFixture::expect_point(stack, { 12, 26, 42 });
		stack.load_matrix(TestFixture::translated());
		stack.multiply_matrix(stack.get_top());
		TestFixture::expect_point(stack, { 21, 42, 63 });
		stack.load_matrix(TestFixture::translated());
		stack.multiply_matrix_local(stack.get_top());
		TestFixture::expect_point(stack, { 21, 42, 63 });
	}

	TYPED_TEST(math_matrix_stack, ScaleAndTranslationOverloadsRespectCompositionOrder)
	{
		using matrix = typename TestFixture::matrix;
		using vector = typename TestFixture::vector;
		for (bool const vectorOverload : { false, true })
		{
			typename TestFixture::stack stack;
			stack.load_matrix(TestFixture::translated());
			if (vectorOverload)
			{
				stack.scale(vector{ 2, 3, 4 });
			}
			else
			{
				stack.scale(2, 3, 4);
			}

			TestFixture::expect_point(stack, { 22, 66, 132 });
			stack.load_matrix(TestFixture::translated());
			if (vectorOverload)
			{
				stack.scale_local(vector{ 2, 3, 4 });
			}
			else
			{
				stack.scale_local(2, 3, 4);
			}

			TestFixture::expect_point(stack, { 12, 26, 42 });

			matrix scaling{};
			scaling(0, 0) = 2;
			scaling(1, 1) = 3;
			scaling(2, 2) = 4;
			stack.load_matrix(scaling);
			if (vectorOverload)
			{
				stack.translate(vector{ 10, 20, 30 });
			}
			else
			{
				stack.translate(10, 20, 30);
			}

			TestFixture::expect_point(stack, { 12, 26, 42 });
			stack.load_matrix(scaling);
			if (vectorOverload)
			{
				stack.translate_local(vector{ 10, 20, 30 });
			}
			else
			{
				stack.translate_local(10, 20, 30);
			}

			TestFixture::expect_point(stack, { 22, 66, 132 });
		}
	}

	TYPED_TEST(math_matrix_stack, AxisRotationsUseRightHandedRadiansInBothSpaces)
	{
		using scalar			 = TypeParam;
		scalar const quarterTurn = std::numbers::pi_v<scalar> / scalar{ 2 };
		TestFixture::expect_rotation(
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_x(quarterTurn);
			},
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_x_local(quarterTurn);
			},
			{ 11, -33, 22 },
			{ 11, 17, 32 });
		TestFixture::expect_rotation(
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_y(quarterTurn);
			},
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_y_local(quarterTurn);
			},
			{ 33, 22, -11 },
			{ 13, 22, 29 });
		TestFixture::expect_rotation(
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_z(quarterTurn);
			},
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_z_local(quarterTurn);
			},
			{ -22, 11, 33 },
			{ 8, 21, 33 });
	}

	TYPED_TEST(math_matrix_stack, ArbitraryAxisNormalizesAndQuaternionRotatesInBothSpaces)
	{
		using scalar		   = TypeParam;
		using vector		   = typename TestFixture::vector;
		using quaternion	   = typename TestFixture::quaternion;
		scalar const thirdTurn = std::numbers::pi_v<scalar> * scalar{ 2 } / scalar{ 3 };
		TestFixture::expect_rotation(
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_axis(vector{ 3, 3, 3 }, thirdTurn);
			},
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_axis_local(vector{ 3, 3, 3 }, thirdTurn);
			},
			{ 33, 11, 22 },
			{ 13, 21, 32 });
		quaternion const rotation{ scalar{ 0.5 }, scalar{ 0.5 }, scalar{ 0.5 }, scalar{ 0.5 } };
		TestFixture::expect_rotation(
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_by_quaternion(rotation);
			},
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_by_quaternion_local(rotation);
			},
			{ 33, 11, 22 },
			{ 13, 21, 32 });
	}

	TYPED_TEST(math_matrix_stack, RollPitchYawAppliesRollThenPitchThenYaw)
	{
		using scalar			 = TypeParam;
		scalar const quarterTurn = std::numbers::pi_v<scalar> / scalar{ 2 };
		scalar const halfTurn	 = std::numbers::pi_v<scalar>;
		TestFixture::expect_rotation(
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_roll_pitch_yaw(quarterTurn, quarterTurn, halfTurn);
			},
			[=](typename TestFixture::stack & stack)
			{
				stack.rotate_roll_pitch_yaw_local(quarterTurn, quarterTurn, halfTurn);
			},
			{ -22, -33, 11 },
			{ 8, 17, 31 });
	}
} // namespace
