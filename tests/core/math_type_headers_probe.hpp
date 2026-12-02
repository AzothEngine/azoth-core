#pragma once

#include "azoth/core/math/half.hpp"
#include "azoth/core/math/mat3.hpp"
#include "azoth/core/math/mat4.hpp"
#include "azoth/core/math/transform.hpp"
#include "azoth/core/math/vec3i.hpp"
#include "azoth/core/math/vec4i.hpp"

#include <gtest/gtest.h>

namespace azo::math::tests
{

#ifdef AZOTH_TEST_HALF_SOFTWARE
	static_assert(!detail_math::half_native_is_hardware && !detail_math::half_inline_builtin);
#endif

	inline void check_type_headers()
	{
		vec3f_t const float3{ -1.75f, 2.5f, 3.25f };
		vec3d_t const double3{ -1.75, 2.5, 3.25 };
		vec3i_t const integer3{ -1, 2, 3 };
		EXPECT_EQ(vec3i_t{ float3 }, integer3);
		EXPECT_EQ(vec3i_t{ double3 }, integer3);
		EXPECT_EQ(static_cast<vec3f_t>(integer3), (vec3f_t{ -1, 2, 3 }));
		EXPECT_EQ(static_cast<vec3d_t>(integer3), (vec3d_t{ -1, 2, 3 }));

		vec4f_t const float4{ 1.75f, 2.5f, 3.25f, 4.0f };
		vec4d_t const double4{ 1.75, 2.5, 3.25, 4.0 };
		vec4i_t const integer4{ 1, 2, 3, 4 };
		vec4u_t const unsigned4{ 1, 2, 3, 4 };
		EXPECT_EQ(vec4i_t{ float4 }, integer4);
		EXPECT_EQ(vec4i_t{ double4 }, integer4);
		EXPECT_EQ(vec4u_t{ float4 }, unsigned4);
		EXPECT_EQ(vec4u_t{ double4 }, unsigned4);
		EXPECT_EQ(static_cast<vec4f_t>(integer4), (vec4f_t{ 1, 2, 3, 4 }));
		EXPECT_EQ(static_cast<vec4d_t>(integer4), (vec4d_t{ 1, 2, 3, 4 }));
		EXPECT_EQ(static_cast<vec4f_t>(unsigned4), (vec4f_t{ 1, 2, 3, 4 }));
		EXPECT_EQ(static_cast<vec4d_t>(unsigned4), (vec4d_t{ 1, 2, 3, 4 }));

		mat3f_t const linear		 = mat3f_t::diagonal(vec3f_t{ 2, 4, 8 });
		mat3d_t const wideLinear	 = mat3d_t::diagonal(vec3d_t{ 2, 4, 8 });
		mat3f_t const reciprocal	 = mat3f_t::diagonal(vec3f_t{ 0.5f, 0.25f, 0.125f });
		mat3d_t const wideReciprocal = mat3d_t::diagonal(vec3d_t{ 0.5, 0.25, 0.125 });
		mat4f_t const expanded{ linear };
		mat4d_t const wideExpanded{ wideLinear };
		EXPECT_EQ(mat3f_t{ expanded }, linear);
		EXPECT_EQ(mat3d_t{ wideExpanded }, wideLinear);
		EXPECT_EQ(to_mat4(linear), expanded);
		EXPECT_EQ(to_mat4(wideLinear), wideExpanded);
		EXPECT_EQ(to_mat3(expanded), linear);
		EXPECT_EQ(to_mat3(wideExpanded), wideLinear);
		EXPECT_EQ(normal_matrix(expanded), reciprocal);
		EXPECT_EQ(normal_matrix(wideExpanded), wideReciprocal);
		EXPECT_EQ(inverse(expanded), to_mat4(reciprocal));
		EXPECT_EQ(inverse_transpose(expanded), to_mat4(reciprocal));
		EXPECT_EQ(inverse(wideExpanded), to_mat4(wideReciprocal));
		EXPECT_EQ(inverse_transpose(wideExpanded), to_mat4(wideReciprocal));
		EXPECT_EQ(inverse_unchecked(expanded), to_mat4(reciprocal));
		EXPECT_EQ(inverse_transpose_unchecked(expanded), to_mat4(reciprocal));
		EXPECT_EQ(inverse_unchecked(wideExpanded), to_mat4(wideReciprocal));
		EXPECT_EQ(inverse_transpose_unchecked(wideExpanded), to_mat4(wideReciprocal));
		mat4f_t checked;
		mat4d_t wideChecked;
		ASSERT_TRUE(try_inverse(expanded, checked));
		EXPECT_EQ(checked, to_mat4(reciprocal));
		ASSERT_TRUE(try_inverse_transpose(expanded, checked));
		EXPECT_EQ(checked, to_mat4(reciprocal));
		ASSERT_TRUE(try_inverse(wideExpanded, wideChecked));
		EXPECT_EQ(wideChecked, to_mat4(wideReciprocal));
		ASSERT_TRUE(try_inverse_transpose(wideExpanded, wideChecked));
		EXPECT_EQ(wideChecked, to_mat4(wideReciprocal));

		transformf_t const transform{ quatf_t{}, vec3f_t{ 10, 20, 30 }, vec3f_t{ 2, 4, 8 } };
		transformd_t const wideTransform{ quatd_t{}, vec3d_t{ 10, 20, 30 }, vec3d_t{ 2, 4, 8 } };
		EXPECT_EQ(to_mat3(transform), linear);
		EXPECT_EQ(to_mat3(wideTransform), wideLinear);
		EXPECT_EQ(normal_matrix(transform), reciprocal);
		EXPECT_EQ(normal_matrix(wideTransform), wideReciprocal);

		EXPECT_EQ(detail_math::float_to_half_native(1.0f), 0x3c00u);
		EXPECT_EQ(detail_math::half_to_float_native(0xc000u), -2.0f);
		vec4f_t const halfValues{ 1.0f, -2.0f, 0.5f, 4.0f };
		vec4h_t const packed = detail_math::to_half_native(halfValues);
		EXPECT_EQ(packed.x.to_bits(), 0x3c00u);
		EXPECT_EQ(packed.y.to_bits(), 0xc000u);
		EXPECT_EQ(packed.z.to_bits(), 0x3800u);
		EXPECT_EQ(packed.w.to_bits(), 0x4400u);
		EXPECT_EQ(detail_math::to_float_native(packed), halfValues);
		EXPECT_EQ(to_float(to_half(halfValues)), halfValues);
	}

} // namespace azo::math::tests
