#include "azoth/core/math/__internal/types/mat3.hpp"
#include "azoth/core/math/__internal/types/mat4.hpp"

static_assert(azo::math::mat3f_t{} == azo::math::mat3f_t{});
static_assert(azo::math::mat3d_t{} == azo::math::mat3d_t{});
static_assert(azo::math::mat4f_t{} == azo::math::mat4f_t{});
static_assert(azo::math::mat4d_t{} == azo::math::mat4d_t{});

#include "azoth/core/math/mat3.hpp"

#include "math_type_headers_probe.hpp"

namespace azo::math::tests
{

	void check_type_headers_from_second_translation_unit();

	TEST(MathTypeHeaders, LinkWithoutMathLibrary)
	{
		check_type_headers();
		check_type_headers_from_second_translation_unit();
	}

} // namespace azo::math::tests
