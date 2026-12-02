#pragma once

#include "azoth/core/math/mat4.hpp"
#include "azoth/core/math/quat.hpp"
#include "azoth/core/stl/vector.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <concepts>
#include <cstddef>
#include <type_traits>

namespace azo::math
{
	template <class T = float>
	requires std::same_as<T, float> || std::same_as<T, double>
	class matrix_stack_t
	{
	public:
		using matrix_type	  = std::conditional_t<std::same_as<T, float>, mat4f_t, mat4d_t>;
		using vector_type	  = std::conditional_t<std::same_as<T, float>, vec3f_t, vec3d_t>;
		using quaternion_type = std::conditional_t<std::same_as<T, float>, quatf_t, quatd_t>;

		explicit constexpr matrix_stack_t(std::size_t const initialCapacity = 16)
		{
			if (initialCapacity > 1)
			{
				m_saved.reserve(initialCapacity - 1);
			}
		}

		[[nodiscard]] constexpr matrix_type const & get_top() const AZO_NOEXCEPT
		{
			return m_top;
		}

		[[nodiscard]] constexpr std::size_t size() const AZO_NOEXCEPT
		{
			return m_saved.size() + 1;
		}

		constexpr void push()
		{
			m_saved.push_back(m_top);
		}

		constexpr void pop() AZO_NOEXCEPT
		{
			if (!m_saved.empty())
			{
				m_top = m_saved.back();
				m_saved.pop_back();
			}
		}

		constexpr void load_identity() AZO_NOEXCEPT
		{
			m_top = matrix_type::identity();
		}

		constexpr void load_matrix(matrix_type const & matrix) AZO_NOEXCEPT
		{
			m_top = matrix;
		}

		constexpr void multiply_matrix(matrix_type const & matrix) AZO_NOEXCEPT
		{
			m_top = matrix * m_top;
		}

		constexpr void multiply_matrix_local(matrix_type const & matrix) AZO_NOEXCEPT
		{
			m_top = m_top * matrix;
		}

		constexpr void rotate_x(T const angle) AZO_NOEXCEPT
		{
			rotate_by_quaternion(from_axis_angle(vector_type{ 1, 0, 0 }, angle));
		}

		constexpr void rotate_x_local(T const angle) AZO_NOEXCEPT
		{
			rotate_by_quaternion_local(from_axis_angle(vector_type{ 1, 0, 0 }, angle));
		}

		constexpr void rotate_y(T const angle) AZO_NOEXCEPT
		{
			rotate_by_quaternion(from_axis_angle(vector_type{ 0, 1, 0 }, angle));
		}

		constexpr void rotate_y_local(T const angle) AZO_NOEXCEPT
		{
			rotate_by_quaternion_local(from_axis_angle(vector_type{ 0, 1, 0 }, angle));
		}

		constexpr void rotate_z(T const angle) AZO_NOEXCEPT
		{
			rotate_by_quaternion(from_axis_angle(vector_type{ 0, 0, 1 }, angle));
		}

		constexpr void rotate_z_local(T const angle) AZO_NOEXCEPT
		{
			rotate_by_quaternion_local(from_axis_angle(vector_type{ 0, 0, 1 }, angle));
		}

		constexpr void rotate_axis(vector_type const axis, T const angle) AZO_NOEXCEPT
		{
			rotate_by_quaternion(from_axis_angle(normalize(axis), angle));
		}

		constexpr void rotate_axis_local(vector_type const axis, T const angle) AZO_NOEXCEPT
		{
			rotate_by_quaternion_local(from_axis_angle(normalize(axis), angle));
		}

		constexpr void rotate_roll_pitch_yaw(T const pitch, T const yaw, T const roll) AZO_NOEXCEPT
		{
			rotate_by_quaternion(rollPitchYaw(pitch, yaw, roll));
		}

		constexpr void rotate_roll_pitch_yaw_local(T const pitch, T const yaw, T const roll) AZO_NOEXCEPT
		{
			rotate_by_quaternion_local(rollPitchYaw(pitch, yaw, roll));
		}

		constexpr void rotate_by_quaternion(quaternion_type const rotation) AZO_NOEXCEPT
		{
			multiply_matrix(to_mat4(rotation));
		}

		constexpr void rotate_by_quaternion_local(quaternion_type const rotation) AZO_NOEXCEPT
		{
			multiply_matrix_local(to_mat4(rotation));
		}

		constexpr void scale(vector_type const factors) AZO_NOEXCEPT
		{
			multiply_matrix(math::scale(factors));
		}

		constexpr void scale(T const x, T const y, T const z) AZO_NOEXCEPT
		{
			scale(vector_type{ x, y, z });
		}

		constexpr void scale_local(vector_type const factors) AZO_NOEXCEPT
		{
			multiply_matrix_local(math::scale(factors));
		}

		constexpr void scale_local(T const x, T const y, T const z) AZO_NOEXCEPT
		{
			scale_local(vector_type{ x, y, z });
		}

		constexpr void translate(vector_type const offset) AZO_NOEXCEPT
		{
			multiply_matrix(translation(offset));
		}

		constexpr void translate(T const x, T const y, T const z) AZO_NOEXCEPT
		{
			translate(vector_type{ x, y, z });
		}

		constexpr void translate_local(vector_type const offset) AZO_NOEXCEPT
		{
			multiply_matrix_local(translation(offset));
		}

		constexpr void translate_local(T const x, T const y, T const z) AZO_NOEXCEPT
		{
			translate_local(vector_type{ x, y, z });
		}

	private:
		[[nodiscard]] static constexpr quaternion_type rollPitchYaw(T const pitch, T const yaw, T const roll) AZO_NOEXCEPT
		{
			return from_axis_angle(vector_type{ 0, 1, 0 }, yaw) * from_axis_angle(vector_type{ 1, 0, 0 }, pitch) *
				   from_axis_angle(vector_type{ 0, 0, 1 }, roll);
		}

		azo::vector<matrix_type> m_saved;
		matrix_type m_top = matrix_type::identity();
	};
} // namespace azo::math
