#include "azoth/base/pp/discard.hpp"
#include "azoth/core/stl/array.hpp"

#include <gtest/gtest.h>

#include <azoth/core/stl/cstring_view.hpp>

#include <compare>
#include <cstddef>
#include <cstring>
#include <format>
#include <functional>
#include <iterator>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_set>

using namespace azo::literals;

static_assert(sizeof(azo::c_string_view) == sizeof(const char *) + sizeof(std::size_t));
static_assert(std::is_trivially_copyable_v<azo::c_string_view>);
static_assert(std::ranges::view<azo::c_string_view>);
static_assert(std::ranges::borrowed_range<azo::c_string_view>);
static_assert(std::ranges::contiguous_range<azo::c_string_view>);
static_assert(*azo::c_string_view{}.c_str() == '\0');
static_assert("hello"_csv == "hello");
static_assert(!std::is_constructible_v<azo::c_string_view, std::string_view>);

TEST(CStringView, DefaultAndExplicitLengthRemainTerminated)
{
	const azo::c_string_view empty;
	EXPECT_TRUE(empty.empty());
	EXPECT_EQ(std::strlen(empty.c_str()), 0);

	constexpr azo::array characters{ 'a', '\0', 'b', '\0' };
	const azo::c_string_view value{ characters.data(), 3 };
	EXPECT_EQ(value.size(), 3);
	EXPECT_EQ(value.at(1), '\0');
	EXPECT_EQ(value.at(value.size()), '\0');
}

TEST(CStringView, BorrowsStringAndPreservesTerminationAfterPrefixRemoval)
{
	std::string owner		 = "prefix-tail";
	azo::c_string_view value = owner;
	value.remove_prefix(7);
	EXPECT_EQ(value, "tail");
	EXPECT_EQ(value.c_str(), std::next(owner.c_str(), 7));
	EXPECT_EQ(std::strlen(value.c_str()), value.size());
	EXPECT_EQ(value.substr(1, 2), std::string_view("ai"));
}

TEST(CStringView, ComparisonSearchAndStandardHooks)
{
	const azo::c_string_view value = "alpha";
	EXPECT_TRUE(value < "beta");
	EXPECT_EQ(value <=> azo::c_string_view{ "alpha" }, std::strong_ordering::equal);
	EXPECT_TRUE(value.starts_with("al"));
	EXPECT_EQ(value.find("ph"), 2);
	EXPECT_EQ(value.at(value.size()), '\0');
	EXPECT_DEATH(AZO_DISCARD(value.at(value.size() + 1)), "basic_c_string_view::at pos past size");
	EXPECT_EQ(std::hash<azo::c_string_view>{}(value), std::hash<std::string_view>{}("alpha"));
	EXPECT_TRUE(std::unordered_set<azo::c_string_view>{ "alpha" }.contains(value));
	EXPECT_EQ(std::format("{:>7}", value), "  alpha");
}

TEST(CStringView, WideAndUtfLiterals)
{
	EXPECT_EQ(L"wide"_csv.size(), 4);
	EXPECT_EQ(u8"utf8"_csv.size(), 4);
	EXPECT_EQ(u"utf16"_csv.size(), 5);
	EXPECT_EQ(U"utf32"_csv.size(), 5);
}
