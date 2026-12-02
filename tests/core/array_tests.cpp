#include <gtest/gtest.h>

#include <azoth/base/pp/discard.hpp>
#include <azoth/base/pp/forward.hpp>
#include <azoth/base/pp/noexcept.hpp>
#include <azoth/core/debug/assert.hpp>
#include <azoth/core/stl/array.hpp>

#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <limits>
#include <memory>
#include <ostream>
#include <ranges>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

namespace
{
	using int_array						= azo::array<int, 3>;
	constexpr bool ArrayNoexceptEnabled = AZOTH_CONFIG_DISABLE_NOEXCEPT == 0;

	constexpr int nothrow_macro_source() AZO_NOEXCEPT
	{
		return 7;
	}

	constexpr int throwing_macro_source()
	{
		return 9;
	}

	constexpr int nothrow_macro_forwarder() AZO_NOEXCEPT_EXPR(nothrow_macro_source())
	{
		return nothrow_macro_source();
	}

	constexpr int throwing_macro_forwarder() AZO_NOEXCEPT_EXPR(throwing_macro_source())
	{
		return throwing_macro_source();
	}

	constexpr bool conditional_false_macro() AZO_NOEXCEPT_COND(false)
	{
		return false;
	}

	constexpr bool expression_false_macro() AZO_NOEXCEPT_EXPR(false)
	{
		return false;
	}

	template <class Left, class Right>
	constexpr bool template_comma_macro_source() AZO_NOEXCEPT
	{
		return std::is_same_v<Left, Right>;
	}

	constexpr bool template_comma_macro_forwarder() AZO_NOEXCEPT_EXPR(template_comma_macro_source<int, int>())
	{
		return template_comma_macro_source<int, int>();
	}

	constexpr int increment_macro_operand(int & calls) AZO_NOEXCEPT
	{
		return ++calls;
	}

	constexpr int unevaluated_macro_operand(int & calls) AZO_NOEXCEPT_EXPR(increment_macro_operand(calls))
	{
		return calls;
	}

	constexpr bool has_unevaluated_noexcept_operand()
	{
		int calls = 0;

		return unevaluated_macro_operand(calls) == 0 && calls == 0;
	}

	static_assert(noexcept(nothrow_macro_source()) == ArrayNoexceptEnabled);
	static_assert(!noexcept(throwing_macro_source()));
	static_assert(noexcept(nothrow_macro_forwarder()) == ArrayNoexceptEnabled);
	static_assert(!noexcept(throwing_macro_forwarder()));
	static_assert(!noexcept(conditional_false_macro()));
	static_assert(noexcept(expression_false_macro()) == ArrayNoexceptEnabled);
	static_assert(noexcept(template_comma_macro_forwarder()) == ArrayNoexceptEnabled);
	static_assert(noexcept(unevaluated_macro_operand(std::declval<int &>())) == ArrayNoexceptEnabled);
	static_assert(nothrow_macro_forwarder() == 7 && throwing_macro_forwarder() == 9);
	static_assert(!conditional_false_macro() && !expression_false_macro() && template_comma_macro_forwarder());
	static_assert(has_unevaluated_noexcept_operand());

	static_assert(std::is_aggregate_v<int_array>);

	static_assert(std::ranges::contiguous_range<int_array>);
	static_assert(std::ranges::contiguous_range<const int_array>);
	static_assert(std::same_as<decltype(*std::declval<int_array &>().begin()), int &>);
	static_assert(std::same_as<decltype(*std::declval<const int_array &>().begin()), const int &>);
	static_assert(std::same_as<decltype(*std::declval<const int_array &>().rbegin()), const int &>);

	constexpr bool has_valid_array_iterators()
	{
		int_array values{};
		values.data()[0] = 30;
		values.data()[1] = 10;
		values.data()[2] = 20;
		std::ranges::sort(values);

		const auto & readOnly = values;

		return values.size() == 3 && values.max_size() == 3 && !values.empty() && values.end() - values.begin() == 3 && *readOnly.cbegin() == 10 &&
			   *readOnly.crbegin() == 30 && readOnly.crbegin()[2] == 10 && values.rbegin().base() == values.end() && values.rend().base() == values.begin();
	}

	static_assert(has_valid_array_iterators());

	struct unconstructible
	{
		unconstructible()  = delete;
		~unconstructible() = delete;
	};

	static_assert(std::is_default_constructible_v<azo::array<unconstructible, 0>>);
	static_assert(std::is_destructible_v<azo::array<unconstructible, 0>>);

	struct no_default
	{
		no_default() = delete;

		constexpr explicit no_default(int initial) : value(initial) {}

		int value;
	};

	struct non_assignable
	{
		non_assignable & operator=(const non_assignable &) = delete;

		int value;
	};

	struct assignment_only
	{
		constexpr explicit assignment_only(int initial) : value(initial) {}

		assignment_only(const assignment_only &) = delete;

		constexpr assignment_only & operator=(const assignment_only & other) AZO_NOEXCEPT
		{
			value = other.value + other.assignments;
			++assignments;

			return *this;
		}

		int value;
		int assignments = 0;
	};

	struct adl_only
	{
		inline static int s_Swaps = 0;

