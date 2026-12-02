#include "azoth/core/stl/array.hpp"

#include <gtest/gtest.h>

#include <azoth/core/stl/variant.hpp>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace
{

	struct throwing_value
	{
		throwing_value()
		{
			throw std::runtime_error("construction failed");
		}

		throwing_value(const throwing_value &)			   = default;
		throwing_value(throwing_value &&)				   = default;
		throwing_value & operator=(const throwing_value &) = default;
		throwing_value & operator=(throwing_value &&)	   = default;
		virtual ~throwing_value()						   = default;
	};

	template <std::size_t... Indices>
	auto make_wide_variant(std::index_sequence<Indices...>) -> azo::variant<std::integral_constant<std::size_t, Indices>..., throwing_value>;

	using wide_variant = decltype(make_wide_variant(std::make_index_sequence<16>{}));

	TEST(Variant, NonvoidMultiVisitInvokesOneAlternative)
	{
		using five_alternatives = azo::variant<std::uint32_t, float, std::uint64_t, std::int32_t, double>;
		const azo::array alternatives
		{
			five_alternatives{ std::in_place_index<0>, 7u },
			five_alternatives{ std::in_place_index<1>, 7.0f },
			five_alternatives{ std::in_place_index<2>, std::uint64_t{ 7 } },
			five_alternatives{ std::in_place_index<3>, std::int32_t{ 7 } },
			five_alternatives{ std::in_place_index<4>, 7.0 },
		};
		for (const auto & left : alternatives)
		{
			for (const auto & right : alternatives)
			{
				std::uint32_t visits = 0;
				const auto sum		 = azo::visit<std::uint32_t>(
					[&](const auto & first, const auto & second)
					{
						++visits;
						return static_cast<std::uint32_t>(first) + static_cast<std::uint32_t>(second);
					},
					left,
					right);
				EXPECT_EQ(sum, 14u);
				EXPECT_EQ(visits, 1u);
			}
		}
	}

	TEST(Variant, RejectsValuelessMultiVisitBeforeDispatch)
	{
		azo::variant<std::uint32_t, throwing_value> empty(std::in_place_index<0>, 7u);
		EXPECT_THROW(empty.emplace<1>(), std::runtime_error);
		ASSERT_TRUE(empty.valueless_by_exception());
		azo::variant<std::uint32_t, float> other(std::in_place_index<1>, 1.0f);
		std::uint32_t visits = 0;
		EXPECT_DEATH(azo::visit<void>(
						 [&](auto &&, auto &&)
						 {
							 ++visits;
						 },
						 empty,
						 other),
			"variant is valueless");
		EXPECT_EQ(visits, 0u);
	}

	TEST(Variant, RejectsValuelessSingleVisit)
	{
		azo::variant<std::uint32_t, throwing_value> empty(std::in_place_index<0>, 7u);
		EXPECT_THROW(empty.emplace<1>(), std::runtime_error);
		ASSERT_TRUE(empty.valueless_by_exception());
		EXPECT_DEATH(azo::visit<void>([](auto &&) {}, empty), "variant is valueless");
	}

	TEST(Variant, RejectsValuelessLargeDispatch)
	{
		wide_variant empty(std::in_place_index<0>);
		wide_variant other(std::in_place_index<3>);
		std::uint32_t visits = 0;
		azo::visit<void>(
			[&](auto &&, auto &&)
			{
				++visits;
			},
			empty,
			other);
		ASSERT_EQ(visits, 1u);
		EXPECT_THROW(empty.emplace<16>(), std::runtime_error);
		ASSERT_TRUE(empty.valueless_by_exception());
		EXPECT_DEATH(azo::visit<void>(
						 [&](auto &&, auto &&)
						 {
							 ++visits;
						 },
						 empty,
						 other),
			"variant is valueless");
		EXPECT_EQ(visits, 1u);
	}

} // namespace
