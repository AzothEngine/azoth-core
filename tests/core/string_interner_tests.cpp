#include "azoth/base/pp/discard.hpp"
#include "azoth/core/stl/vector.hpp"

#include <gtest/gtest.h>

#include <azoth/core/stl/string_interner.hpp>

#include <cstddef>
#include <iterator>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace
{

	static_assert(!std::is_copy_constructible_v<azo::string_interner>);
	static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_constructible_v<azo::string_interner>);

	TEST(StringInterner, OwnsTextAndDeduplicatesWithoutAllocatingAgain)
	{
		azo::string_interner symbols;
		std::string name  = "vertex";
		const auto vertex = symbols.intern(name);
		const auto used	  = symbols.bytes_used();
		name.at(0)		  = 'p';
		EXPECT_EQ(symbols.lookup(vertex), "vertex");
		EXPECT_EQ(symbols.intern("vertex"), vertex);
		EXPECT_EQ(symbols.bytes_used(), used);
		EXPECT_EQ(symbols.find("vertex"), vertex);
		EXPECT_FALSE(symbols.find("fragment"));
		EXPECT_EQ(symbols.size(), 1u);
		EXPECT_EQ(*std::next(symbols.c_str(vertex), 6), '\0');
	}

	TEST(StringInterner, EmptyAndEmbeddedNullStringsRemainDistinct)
	{
		azo::string_interner symbols;
		const auto empty  = symbols.intern({});
		const auto prefix = symbols.intern("air");
		const std::string embedded("air\0kernel", 10);
		const auto full = symbols.intern(embedded);
		EXPECT_NE(empty, prefix);
		EXPECT_NE(prefix, full);
		EXPECT_TRUE(symbols.lookup(empty).empty());
		EXPECT_EQ(*symbols.c_str(empty), '\0');
		EXPECT_EQ(symbols.lookup(full), embedded);
		EXPECT_EQ(symbols.lookup(full).size(), 10u);
		EXPECT_EQ(symbols.intern(embedded), full);
	}

	TEST(StringInterner, IDsAndViewsRemainStableAcrossGrowth)
	{
		azo::string_interner symbols;
		const auto first	 = symbols.intern("compute");
		const auto borrowed	 = symbols.lookup(first);
		const char * address = borrowed.data();

		for (int index = 0; index < 5000; ++index)
		{
			const auto name	  = "kernel_" + std::to_string(index);
			const auto symbol = symbols.intern(name);
			EXPECT_EQ(symbols.lookup(symbol), name);
		}

		symbols.reserve(10000);
		EXPECT_EQ(symbols.lookup(first).data(), address);
		EXPECT_EQ(borrowed, "compute");
		EXPECT_EQ(symbols.find("compute"), first);
		EXPECT_EQ(symbols.intern("compute"), first);
	}

	// NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move): The move constructor clears the source so reuse is intended.
	TEST(StringInterner, MoveTransfersViewsAndSourceCanBeReused)
	{
		azo::string_interner original;
		const auto symbol = original.intern("fragment");
		const auto view	  = original.lookup(symbol);
		azo::string_interner moved(std::move(original));
		EXPECT_TRUE(original.empty());
		EXPECT_EQ(moved.lookup(symbol).data(), view.data());
		const auto replacement = original.intern("vertex");
		EXPECT_EQ(original.lookup(replacement), "vertex");
		azo::string_interner assigned;
		const auto oldSymbol = assigned.intern("compute");
		EXPECT_EQ(assigned.lookup(oldSymbol), "compute");
		assigned = std::move(moved);
		EXPECT_TRUE(moved.empty());
		EXPECT_EQ(assigned.lookup(symbol).data(), view.data());
		EXPECT_EQ(view, "fragment");
		const auto mesh = moved.intern("mesh");
		swap(assigned, moved);
		EXPECT_EQ(assigned.lookup(mesh), "mesh");
		EXPECT_EQ(moved.lookup(symbol), "fragment");
	}

	// NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move)

	TEST(StringInterner, ClearBoundsAndReservationOverflow)
	{
		azo::string_interner symbols;
		const auto symbol = symbols.intern("kernel");
		EXPECT_DEATH(AZO_DISCARD(symbols.lookup(symbol + 1)), "string_interner symbol out of range");
		symbols.clear();
		EXPECT_TRUE(symbols.empty());
		EXPECT_EQ(symbols.bytes_used(), 0u);
		EXPECT_FALSE(symbols.find("kernel"));
		EXPECT_DEATH(AZO_DISCARD(symbols.lookup(symbol)), "string_interner symbol out of range");
		EXPECT_DEATH(symbols.reserve(std::numeric_limits<std::size_t>::max()), "string_interner symbol count exceeded");
		const auto next = symbols.intern("module");
		EXPECT_EQ(symbols.lookup(next), "module");
	}

	TEST(StringInterner, ClearReusesStorageAcrossRepeatedMultiBlockWorkloads)
	{
		azo::string_interner symbols;
		azo::vector<std::string> names;
		names.reserve(100);
		for (int index = 0; index < 100; ++index)
		{
			names.push_back(std::string(200 + index, 'k') + std::to_string(index));
		}

		auto intern = [&symbols, &names]
		{
			azo::vector<const char *> addresses;
			for (auto const & name : names)
			{
				auto const symbol = symbols.intern(name);
				EXPECT_EQ(symbols.lookup(symbol), name);
				addresses.push_back(symbols.c_str(symbol));
			}

			return addresses;
		};
		auto const original = intern();
		auto const used		= symbols.bytes_used();
		for (int cycle = 0; cycle < 5; ++cycle)
		{
			symbols.clear();
			EXPECT_TRUE(symbols.empty());
			EXPECT_EQ(symbols.bytes_used(), 0u);
			EXPECT_EQ(intern(), original);
			EXPECT_EQ(symbols.bytes_used(), used);
		}
	}

} // namespace