		explicit adl_only(int initial) : value(initial) {}

		adl_only(const adl_only &)			   = delete;
		adl_only & operator=(const adl_only &) = delete;

		friend void swap(adl_only & left, adl_only & right) AZO_NOEXCEPT
		{
			std::swap(left.value, right.value);
			++s_Swaps;
		}

		int value;
	};

	struct throwing_element
	{
		throwing_element & operator=(const throwing_element & other)
		{
			if (other.value < 0)
			{
				throw std::runtime_error("array element assignment failed");
			}

			value = other.value;

			return *this;
		}

		friend void swap(throwing_element & left, throwing_element & right)
		{
			if (left.value < 0 || right.value < 0)
			{
				throw std::runtime_error("array element swap failed");
			}

			std::swap(left.value, right.value);
		}

		int value;
	};

	struct array_death_output
	{
		using is_gtest_matcher = void;

		bool MatchAndExplain(const std::string &, std::ostream *) const
		{
			return true;
		}

		void DescribeTo(std::ostream * description) const
		{
			*description << "any assertion output";
		}

		void DescribeNegationTo(std::ostream * description) const
		{
			*description << "no assertion output";
		}
	};

	template <class... Arguments>
	concept deduces_array = requires(Arguments &&... arguments) { azo::array{ AZO_FWD(arguments)... }; };

	template <class Array>
	concept can_fill_array = requires(Array & values, const Array::value_type & element) { values.fill(element); };

	template <class Array>
	concept can_swap_array = requires(Array & left, Array & right) { left.swap(right); };

	static_assert(std::same_as<decltype(azo::array{ 1, 2, 3 }), int_array>);
	static_assert(!deduces_array<int, double>);
	static_assert(!deduces_array<>);
	static_assert(deduces_array<std::unique_ptr<int>, std::unique_ptr<int>>);
	static_assert(!can_fill_array<azo::array<non_assignable, 1>>);
	static_assert(can_fill_array<azo::array<non_assignable, 0>>);
	static_assert(!can_swap_array<azo::array<non_assignable, 1>>);
	static_assert(can_swap_array<azo::array<non_assignable, 0>>);
	static_assert(std::swappable<azo::array<adl_only, 2>>);
	static_assert(noexcept(std::declval<int_array &>().fill(std::declval<const int &>())) == ArrayNoexceptEnabled);
	static_assert(noexcept(std::declval<int_array &>().swap(std::declval<int_array &>())) == ArrayNoexceptEnabled);
	static_assert(noexcept(azo::swap(std::declval<int_array &>(), std::declval<int_array &>())) == ArrayNoexceptEnabled);
	static_assert(!noexcept(std::declval<azo::array<throwing_element, 1> &>().fill(std::declval<const throwing_element &>())));
	static_assert(!noexcept(std::declval<azo::array<throwing_element, 1> &>().swap(std::declval<azo::array<throwing_element, 1> &>())));
	static_assert(noexcept(std::declval<azo::array<throwing_element, 0> &>().swap(std::declval<azo::array<throwing_element, 0> &>())) == ArrayNoexceptEnabled);
	static_assert(noexcept(std::declval<azo::array<unconstructible, 0> &>().swap(std::declval<azo::array<unconstructible, 0> &>())) == ArrayNoexceptEnabled);
	static_assert(noexcept(std::declval<int_array &>()[0]) == ArrayNoexceptEnabled);
	static_assert(noexcept(std::declval<const int_array &>().front()) == ArrayNoexceptEnabled);
	static_assert(noexcept(std::declval<int_array &>().back()) == ArrayNoexceptEnabled);
	static_assert(std::same_as<decltype(std::declval<const int_array &>().at(0)), const int &>);

	constexpr bool has_complete_array_operations()
	{
		azo::array values{ 1, 2, 3 };
		int_array other{ 7 };
		if (other[1] != 0 || other[2] != 0)
		{
			return false;
		}

		values.fill(4);
		values[1]	   = 5;
		values.at(2)   = 6;
		values.front() = 7;
		values.back()  = 8;
		values.swap(other);
		azo::swap(values, other);

		const auto & readOnly = values;

		return readOnly[0] == 7 && readOnly.at(1) == 5 && readOnly.front() == 7 && readOnly.back() == 8 && other.front() == 7 && other.back() == 0;
	}

	static_assert(has_complete_array_operations());

	struct array_lifetime_probe
	{
		inline static int s_Live = 0;

		array_lifetime_probe()
		{
			++s_Live;
		}

		array_lifetime_probe(const array_lifetime_probe &)
		{
			++s_Live;
		}

		~array_lifetime_probe()
		{
			--s_Live;
		}
	};

	struct weak_element
	{
		int value;

		friend constexpr bool operator==(const weak_element & left, const weak_element & right)
		{
			return left.value / 10 == right.value / 10;
		}

		friend constexpr std::weak_ordering operator<=>(const weak_element & left, const weak_element & right)
		{
			return left.value / 10 <=> right.value / 10;
		}
	};

	struct legacy_element
	{
		int value;

		friend constexpr bool operator==(const legacy_element &, const legacy_element &) = default;

