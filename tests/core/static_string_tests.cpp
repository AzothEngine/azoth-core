#include <gtest/gtest.h>

#include <azoth/core/stl/static_string.hpp>

#include <iterator>
#include <string_view>

namespace
{

	static_assert(azo::static_string<5>{ "hello" }.view() == "hello");
	static_assert(azo::static_string<0>::capacity() == 0);

	TEST(StaticString, ExactCapacityAndNullTermination)
	{
		azo::static_string<5> name;
		ASSERT_TRUE(name.try_assign("hello"));
		EXPECT_EQ(name.size(), 5);
		EXPECT_EQ(name.view(), "hello");
		EXPECT_EQ(*std::next(name.c_str(), 5), '\0');
	}

	TEST(StaticString, OverflowPreservesValue)
	{
		azo::static_string<5> name{ "ab" };
		EXPECT_FALSE(name.try_append("cdef"));
		EXPECT_EQ(name.view(), "ab");

		EXPECT_FALSE(name.try_assign("abcdef"));
		EXPECT_EQ(name.view(), "ab");

		EXPECT_TRUE(name.try_append("cde"));
		EXPECT_EQ(name.view(), "abcde");
	}

	TEST(StaticString, ZeroCapacity)
	{
		azo::static_string<0> name;
		EXPECT_TRUE(name.try_append(""));
		EXPECT_FALSE(name.try_append("x"));
		EXPECT_TRUE(name.empty());
		EXPECT_EQ(*name.c_str(), '\0');
	}

	TEST(StaticString, ViewRetainsEmbeddedNull)
	{
		azo::static_string<4> name;
		ASSERT_TRUE(name.try_assign(std::string_view{ "a\0b", 3 }));
		EXPECT_EQ(name.view(), (std::string_view{ "a\0b", 3 }));

		name.clear();
		EXPECT_TRUE(name.empty());
		EXPECT_EQ(*name.c_str(), '\0');
	}

	TEST(StaticString, AssignsOwnView)
	{
		azo::static_string<6> name{ "abcdef" };
		ASSERT_TRUE(name.try_assign(name.view().substr(2)));
		EXPECT_EQ(name.view(), "cdef");

		ASSERT_TRUE(name.try_append(name.view().substr(0, 2)));
		EXPECT_EQ(name.view(), "cdefcd");
	}

} // namespace
