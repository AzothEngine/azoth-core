#pragma once

#include "azoth/base/pp/forward.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/debug/assert.hpp"
#include "azoth/core/debug/bounds.hpp"
#include "azoth/core/stl/unchecked_access.hpp"

#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <memory>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>

namespace azo
{
	namespace detail_array
	{
		template <typename T, std::size_t N>
		struct storage
		{
			using type = T[N]; // NOLINT(modernize-avoid-c-arrays)
		};

		template <typename T>
		struct storage<T, 0>
		{
			struct type
			{
			};
		};

		template <class T>
		concept boolean_testable = std::convertible_to<T, bool> && requires(T && value)
		{
			{ !AZO_FWD(value) } -> std::convertible_to<bool>;
		};

		template <class T>
		requires requires(const T & left, const T & right)
		{
			{ left < right } -> boolean_testable;
			{ right < left } -> boolean_testable;
		}

		[[nodiscard]] constexpr auto compare_elements(const T & left, const T & right)
		{
			if constexpr (std::three_way_comparable_with<T, T>)
			{
				return left <=> right;
			}
			else
			{
				if (left < right)
				{
					return std::weak_ordering::less;
				}

				if (right < left)
				{
					return std::weak_ordering::greater;
				}

				return std::weak_ordering::equivalent;
			}
		}
	} // namespace detail_array

	template <typename T, std::size_t N>
	struct array
	{
		using value_type			 = T;
		using pointer				 = T *;
		using const_pointer			 = const T *;
		using reference				 = T &;
		using const_reference		 = const T &;
		using size_type				 = std::size_t;
		using difference_type		 = std::ptrdiff_t;
		using iterator				 = pointer;
		using const_iterator		 = const_pointer;
		using reverse_iterator		 = std::reverse_iterator<iterator>;
		using const_reverse_iterator = std::reverse_iterator<const_iterator>;

		constexpr void fill(const T & u) AZO_NOEXCEPT_COND(N == 0 || std::is_nothrow_copy_assignable_v<T>)
		requires(N == 0 || std::is_copy_assignable_v<T>)
		{
			if constexpr (N != 0)
			{
				if constexpr (std::is_volatile_v<T>)
				{
					for (T & element : *this)
					{
						element = u;
					}
				}
				else
				{
					std::fill_n(data(), N, u);
				}
			}
		}

		constexpr void swap(array & other) AZO_NOEXCEPT_COND(N == 0 || std::is_nothrow_swappable_v<T>)
		requires(N == 0 || std::is_swappable_v<T>)
		{
			if constexpr (N != 0)
			{
				if (this == std::addressof(other))
				{
					using std::swap;
					for (size_type index = 0; index < N; ++index)
					{
						swap(azo::unchecked_access(data(), index), azo::unchecked_access(other.data(), index));
					}
				}
				else
				{
					std::swap_ranges(begin(), end(), other.begin());
				}
			}
		}

		[[nodiscard]] constexpr iterator begin() AZO_NOEXCEPT
		{
			return data();
		}

		[[nodiscard]] constexpr const_iterator begin() const AZO_NOEXCEPT
		{
			return data();
		}

		[[nodiscard]] constexpr const_iterator cbegin() const AZO_NOEXCEPT
		{
			return begin();
		}

		[[nodiscard]] constexpr iterator end() AZO_NOEXCEPT
		{
			return data() + N; // NOLINT(*-pro-bounds-pointer-arithmetic)
		}

		[[nodiscard]] constexpr const_iterator end() const AZO_NOEXCEPT
		{
			return data() + N; // NOLINT(*-pro-bounds-pointer-arithmetic)
		}

		[[nodiscard]] constexpr const_iterator cend() const AZO_NOEXCEPT
		{
			return end();
		}

		[[nodiscard]] constexpr reverse_iterator rbegin() AZO_NOEXCEPT
		{
			return reverse_iterator(end());
		}

		[[nodiscard]] constexpr const_reverse_iterator rbegin() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(end());
		}