		friend constexpr bool operator<(const legacy_element & left, const legacy_element & right)
		{
			return left.value < right.value;
		}
	};

	struct pointer_element
	{
		int * pointee;

		constexpr operator int *() const AZO_NOEXCEPT
		{
			return pointee;
		}
	};

	struct spaceship_only_element
	{
		int value;

		friend constexpr std::strong_ordering operator<=>(const spaceship_only_element & left, const spaceship_only_element & right)
		{
			return left.value <=> right.value;
		}
	};

	struct explicit_boolean
	{
		explicit constexpr operator bool() const
		{
			return true;
		}
	};

	struct unnegatable_boolean
	{
		constexpr operator bool() const
		{
			return true;
		}

		bool operator!() const = delete;
	};

	struct explicit_equality_element
	{
		friend explicit_boolean operator==(const explicit_equality_element &, const explicit_equality_element &)
		{
			return {};
		}
	};

	struct unnegatable_equality_element
	{
		friend unnegatable_boolean operator==(const unnegatable_equality_element &, const unnegatable_equality_element &)
		{
			return {};
		}
	};

	struct unnegatable_less_element
	{
		friend bool operator==(const unnegatable_less_element &, const unnegatable_less_element &) = default;

		friend unnegatable_boolean operator<(const unnegatable_less_element &, const unnegatable_less_element &)
		{
			return {};
		}
	};

	struct comparison_probe
	{
		inline static int s_Equalities = 0;
		inline static int s_Orderings  = 0;
		int value;
		bool fails = false;

		friend bool operator==(const comparison_probe & left, const comparison_probe & right)
		{
			++s_Equalities;

			if (left.fails || right.fails)
			{
				throw std::runtime_error("array element equality failed");
			}

			return left.value == right.value;
		}

		friend std::strong_ordering operator<=>(const comparison_probe & left, const comparison_probe & right)
		{
			++s_Orderings;

			if (left.fails || right.fails)
			{
				throw std::runtime_error("array element ordering failed");
			}

			return left.value <=> right.value;
		}
	};

	struct alignas(64) AlignedElement
	{
		int value;
	};

	template <class T>
	constexpr bool HasExactElementLayout = sizeof(azo::array<T, 3>) == sizeof(T[3]) && alignof(azo::array<T, 3>) == alignof(T) &&
										   std::is_standard_layout_v<azo::array<T, 3>> && std::is_trivially_copyable_v<azo::array<T, 3>>;

	template <class Source>
	concept can_to_array = requires(Source && source) { azo::to_array(AZO_FWD(source)); };

	template <class Array>
	concept has_array_equality = requires(const Array & left, const Array & right) { left == right; };

	template <class Array>
	concept has_array_ordering = requires(const Array & left, const Array & right) { left <=> right; };

	template <class Array>
	constexpr decltype(auto) FirstByAdl(Array && values) AZO_NOEXCEPT_EXPR(get<0>(AZO_FWD(values)))
	{
		return get<0>(AZO_FWD(values));
	}

	static_assert(std::same_as<decltype(std::declval<int_array>() <=> std::declval<int_array>()), std::strong_ordering>);
	static_assert(std::same_as<decltype(std::declval<azo::array<weak_element, 2>>() <=> std::declval<azo::array<weak_element, 2>>()), std::weak_ordering>);
	static_assert(std::same_as<decltype(std::declval<azo::array<double, 2>>() <=> std::declval<azo::array<double, 2>>()), std::partial_ordering>);
	static_assert(std::same_as<decltype(std::declval<azo::array<legacy_element, 2>>() <=> std::declval<azo::array<legacy_element, 2>>()), std::weak_ordering>);
	static_assert(std::same_as<decltype(std::declval<azo::array<spaceship_only_element, 2>>() <=> std::declval<azo::array<spaceship_only_element, 2>>()),
		std::weak_ordering>);
	static_assert(!has_array_equality<azo::array<spaceship_only_element, 2>>);
	static_assert(!has_array_equality<azo::array<explicit_equality_element, 1>>);
	static_assert(!has_array_equality<azo::array<unnegatable_equality_element, 1>>);
	static_assert(!has_array_ordering<azo::array<unnegatable_less_element, 1>>);
	static_assert(std::tuple_size_v<int_array> == 3);
	static_assert(std::tuple_size_v<const int_array> == 3);
	static_assert(std::tuple_size_v<volatile int_array> == 3);
	static_assert(std::tuple_size_v<const volatile int_array> == 3);
	static_assert(std::tuple_size_v<azo::array<unconstructible, 0>> == 0);
	static_assert(std::same_as<std::tuple_element_t<1, int_array>, int>);
	static_assert(std::same_as<std::tuple_element_t<1, const int_array>, const int>);
	static_assert(std::same_as<std::tuple_element_t<1, volatile int_array>, volatile int>);
	static_assert(std::same_as<std::tuple_element_t<1, const volatile int_array>, const volatile int>);
	static_assert(std::same_as<decltype(azo::get<0>(std::declval<int_array &>())), int &>);
	static_assert(std::same_as<decltype(azo::get<0>(std::declval<const int_array &>())), const int &>);
	static_assert(std::same_as<decltype(azo::get<0>(std::declval<int_array &&>())), int &&>);
	static_assert(std::same_as<decltype(azo::get<0>(std::declval<const int_array &&>())), const int &&>);
	static_assert(noexcept(azo::get<0>(std::declval<int_array &>())) == ArrayNoexceptEnabled);
	static_assert(noexcept(azo::get<0>(std::declval<const int_array &>())) == ArrayNoexceptEnabled);
	static_assert(noexcept(azo::get<0>(std::declval<int_array &&>())) == ArrayNoexceptEnabled);
	static_assert(noexcept(azo::get<0>(std::declval<const int_array &&>())) == ArrayNoexceptEnabled);
	static_assert(HasExactElementLayout<int>);
	static_assert(HasExactElementLayout<double>);
	static_assert(HasExactElementLayout<AlignedElement>);
	static_assert(can_to_array<int (&)[3]>);
	static_assert(can_to_array<const int (&)[3]>);
	static_assert(can_to_array<std::unique_ptr<int> (&&)[2]>);
	static_assert(!can_to_array<std::unique_ptr<int> (&)[2]>);
	static_assert(!can_to_array<const std::unique_ptr<int> (&&)[2]>);
	static_assert(!can_to_array<int (&)[2][3]>);
	static_assert(!can_to_array<int (&&)[2][3]>);
	static_assert(!can_to_array<unconstructible (&)[2]>);
	static_assert(!can_to_array<unconstructible (&&)[2]>);

	constexpr bool has_constexpr_array_protocol()
	{
		int_array flat{ 1, 2, 3 };
		int_array nested{ { 4, 5, 6 } };
		int_array partial{ 7 };
		auto [first, second, third]						   = flat;
		first											   = 9;
		auto & [firstRef, secondRef, thirdRef]			   = flat;
		firstRef										   = 10;
		FirstByAdl(flat)								   = 11;
		azo::get<1>(flat)								   = 12;
		const auto & [constFirst, constSecond, constThird] = flat;
		static_assert(std::same_as<decltype(constFirst), const int>);
		static_assert(std::same_as<decltype((constFirst)), const int &>);
		flat.swap(flat);

		azo::array<int, 0> empty{};
		empty.swap(empty);
		const int source[]{ 4, 5, 6 };
		auto copied	 = azo::to_array(source);
		auto literal = azo::to_array("abc");

		return first == 9 && second == 2 && third == 3 && firstRef == 11 && secondRef == 12 && thirdRef == 3 && constFirst == 11 && constSecond == 12 &&
			   constThird == 3 && nested == copied && partial[1] == 0 && partial[2] == 0 && flat > nested && flat >= nested && !(flat < nested) &&
			   !(flat <= nested) && flat != nested && copied == nested && !(copied != nested) && literal.size() == 4 && literal[3] == '\0' && empty.empty() &&
			   empty == empty && (empty <=> empty) == std::strong_ordering::equal;
	}

	static_assert(has_constexpr_array_protocol());
} // namespace

TEST(Array, OwnsElementsAndCopiesIndependently)
{
	int_array values{};
	EXPECT_EQ(values.data()[0], 0);
	values.data()[0] = 10;
	values.data()[1] = 20;
	values.data()[2] = 30;

	auto copy = values;
	EXPECT_NE(copy.data(), values.data());
	copy.data()[0] = 99;
	EXPECT_EQ(values.data()[0], 10);
	EXPECT_EQ(copy.data()[0], 99);
	EXPECT_EQ(values.data() + 1, std::addressof(values.data()[1]));
}

TEST(Array, TraversesConstAndMutableElements)
{
	EXPECT_TRUE(has_valid_array_iterators());

	azo::array<int, 1> single{};
	*single.begin()		  = 9;
	const auto & readOnly = single;
	EXPECT_EQ(*readOnly.begin(), 9);
	EXPECT_EQ(*readOnly.rbegin(), 9);
	EXPECT_EQ(readOnly.cbegin(), readOnly.begin());
	EXPECT_EQ(readOnly.cend(), readOnly.end());
	EXPECT_EQ(readOnly.crbegin(), readOnly.rbegin());
	EXPECT_EQ(readOnly.crend(), readOnly.rend());
	EXPECT_EQ(std::next(single.begin()), single.end());
	EXPECT_EQ(std::next(single.rbegin()), single.rend());
}

TEST(Array, EmptyExtentHasNoElements)
{
	azo::array<unconstructible, 0> empty{};
	const auto & readOnly = empty;

	EXPECT_TRUE(empty.empty());
	EXPECT_EQ(empty.size(), 0);
	EXPECT_EQ(empty.max_size(), 0);
	EXPECT_EQ(empty.data(), nullptr);
	EXPECT_EQ(readOnly.data(), nullptr);
	EXPECT_EQ(empty.begin(), empty.end());
	EXPECT_EQ(empty.rbegin(), empty.rend());
	EXPECT_EQ(readOnly.cbegin(), readOnly.cend());
	EXPECT_EQ(readOnly.crbegin(), readOnly.crend());
	EXPECT_EQ(std::ranges::distance(empty), 0);
	EXPECT_EQ(empty.rend() - empty.rbegin(), 0);
}