		[[nodiscard]] constexpr const_reverse_iterator crbegin() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(end());
		}

		[[nodiscard]] constexpr reverse_iterator rend() AZO_NOEXCEPT
		{
			return reverse_iterator(begin());
		}

		[[nodiscard]] constexpr const_reverse_iterator rend() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(begin());
		}

		[[nodiscard]] constexpr const_reverse_iterator crend() const AZO_NOEXCEPT
		{
			return const_reverse_iterator(begin());
		}

		// ReSharper disable once CppMemberFunctionMayBeStatic
		[[nodiscard]] constexpr bool empty() const AZO_NOEXCEPT
		{
			return N == 0;
		}

		// ReSharper disable once CppMemberFunctionMayBeStatic
		[[nodiscard]] constexpr size_type size() const AZO_NOEXCEPT
		{
			return N;
		}

		// ReSharper disable once CppMemberFunctionMayBeStatic
		[[nodiscard]] constexpr size_type max_size() const AZO_NOEXCEPT
		{
			return N;
		}

		[[nodiscard]] constexpr reference operator[](size_type n) AZO_NOEXCEPT
		{
			AZO_ASSERT(n < N, "array index out of range", n, N);

			return azo::unchecked_access(data(), n);
		}

		[[nodiscard]] constexpr const_reference operator[](size_type n) const AZO_NOEXCEPT
		{
			AZO_ASSERT(n < N, "array index out of range", n, N);

			return azo::unchecked_access(data(), n);
		}

		[[nodiscard]] constexpr reference at(size_type n) // freestanding-deleted
		{
			return azo::span_at(std::span<T, N>{ data(), N }, n);
		}

		[[nodiscard]] constexpr const_reference at(size_type n) const // freestanding-deleted
		{
			return azo::span_at(std::span<const T, N>{ data(), N }, n);
		}

		[[nodiscard]] constexpr reference front() AZO_NOEXCEPT
		{
			return (*this)[0];
		}

		[[nodiscard]] constexpr const_reference front() const AZO_NOEXCEPT
		{
			return (*this)[0];
		}

		[[nodiscard]] constexpr reference back() AZO_NOEXCEPT
		{
			return (*this)[N - 1];
		}

		[[nodiscard]] constexpr const_reference back() const AZO_NOEXCEPT
		{
			return (*this)[N - 1];
		}

		[[nodiscard]] constexpr pointer data() AZO_NOEXCEPT
		{
			if constexpr (N == 0)
			{
				return nullptr;
			}
			else
			{
				return _internal_m_storage;
			}
		}

		[[nodiscard]] constexpr const_pointer data() const AZO_NOEXCEPT
		{
			if constexpr (N == 0)
			{
				return nullptr;
			}
			else
			{
				return _internal_m_storage;
			}
		}

		[[nodiscard]] constexpr operator std::span<T, N>() AZO_NOEXCEPT // NOLINT(*-explicit-constructor, *-explicit-conversions)
		{
			return std::span<T, N>{ data(), N };
		}

		[[nodiscard]] constexpr operator std::span<const T, N>() const AZO_NOEXCEPT // NOLINT(*-explicit-constructor, *-explicit-conversions)
		{
			return std::span<const T, N>{ data(), N };
		}

		detail_array::storage<T, N>::type _internal_m_storage;
	};

	template <class T, class... U>
	requires(std::is_same_v<T, U> && ...)
	array(T, U...) -> array<T, 1 + sizeof...(U)>;

	template <class T, std::size_t N>
	requires requires(const T & left, const T & right)
	{
		{ left == right } -> detail_array::boolean_testable;
	}
	[[nodiscard]] constexpr bool operator==(const array<T, N> & left, const array<T, N> & right)
	{
		return std::equal(left.begin(), left.end(), right.begin());
	}

	template <class T, std::size_t N>
	[[nodiscard]] constexpr auto operator<=>(const array<T, N> & left, const array<T, N> & right)
		-> decltype(detail_array::compare_elements(std::declval<const T &>(), std::declval<const T &>()))
	{
		if constexpr (std::three_way_comparable_with<T, T> && (std::is_arithmetic_v<T> || std::is_enum_v<T>) && !std::is_volatile_v<T>)
		{
			return std::lexicographical_compare_three_way(left.begin(), left.end(), right.begin(), right.end(), std::compare_three_way{});
		}
		else
		{
			return std::lexicographical_compare_three_way(left.begin(), left.end(), right.begin(), right.end(), detail_array::compare_elements<T>);
		}
	}

	template <std::size_t I, class T, std::size_t N>
	[[nodiscard]] constexpr T & get(array<T, N> & values) AZO_NOEXCEPT
	{
		static_assert(I < N);

		return values[I];
	}

	template <std::size_t I, class T, std::size_t N>
	[[nodiscard]] constexpr const T & get(const array<T, N> & values) AZO_NOEXCEPT
	{
		static_assert(I < N);

		return values[I];
	}

	template <std::size_t I, class T, std::size_t N>
	[[nodiscard]] constexpr T && get(array<T, N> && values) AZO_NOEXCEPT
	{
		static_assert(I < N);

		return static_cast<T &&>(values[I]);
	}

	template <std::size_t I, class T, std::size_t N>
	[[nodiscard]] constexpr const T && get(const array<T, N> && values) AZO_NOEXCEPT
	{
		static_assert(I < N);

		return static_cast<const T &&>(values[I]);
	}

	namespace detail_array
	{
		template <class T, std::size_t N, std::size_t... I>
		[[nodiscard]] constexpr array<std::remove_cv_t<T>, N> to_array_copy(T (&source)[N], [[maybe_unused]] std::index_sequence<I...> indices)
		{
			using ValueType = std::remove_cv_t<T>;

			return { { ValueType(source[I])... } };
		}

		template <class T, std::size_t N, std::size_t... I>
		[[nodiscard]] constexpr array<std::remove_cv_t<T>, N> to_array_move(T (&&source)[N], [[maybe_unused]] std::index_sequence<I...> indices)
		{
			using ValueType = std::remove_cv_t<T>;

			return { { ValueType(std::move(source)[I])... } };
		}
	} // namespace detail_array

	template <class T, std::size_t N>
	requires(!std::is_array_v<T> && std::is_constructible_v<std::remove_cv_t<T>, T &>)
	[[nodiscard]] constexpr array<std::remove_cv_t<T>, N> to_array(T (&source)[N])
	{
		return detail_array::to_array_copy(source, std::make_index_sequence<N>{});
	}

	template <class T, std::size_t N>
	requires(!std::is_array_v<T> && std::is_constructible_v<std::remove_cv_t<T>, T>)
	[[nodiscard]] constexpr array<std::remove_cv_t<T>, N> to_array(T (&&source)[N])
	{
		return detail_array::to_array_move(std::move(source), std::make_index_sequence<N>{});
	}

	template <class T, std::size_t N>
	requires(N == 0 || std::is_swappable_v<T>)
	constexpr void swap(array<T, N> & left, array<T, N> & right) AZO_NOEXCEPT_EXPR(left.swap(right))
	{
		left.swap(right);
	}
} // namespace azo

namespace std
{
	template <class T, size_t N>
	struct tuple_size<azo::array<T, N>> : integral_constant<size_t, N>
	{
	};

	template <size_t I, class T, size_t N>
	struct tuple_element<I, azo::array<T, N>>
	{
		static_assert(I < N);
		using type = T;
	};
} // namespace std