TEST(Array, ConstructsAndDestroysOwnedElements)
{
	ASSERT_EQ(array_lifetime_probe::s_Live, 0);

	{
		azo::array<array_lifetime_probe, 0> empty{};
		EXPECT_TRUE(empty.empty());
		EXPECT_EQ(array_lifetime_probe::s_Live, 0);

		azo::array<array_lifetime_probe, 3> values{};
		EXPECT_EQ(array_lifetime_probe::s_Live, 3);

		{
			auto copy = values;
			EXPECT_EQ(copy.size(), 3);
			EXPECT_EQ(array_lifetime_probe::s_Live, 6);
		}

		EXPECT_EQ(array_lifetime_probe::s_Live, 3);
	}

	EXPECT_EQ(array_lifetime_probe::s_Live, 0);
}

TEST(Array, ConstructsFromElementLists)
{
	azo::array values{ 10, 20, 30 };
	EXPECT_EQ(values.front(), 10);
	EXPECT_EQ(values.at(1), 20);
	EXPECT_EQ(values.back(), 30);

	int_array partial{ 7 };
	EXPECT_EQ(partial[0], 7);
	EXPECT_EQ(partial[1], 0);
	EXPECT_EQ(partial[2], 0);

	const azo::array<double, 2> converted{ 1, 2 };
	EXPECT_EQ(converted[0], 1.0);
	EXPECT_EQ(converted[1], 2.0);
}

TEST(Array, ConstructsMoveOnlyAndNondefaultElements)
{
	azo::array owned{ std::make_unique<int>(10), std::make_unique<int>(20) };
	auto moved = std::move(owned);
	EXPECT_EQ(*moved.front(), 10);
	EXPECT_EQ(*moved.back(), 20);
	EXPECT_EQ(owned.front(), nullptr);
	EXPECT_EQ(owned.back(), nullptr);

	azo::array<no_default, 2> values{ no_default{ 3 }, no_default{ 4 } };
	EXPECT_EQ(values.front().value, 3);
	EXPECT_EQ(values.back().value, 4);
}

TEST(Array, FillsExistingElements)
{
	int_array values{ 1, 2, 3 };
	values.fill(values.front());
	EXPECT_EQ(values[0], 1);
	EXPECT_EQ(values[1], 1);
	EXPECT_EQ(values[2], 1);

	values.fill(9);
	const auto & readOnly = values;
	EXPECT_EQ(readOnly.front(), 9);
	EXPECT_EQ(readOnly.at(1), 9);
	EXPECT_EQ(readOnly.back(), 9);
}

TEST(Array, FillPreservesAssignmentOnlyAliasedSources)
{
	azo::array<assignment_only, 3> values{ assignment_only{ 1 }, assignment_only{ 2 }, assignment_only{ 3 } };
	values.fill(values.front());
	EXPECT_EQ(values[0].value, 1);
	EXPECT_EQ(values[1].value, 2);
	EXPECT_EQ(values[2].value, 2);
	for (const auto & element : values)
	{
		EXPECT_EQ(element.assignments, 1);
	}
}

TEST(Array, FillPreservesVolatileElements)
{
	azo::array<volatile int, 3> values{};
	const volatile int supplied = 17;
	values.fill(supplied);
	EXPECT_EQ(static_cast<int>(values[0]), 17);
	EXPECT_EQ(static_cast<int>(values[1]), 17);
	EXPECT_EQ(static_cast<int>(values[2]), 17);
}

TEST(Array, EmptyMutationDoesNotRequireElementOperations)
{
	azo::array<non_assignable, 0> left{};
	azo::array<non_assignable, 0> right{};
	non_assignable value{ 17 };
	left.fill(value);
	left.swap(right);
	azo::swap(left, right);
	EXPECT_TRUE(left.empty());
	EXPECT_TRUE(right.empty());

	azo::array<unconstructible, 0> unconstructibleLeft{};
	azo::array<unconstructible, 0> unconstructibleRight{};
	unconstructibleLeft.swap(unconstructibleRight);
	EXPECT_TRUE(unconstructibleLeft.empty());
}

TEST(Array, SwapUsesElementCustomization)
{
	adl_only::s_Swaps = 0;
	azo::array<adl_only, 2> left{ adl_only{ 1 }, adl_only{ 2 } };
	azo::array<adl_only, 2> right{ adl_only{ 3 }, adl_only{ 4 } };
	left.swap(right);
	EXPECT_EQ(left.front().value, 3);
	EXPECT_EQ(left.back().value, 4);
	EXPECT_EQ(right.front().value, 1);
	EXPECT_EQ(right.back().value, 2);
	EXPECT_EQ(adl_only::s_Swaps, 2);

	using std::swap;
	swap(left, right);
	EXPECT_EQ(left.front().value, 1);
	EXPECT_EQ(right.front().value, 3);
	EXPECT_EQ(adl_only::s_Swaps, 4);
}

TEST(Array, SelfSwapUsesElementCustomization)
{
	adl_only::s_Swaps = 0;
	azo::array<adl_only, 2> values{ adl_only{ 1 }, adl_only{ 2 } };
	values.swap(values);
	EXPECT_EQ(values.front().value, 1);
	EXPECT_EQ(values.back().value, 2);
	EXPECT_EQ(adl_only::s_Swaps, 2);

	int_array integers{ 1, 2, 3 };
	integers.swap(integers);
	EXPECT_EQ(integers[0], 1);
	EXPECT_EQ(integers[1], 2);
	EXPECT_EQ(integers[2], 3);
}

TEST(Array, PropagatesElementOperationExceptions)
{
	azo::array<throwing_element, 2> values{ throwing_element{ 1 }, throwing_element{ 2 } };
	throwing_element invalid{ -1 };
	EXPECT_THROW(values.fill(invalid), std::runtime_error);
	EXPECT_EQ(values.front().value, 1);
	EXPECT_EQ(values.back().value, 2);

	azo::array<throwing_element, 2> other{ throwing_element{ -1 }, throwing_element{ 4 } };
	EXPECT_THROW(values.swap(other), std::runtime_error);
	EXPECT_EQ(values.front().value, 1);
	EXPECT_EQ(other.front().value, -1);
}

TEST(Array, AccessesMutableAndConstElements)
{
	int_array values{ 1, 2, 3 };
	values[0]	  = 4;
	values.at(1)  = 5;
	values.back() = 6;
	++values.front();

	const auto & readOnly = values;
	EXPECT_EQ(readOnly[0], 5);
	EXPECT_EQ(readOnly.at(1), 5);
	EXPECT_EQ(readOnly.back(), 6);
	EXPECT_EQ(std::addressof(readOnly.front()), readOnly.data());
	EXPECT_EQ(std::addressof(readOnly.at(2)), readOnly.data() + 2);
	EXPECT_TRUE(has_complete_array_operations());
}

TEST(Array, ComparesLexicographicallyAndRewritesRelations)
{
	const int_array left{ 1, 9, 8 };
	const int_array right{ 2, 0, 0 };
	const int_array equal{ 1, 9, 8 };
	EXPECT_FALSE(left == right);
	EXPECT_TRUE(left != right);
	EXPECT_TRUE(left < right);
	EXPECT_TRUE(left <= right);
	EXPECT_TRUE(right > left);
	EXPECT_TRUE(right >= left);
	EXPECT_FALSE(left > right);
	EXPECT_FALSE(left >= right);
	EXPECT_FALSE(right < left);
	EXPECT_FALSE(right <= left);
	EXPECT_TRUE(left == equal);
	EXPECT_FALSE(left != equal);
	EXPECT_TRUE(left <= equal);
	EXPECT_TRUE(left >= equal);
	EXPECT_EQ(left <=> equal, std::strong_ordering::equal);
	EXPECT_EQ((int_array{ 1, 9, 7 } <=> left), std::strong_ordering::less);
	EXPECT_TRUE(has_constexpr_array_protocol());
}

TEST(Array, ComparesByteElementsWithUnsignedOrdering)
{
	constexpr azo::array<unsigned char, 3> left{ 0, 127, 255 };
	constexpr azo::array<unsigned char, 3> right{ 0, 128, 0 };
	static_assert(left < right);
	EXPECT_EQ(left <=> right, std::strong_ordering::less);
	EXPECT_EQ(right <=> left, std::strong_ordering::greater);
	EXPECT_EQ(left <=> left, std::strong_ordering::equal);

	constexpr azo::array<std::byte, 2> enumLeft{ std::byte{ 0 }, std::byte{ 255 } };
	constexpr azo::array<std::byte, 2> enumRight{ std::byte{ 1 }, std::byte{ 0 } };
	static_assert(enumLeft < enumRight);
	EXPECT_EQ(enumLeft <=> enumRight, std::strong_ordering::less);
}

TEST(Array, PreservesPointerElementOrdering)
{
	azo::array<int, 2> pointees{};
	const pointer_element first{ std::addressof(pointees[0]) };
	const pointer_element second{ std::addressof(pointees[1]) };
	const azo::array<pointer_element, 1> left{ first };
	const azo::array<pointer_element, 1> right{ second };
	const std::array<pointer_element, 1> standardLeft{ first };
	const std::array<pointer_element, 1> standardRight{ second };
	static_assert(std::same_as<decltype(left <=> right), decltype(standardLeft <=> standardRight)>);
	EXPECT_EQ(left <=> right, standardLeft <=> standardRight);
	EXPECT_TRUE(left < right);

	const azo::array<int *, 1> pointerLeft{ first.pointee };
	const azo::array<int *, 1> pointerRight{ second.pointee };
	EXPECT_EQ(pointerLeft <=> pointerRight, std::strong_ordering::less);
}

TEST(Array, PreservesVolatileElementOrdering)
{
	azo::array<volatile unsigned char, 2> left{ 1, 2 };
	azo::array<volatile unsigned char, 2> right{ 1, 3 };
	EXPECT_EQ(left <=> right, std::strong_ordering::less);
	right[1] = 2;
	EXPECT_EQ(left <=> right, std::strong_ordering::equal);
	EXPECT_TRUE(left == right);
}

TEST(Array, PreservesWeakAndLegacyOrdering)
{
	const azo::array<weak_element, 2> left{ weak_element{ 11 }, weak_element{ 21 } };
	const azo::array<weak_element, 2> equivalent{ weak_element{ 19 }, weak_element{ 29 } };
	const azo::array<weak_element, 2> greater{ weak_element{ 19 }, weak_element{ 30 } };
	EXPECT_TRUE(left == equivalent);
	EXPECT_EQ(left <=> equivalent, std::weak_ordering::equivalent);
	EXPECT_EQ(left <=> greater, std::weak_ordering::less);
	EXPECT_EQ(greater <=> left, std::weak_ordering::greater);
	const azo::array<legacy_element, 2> legacy{ legacy_element{ 1 }, legacy_element{ 3 } };
	const azo::array<legacy_element, 2> later{ legacy_element{ 1 }, legacy_element{ 4 } };
	EXPECT_TRUE(legacy == legacy);
	EXPECT_EQ(legacy <=> legacy, std::weak_ordering::equivalent);
	EXPECT_TRUE(legacy < later);
	EXPECT_TRUE(later > legacy);
	const azo::array<spaceship_only_element, 2> spaceship{ spaceship_only_element{ 1 }, spaceship_only_element{ 2 } };
	const azo::array<spaceship_only_element, 2> spaceshipLater{ spaceship_only_element{ 1 }, spaceship_only_element{ 3 } };
	EXPECT_EQ(spaceship <=> spaceshipLater, std::weak_ordering::less);
	EXPECT_EQ(spaceship <=> spaceship, std::weak_ordering::equivalent);
}

TEST(Array, PreservesUnorderedPartialComparisons)
{
	const azo::array<double, 2> unordered{ std::numeric_limits<double>::quiet_NaN(), 0.0 };
	const azo::array<double, 2> ordered{ 1.0, 9.0 };
	EXPECT_EQ(unordered <=> ordered, std::partial_ordering::unordered);
	EXPECT_EQ(ordered <=> unordered, std::partial_ordering::unordered);
	EXPECT_FALSE(unordered == ordered);
	EXPECT_TRUE(unordered != ordered);
	EXPECT_FALSE(unordered < ordered);
	EXPECT_FALSE(unordered <= ordered);
	EXPECT_FALSE(unordered > ordered);
	EXPECT_FALSE(unordered >= ordered);
}

TEST(Array, ShortCircuitsComparisonsAndPropagatesExceptions)
{
	const azo::array<comparison_probe, 2> left
	{
		comparison_probe{ .value = 1 },
		comparison_probe{
			.value = 7,
			.fails = true,
		},
	};

	const azo::array<comparison_probe, 2> right
	{
		comparison_probe{ .value = 2 },
		comparison_probe{
			.value = 7,
			.fails = true,
		},
	};
	comparison_probe::s_Equalities = 0;
	comparison_probe::s_Orderings  = 0;
	EXPECT_FALSE(left == right);
	EXPECT_EQ(comparison_probe::s_Equalities, 1);
	EXPECT_EQ(comparison_probe::s_Orderings, 0);
	EXPECT_EQ(left <=> right, std::strong_ordering::less);
	EXPECT_EQ(comparison_probe::s_Orderings, 1);
	const azo::array<comparison_probe, 2> prefix{ comparison_probe{ .value = 1 }, comparison_probe{ .value = 7 } };
	EXPECT_THROW(AZO_DISCARD(left == prefix), std::runtime_error);
	EXPECT_THROW(AZO_DISCARD(left <=> prefix), std::runtime_error);
	EXPECT_EQ(comparison_probe::s_Equalities, 3);
	EXPECT_EQ(comparison_probe::s_Orderings, 3);
}

TEST(Array, ExposesTupleReferencesAndMovesRvalueElements)
{
	int_array values{ 1, 2, 3 };
	EXPECT_EQ(std::addressof(azo::get<0>(values)), values.data());
	EXPECT_EQ(std::addressof(FirstByAdl(values)), values.data());
	const auto & readOnly = values;
	EXPECT_EQ(std::addressof(azo::get<2>(readOnly)), values.data() + 2);
	auto & [first, second, third] = values;
	second						  = 20;
	EXPECT_EQ(values[1], 20);
	EXPECT_EQ(std::addressof(first), values.data());
	EXPECT_EQ(std::addressof(third), values.data() + 2);
	azo::array owned{ std::make_unique<int>(10), std::make_unique<int>(30) };
	auto extracted = azo::get<0>(std::move(owned));
	EXPECT_EQ(*extracted, 10);
	EXPECT_EQ(owned[0], nullptr);
	EXPECT_EQ(*owned[1], 30);
	auto [movedFirst, movedSecond] = std::move(owned);
	EXPECT_EQ(movedFirst, nullptr);
	EXPECT_EQ(*movedSecond, 30);
	EXPECT_EQ(owned[1], nullptr);
}

TEST(Array, CopiesCArrayValuesAndLiteralTerminator)
{
	int source[]{ 3, 4, 5 };
	auto copied = azo::to_array(source);
	static_assert(std::same_as<decltype(copied), azo::array<int, 3>>);
	copied[0] = 9;
	EXPECT_EQ(source[0], 3);
	EXPECT_EQ(copied[1], 4);
	EXPECT_EQ(copied[2], 5);
	const int constSource[]{ 6, 7 };
	auto constCopied = azo::to_array(constSource);
	static_assert(std::same_as<decltype(constCopied), azo::array<int, 2>>);
	constCopied[0] = 8;
	EXPECT_EQ(constSource[0], 6);
	auto literal = azo::to_array("array");
	static_assert(std::same_as<decltype(literal), azo::array<char, 6>>);
	EXPECT_EQ(literal.back(), '\0');
	EXPECT_EQ(std::string(literal.data()), "array");
	no_default nondefault[]{ no_default{ 3 }, no_default{ 4 } };
	auto nondefaultCopy = azo::to_array(nondefault);
	EXPECT_EQ(nondefaultCopy[0].value, 3);
	EXPECT_EQ(nondefaultCopy[1].value, 4);
}

TEST(Array, MovesRvalueCArrayElements)
{
	std::unique_ptr<int> source[]{ std::make_unique<int>(12), std::make_unique<int>(34) };
	auto owned = azo::to_array(std::move(source));
	static_assert(std::same_as<decltype(owned), azo::array<std::unique_ptr<int>, 2>>);
	EXPECT_EQ(*owned[0], 12);
	EXPECT_EQ(*owned[1], 34);
	EXPECT_EQ(source[0], nullptr);
	EXPECT_EQ(source[1], nullptr);
}

TEST(Array, StoresElementsWithoutNonemptyLayoutOverhead)
{
	const azo::array<int, 3> integers{ 1, 2, 3 };
	const azo::array<double, 3> doubles{ 1.0, 2.0, 3.0 };
	const azo::array<AlignedElement, 3> aligned{ AlignedElement{ 1 }, AlignedElement{ 2 }, AlignedElement{ 3 } };
	EXPECT_EQ(static_cast<const void *>(std::addressof(integers)), static_cast<const void *>(integers.data()));
	EXPECT_EQ(static_cast<const void *>(std::addressof(doubles)), static_cast<const void *>(doubles.data()));
	EXPECT_EQ(static_cast<const void *>(std::addressof(aligned)), static_cast<const void *>(aligned.data()));
	for (std::size_t index = 0; index < 3; ++index)
	{
		EXPECT_EQ(std::addressof(integers[index]), integers.data() + index);
		EXPECT_EQ(std::addressof(doubles[index]), doubles.data() + index);
		EXPECT_EQ(std::addressof(aligned[index]), aligned.data() + index);
	}
}

TEST(Array, SwapsVolatileElements)
{
	azo::array<volatile int, 2> left{ 1, 2 };
	azo::array<volatile int, 2> right{ 3, 4 };
	left.swap(right);
	EXPECT_EQ(static_cast<int>(left[0]), 3);
	EXPECT_EQ(static_cast<int>(left[1]), 4);
	EXPECT_EQ(static_cast<int>(right[0]), 1);
	EXPECT_EQ(static_cast<int>(right[1]), 2);
	left.swap(left);
	EXPECT_EQ(static_cast<int>(left[0]), 3);
	EXPECT_EQ(static_cast<int>(left[1]), 4);
}

TEST(ArrayDeathTest, AtRejectsOutOfRange)
{
	int_array values{ 1, 2, 3 };
	const auto & readOnly = values;
	EXPECT_DEATH(AZO_DISCARD(values.at(values.size())), array_death_output{});
	EXPECT_DEATH(AZO_DISCARD(readOnly.at(readOnly.size())), array_death_output{});
	EXPECT_DEATH(AZO_DISCARD(values.at(static_cast<std::size_t>(-1))), array_death_output{});

	azo::array<int, 0> empty{};
	const auto & constEmpty = empty;
	EXPECT_DEATH(AZO_DISCARD(empty.at(0)), array_death_output{});
	EXPECT_DEATH(AZO_DISCARD(constEmpty.at(0)), array_death_output{});
}

TEST(ArrayDeathTest, AtAbortsIfFailureHandlerReturns)
{
	int_array values{ 1, 2, 3 };
	EXPECT_DEATH(
		{
			azo::debug::set_failure_handler([](const azo::debug::assertion_info &) {});
			AZO_DISCARD(values.at(values.size()));
		},
		array_death_output{});
}

#ifndef NDEBUG
TEST(ArrayDeathTest, ChecksIndexAndEmptyEndpointPreconditions)
{
	int_array values{ 1, 2, 3 };
	const auto & readOnly = values;
	EXPECT_DEATH(AZO_DISCARD(values[values.size()]), array_death_output{});
	EXPECT_DEATH(AZO_DISCARD(readOnly[readOnly.size()]), array_death_output{});

	azo::array<int, 0> empty{};
	const auto & constEmpty = empty;
	EXPECT_DEATH(AZO_DISCARD(empty.front()), array_death_output{});
	EXPECT_DEATH(AZO_DISCARD(constEmpty.front()), array_death_output{});
	EXPECT_DEATH(AZO_DISCARD(empty.back()), array_death_output{});
	EXPECT_DEATH(AZO_DISCARD(constEmpty.back()), array_death_output{});
}
#endif
