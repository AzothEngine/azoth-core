#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"

#include <gtest/gtest.h>

#include <azoth/core/stl/flat_hash_map.hpp>
#include <azoth/core/stl/flat_hash_set.hpp>
#include <azoth/core/stl/vector.hpp>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <random>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace
{

	static_assert(std::ranges::forward_range<azo::flat_hash_map<int, int>>);
	static_assert(std::ranges::forward_range<const azo::flat_hash_map<int, int>>);
	static_assert(std::is_convertible_v<azo::flat_hash_map<int, int>::iterator, azo::flat_hash_map<int, int>::const_iterator>);
	static_assert(std::ranges::forward_range<azo::flat_hash_set<int>>);
	static_assert(std::is_const_v<std::remove_reference_t<decltype(std::declval<azo::flat_hash_map<int, int>::iterator>()->first)>>);
	static_assert(std::is_const_v<std::remove_reference_t<std::ranges::range_reference_t<azo::flat_hash_set<int>>>>);
	static_assert(!std::is_copy_constructible_v<azo::flat_hash_map<int, std::unique_ptr<int>>>);

	struct collision_hash
	{
		std::size_t operator()(int /*unused*/) const AZO_NOEXCEPT
		{
			return 7;
		}
	};

	struct identity_hash
	{
		std::size_t operator()(std::uint64_t key) const AZO_NOEXCEPT
		{
			return static_cast<std::size_t>(key);
		}
	};

	// Entries sit in one bucket array so their addresses show which buckets are neighbors.
	std::size_t longest_occupied_run(const azo::flat_hash_set<std::uint64_t, identity_hash> & keys)
	{
		azo::vector<std::uintptr_t> addresses;
		for (const std::uint64_t & key : keys)
		{
			addresses.push_back(std::bit_cast<std::uintptr_t>(&key));
		}

		std::uintptr_t stride = std::numeric_limits<std::uintptr_t>::max();
		for (std::size_t i = 1; i < addresses.size(); ++i)
		{
			stride = std::min(stride, azo::at(addresses, i) - azo::at(addresses, i - 1));
		}

		std::size_t run		= 1;
		std::size_t longest = 1;
		for (std::size_t i = 1; i < addresses.size(); ++i)
		{
			run		= azo::at(addresses, i) - azo::at(addresses, i - 1) == stride ? run + 1 : 1;
			longest = std::max(longest, run);
		}

		return longest;
	}

	struct salted_hash
	{
		std::size_t salt = 0;

		std::size_t operator()(int key) const AZO_NOEXCEPT
		{
			return std::hash<int>{}(key) ^ salt;
		}
	};

	struct text_hash
	{
		using is_transparent = void;

		std::size_t operator()(std::string_view key) const AZO_NOEXCEPT
		{
			return std::hash<std::string_view>{}(key);
		}
	};

	struct throwing_hash
	{
		bool * fail = nullptr;

		std::size_t operator()(int key) const
		{
			if ((fail != nullptr) && *fail)
			{
				throw std::runtime_error("hash failed");
			}

			return std::hash<int>{}(key);
		}
	};

	struct throwing_equal
	{
		bool * fail = nullptr;

		bool operator()(int left, int right) const
		{
			if ((fail != nullptr) && *fail)
			{
				throw std::runtime_error("comparison failed");
			}

			return left == right;
		}
	};

	struct hash_lifetime
	{
		static inline int s_Live	   = 0;
		static inline int s_CopiesLeft = -1;
		int value;

		explicit hash_lifetime(int number) : value(number)
		{
			++s_Live;
		}

		hash_lifetime(const hash_lifetime & other) : value(other.value)
		{
			if (s_CopiesLeft == 0)
			{
				throw std::runtime_error("hash entry copy failed");
			}

			if (s_CopiesLeft > 0)
			{
				--s_CopiesLeft;
			}

			++s_Live;
		}

		// NOLINTNEXTLINE(bugprone-unsafe-to-allow-exceptions): The rollback test needs the throwing copy path of move_if_noexcept.
		hash_lifetime(hash_lifetime && other) AZO_NOEXCEPT_COND(false) : value(other.value)
		{
			++s_Live;
			other.value = -1;
		}

		hash_lifetime & operator=(const hash_lifetime &) = delete;
		hash_lifetime & operator=(hash_lifetime &&)		 = delete;

		~hash_lifetime()
		{
			--s_Live;
		}
	};

	struct move_only_key
	{
		int value;

		explicit move_only_key(int number) : value(number) {}

		move_only_key(const move_only_key &) = delete;

		move_only_key(move_only_key && other) AZO_NOEXCEPT : value(std::exchange(other.value, -1)) {}

		move_only_key & operator=(const move_only_key &) = delete;
		move_only_key & operator=(move_only_key &&)		 = delete;
		~move_only_key()								 = default;
	};

	struct move_counter
	{
		std::size_t * moves;

		explicit move_counter(std::size_t & count) : moves(&count) {}

		move_counter(const move_counter &) = delete;

		move_counter(move_counter && other) AZO_NOEXCEPT : moves(other.moves)
		{
			++*moves;
		}

		move_counter & operator=(const move_counter &) = delete;
		move_counter & operator=(move_counter &&)	   = delete;
		~move_counter()								   = default;
	};

	struct move_only_key_hash
	{
		std::size_t operator()(const move_only_key & key) const AZO_NOEXCEPT
		{
			return std::hash<int>{}(key.value);
		}

		std::size_t operator()(int key) const AZO_NOEXCEPT
		{
			return std::hash<int>{}(key);
		}
	};

	struct move_only_key_equal
	{
		bool operator()(const move_only_key & left, const move_only_key & right) const AZO_NOEXCEPT
		{
			return left.value == right.value;
		}

		bool operator()(const move_only_key & left, int right) const AZO_NOEXCEPT
		{
			return left.value == right;
		}
	};

	struct copy_only_mapped
	{
		int value;

		explicit copy_only_mapped(int number) : value(number) {}

		copy_only_mapped(const copy_only_mapped &)			   = default;
		copy_only_mapped(copy_only_mapped &&)				   = delete;
		copy_only_mapped & operator=(const copy_only_mapped &) = delete;
		copy_only_mapped & operator=(copy_only_mapped &&)	   = delete;
		~copy_only_mapped()									   = default;
	};

	struct copy_only_key
	{
		int value;

		explicit copy_only_key(int number) : value(number) {}

		copy_only_key(const copy_only_key &)			 = default;
		copy_only_key(copy_only_key &&)					 = delete;
		copy_only_key & operator=(const copy_only_key &) = delete;
		copy_only_key & operator=(copy_only_key &&)		 = delete;
		~copy_only_key()								 = default;
		bool operator==(const copy_only_key &) const	 = default;
	};

	struct copy_only_key_hash
	{
		std::size_t operator()(const copy_only_key & key) const AZO_NOEXCEPT
		{
			return std::hash<int>{}(key.value);
		}
	};

	TEST(FlatHash, CopyOnlySetKeysSurviveEmplacementInsertionAndRehash)
	{
		azo::flat_hash_set<copy_only_key, copy_only_key_hash> keys;
		for (int key = 0; key < 150; ++key)
		{
			keys.emplace(key);
		}

		keys.insert(copy_only_key{ 175 });
		keys.rehash(1024);
		for (int key = 0; key < 150; ++key)
		{
			ASSERT_TRUE(keys.contains(copy_only_key{ key }));
		}

		EXPECT_TRUE(keys.contains(copy_only_key{ 175 }));
		const auto copied = keys;
		EXPECT_EQ(keys, copied);
	}

	TEST(FlatHash, CopyOnlyMappedValuesSurviveInsertionAndRehash)
	{
		azo::flat_hash_map<int, copy_only_mapped> numbers;
		for (int key = 0; key < 120; ++key)
		{
			numbers.try_emplace(key, key * 2);
		}

		numbers.rehash(512);
		for (int key = 0; key < 120; ++key)
		{
			ASSERT_EQ(numbers.at(key).value, key * 2);
		}

		auto copied = numbers;
		ASSERT_EQ(copied.size(), numbers.size());
		for (int key = 0; key < 120; ++key)
		{
			ASSERT_EQ(copied.at(key).value, key * 2);
		}
	}

	TEST(FlatHash, MapInsertionAssignmentAndIteration)
	{
		azo::flat_hash_map<int, std::string> names{ { 1, "vertex" }, { 2, "fragment" } };
		EXPECT_FALSE(names.insert({ 1, "compute" }).second);
		EXPECT_EQ(names.at(1), "vertex");
		EXPECT_TRUE(names.try_emplace(3, "compute").second);
		EXPECT_FALSE(names.insert_or_assign(2, "pixel").second);
		names[4] = "mesh";
		EXPECT_EQ(names.find(2)->second, "pixel");
		EXPECT_EQ(std::as_const(names).at(3), "compute");
		EXPECT_DEATH(AZO_DISCARD(names.at(99)), "flat_hash_map key not found");
		EXPECT_DEATH(AZO_DISCARD(std::as_const(names).at(99)), "flat_hash_map key not found");
		EXPECT_EQ(std::ranges::distance(names), 4);
		auto mutableIterator = names.begin();
		azo::flat_hash_map<int, std::string>::const_iterator immutableIterator(mutableIterator);
		EXPECT_EQ(mutableIterator, immutableIterator);
		mutableIterator->second += "_stage";
		EXPECT_TRUE(immutableIterator->second.ends_with("_stage"));
		EXPECT_EQ(names.count(99), 0u);
		EXPECT_EQ(names.erase(99), 0u);
	}

	TEST(FlatHash, CollisionChainsSurviveErasureAndTombstoneReuse)
	{
		azo::flat_hash_map<int, int, collision_hash> numbers;
		for (int key = 0; key < 300; ++key)
		{
			numbers.emplace(key, key * 2);
		}

		for (int key = 0; key < 300; key += 2)
		{
			EXPECT_EQ(numbers.erase(key), 1u);
		}

		for (int key = 1; key < 300; key += 2)
		{
			ASSERT_EQ(numbers.at(key), key * 2);
		}

		for (int key = 300; key < 700; ++key)
		{
			numbers.try_emplace(key, key * 2);
		}

		numbers.rehash(numbers.bucket_count());
		for (int key = 300; key < 700; ++key)
		{
			ASSERT_EQ(numbers.at(key), key * 2);
		}

		for (auto entry = numbers.begin(); entry != numbers.end();)
		{
			entry = numbers.erase(entry);
		}

		EXPECT_TRUE(numbers.empty());

		numbers.emplace(7, 19);
		EXPECT_EQ(numbers.at(7), 19);
		EXPECT_LE(numbers.load_factor(), numbers.max_load_factor());
	}

	TEST(FlatHash, ReplacingKeysNearTheLoadLimitMovesFewEntries)
	{
		static constexpr int live	  = 767;
		static constexpr int replaced = 4096;

		std::size_t moves = 0;
		azo::flat_hash_map<int, move_counter> entries;
		for (int key = 0; key < live; ++key)
		{
			entries.try_emplace(key, moves);
		}

		ASSERT_EQ(entries.bucket_count(), 1024u);

		moves = 0;
		for (int key = 0; key < replaced; ++key)
		{
			ASSERT_EQ(entries.erase(key), 1u);
			ASSERT_TRUE(entries.try_emplace(key + live, moves).second);
		}

		EXPECT_EQ(entries.size(), static_cast<std::size_t>(live));
		EXPECT_LE(entries.bucket_count(), 2048u);
		EXPECT_LT(moves, static_cast<std::size_t>(replaced) * 8);
	}

	TEST(FlatHash, SetCollisionErasureAndIteration)
	{
		azo::flat_hash_set<int, collision_hash> keys;
		for (int key = 0; key < 200; ++key)
		{
			keys.insert(key);
		}

		for (int key = 0; key < 200; key += 3)
		{
			keys.erase(key);
		}

		for (int key = 0; key < 200; ++key)
		{
			EXPECT_EQ(keys.contains(key), key % 3 != 0);
		}

		for (auto entry = keys.begin(); entry != keys.end();)
		{
			entry = keys.erase(entry);
		}

		EXPECT_TRUE(keys.empty());

		keys.insert({ 17, 23, 17 });
		EXPECT_EQ(keys.size(), 2u);
		EXPECT_EQ(keys.count(17), 1u);
		EXPECT_EQ(keys.count(91), 0u);
	}

	TEST(FlatHash, MoveOnlyMappedValuesAndDuplicateTryEmplace)
	{
		azo::flat_hash_map<std::string, std::unique_ptr<int>> numbers;
		numbers.try_emplace("vertex", std::make_unique<int>(3));
		auto unused = std::make_unique<int>(5);
		EXPECT_FALSE(numbers.try_emplace("vertex", std::move(unused)).second);
		EXPECT_EQ(*unused, 5);

		for (int key = 0; key < 120; ++key)
		{
			numbers.try_emplace(std::to_string(key), std::make_unique<int>(key));
		}

		numbers.reserve(1024);
		EXPECT_EQ(*numbers.at("vertex"), 3);
		for (int key = 0; key < 120; ++key)
		{
			ASSERT_EQ(*numbers.at(std::to_string(key)), key);
		}

		auto moved = std::move(numbers);
		// NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move): The move constructor clears the source so reuse is intended.
		EXPECT_TRUE(numbers.empty());

		numbers.try_emplace("fragment", std::make_unique<int>(7));
		EXPECT_EQ(*numbers.at("fragment"), 7);
		EXPECT_EQ(*moved.at("vertex"), 3);
	}

	TEST(FlatHash, MoveOnlySetKeysSurviveRehash)
	{
		azo::flat_hash_set<move_only_key, move_only_key_hash, move_only_key_equal> keys;
		for (int key = 0; key < 150; ++key)
		{
			keys.emplace(key);
		}

		keys.reserve(1024);
		for (int key = 0; key < 150; ++key)
		{
			ASSERT_TRUE(keys.contains(key));
		}

		EXPECT_EQ(keys.erase(17), 1u);
		EXPECT_FALSE(keys.contains(17));
	}

	TEST(FlatHash, HeterogeneousTextLookup)
	{
		azo::flat_hash_map<std::string, int, text_hash, std::equal_to<>> names;
		names.emplace("compute", 17);
		EXPECT_TRUE(names.contains(std::string_view("compute")));
		EXPECT_EQ(names.at("compute"), 17);
		EXPECT_EQ(names.erase(std::string_view("compute")), 1u);
		azo::flat_hash_set<std::string, text_hash, std::equal_to<>> keys;
		keys.emplace("vertex");
		EXPECT_TRUE(keys.contains(std::string_view("vertex")));
		EXPECT_EQ(keys.erase("vertex"), 1u);
	}

	TEST(FlatHash, StatefulHashersFollowCopyMoveAndSwap)
	{
		azo::flat_hash_map<int, int, salted_hash> left(8, salted_hash{ 17 });
		azo::flat_hash_map<int, int, salted_hash> right(8, salted_hash{ 91 });
		left.emplace(3, 30);
		right.emplace(5, 50);
		swap(left, right);
		EXPECT_EQ(left.at(5), 50);
		EXPECT_EQ(right.at(3), 30);
		EXPECT_EQ(left.hash_function().salt, 91u);
		auto copied = left;
		right		= copied;
		EXPECT_EQ(right.at(5), 50);
		// NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move): The move constructor clears the source so both stay usable.
		auto moved = std::move(copied);
		copied.emplace(7, 70);
		EXPECT_EQ(copied.at(7), 70);

		right = std::move(moved);
		EXPECT_EQ(right.at(5), 50);
		EXPECT_TRUE(moved.empty());

		moved.emplace(11, 110);
		EXPECT_EQ(moved.at(11), 110);
		// NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
	}

	TEST(FlatHash, HashAndEqualityExceptionsDoNotInsert)
	{
		bool failHash = false;
		azo::flat_hash_map<int, int, throwing_hash> numbers(8, throwing_hash{ &failHash });
		numbers.emplace(1, 2);
		failHash = true;
		EXPECT_THROW(numbers.emplace(2, 3), std::runtime_error);
		numbers.reserve(256);
		failHash = false;
		EXPECT_EQ(numbers.size(), 1u);
		EXPECT_EQ(numbers.at(1), 2);
		bool failEqual = false;
		azo::flat_hash_set<int, collision_hash, throwing_equal> keys(8, collision_hash{}, throwing_equal{ &failEqual });
		keys.insert(7);
		failEqual = true;
		EXPECT_THROW(keys.insert(9), std::runtime_error);
		failEqual = false;
		EXPECT_EQ(keys.size(), 1u);
		EXPECT_TRUE(keys.contains(7));
	}

	TEST(FlatHash, ThrowingEntryCopiesRollBackRehash)
	{
		hash_lifetime::s_CopiesLeft = -1;
		{
			azo::flat_hash_map<int, hash_lifetime> numbers;
			for (int key = 0; key < 6; ++key)
			{
				numbers.try_emplace(key, key * 3);
			}

			EXPECT_EQ(hash_lifetime::s_Live, 6);
			hash_lifetime::s_CopiesLeft = 2;
			EXPECT_THROW(numbers.reserve(128), std::runtime_error);
			EXPECT_EQ(numbers.size(), 6u);
			EXPECT_EQ(hash_lifetime::s_Live, 6);
			for (int key = 0; key < 6; ++key)
			{
				EXPECT_EQ(numbers.at(key).value, key * 3);
			}

			hash_lifetime::s_CopiesLeft = 0;
			EXPECT_THROW(numbers.try_emplace(8, 24), std::runtime_error);
			EXPECT_EQ(numbers.size(), 6u);
			EXPECT_FALSE(numbers.contains(8));
			EXPECT_EQ(hash_lifetime::s_Live, 6);
		}

		hash_lifetime::s_CopiesLeft = -1;
		EXPECT_EQ(hash_lifetime::s_Live, 0);
	}

	struct alignas(128) AlignedHashValue
	{
		int value;
	};

	TEST(FlatHash, OverAlignedValuesSurviveRehashAndCopy)
	{
		azo::flat_hash_map<int, AlignedHashValue> entries;
		for (int key = 0; key < 100; ++key)
		{
			entries.try_emplace(key, key * 3);
		}

		entries.reserve(1000);
		const auto copied = entries;
		for (const auto & [key, mapped] : copied)
		{
			EXPECT_EQ(mapped.value, key * 3);
			EXPECT_EQ(std::bit_cast<std::uintptr_t>(&mapped) % alignof(AlignedHashValue), 0u);
		}

		EXPECT_EQ(copied.size(), 100u);
	}

	TEST(FlatHash, ReserveOverflowEmptyRehashAndSetCopy)
	{
		azo::flat_hash_set<int> keys{ 1, 2, 3 };
		const auto copied = keys;
		EXPECT_EQ(keys, copied);
		EXPECT_DEATH(keys.reserve(std::numeric_limits<std::size_t>::max()), "flat_hash table capacity exceeded");
		EXPECT_DEATH(keys.rehash(std::numeric_limits<std::size_t>::max()), "flat_hash table bucket count exceeded");
		EXPECT_EQ(keys, copied);
		keys.clear();
		keys.rehash(0);
		EXPECT_EQ(keys.bucket_count(), 0u);
		EXPECT_EQ(keys.begin(), keys.end());

		keys.insert(19);
		EXPECT_TRUE(keys.contains(19));
	}

	TEST(FlatHash, HashesThatShareLowBitsDoNotCluster)
	{
		static constexpr std::uint64_t count = 4096;
		const auto expectSpread				 = [](std::string_view pattern, auto keyOf)
		{
			azo::flat_hash_set<std::uint64_t, identity_hash> keys;
			keys.reserve(count * 2);
			for (std::uint64_t i = 0; i < count; ++i)
			{
				keys.insert(keyOf(i));
			}

			ASSERT_EQ(keys.size(), count) << pattern;
			EXPECT_LT(longest_occupied_run(keys), count / 64) << pattern;
		};

		expectSpread("index in the high half",
			[](std::uint64_t i)
			{
				return (i << 32) | 1;
			});
		expectSpread("pairs a power of two apart",
			[](std::uint64_t i)
			{
				return ((i / 2) * 8192) + (i % 2);
			});
		expectSpread("highest bits only",
			[](std::uint64_t i)
			{
				return i << 52;
			});
	}

	TEST(FlatHash, RandomizedMapAndSetMatchStandardContainers)
	{
		azo::flat_hash_map<int, int, collision_hash> numbers;
		azo::flat_hash_set<int, collision_hash> keys;
		std::unordered_map<int, int> referenceNumbers;
		std::unordered_set<int> referenceKeys;
		// NOLINTNEXTLINE(bugprone-random-generator-seed): A fixed seed replays a mismatch exactly.
		std::mt19937 random(9827);
		for (int step = 0; step < 6000; ++step)
		{
			const int key		 = static_cast<int>(random() % 256);
			const int value		 = static_cast<int>(random() % 10000);
			const auto operation = random() % 5;
			switch (operation)
			{
			case 0:
				EXPECT_EQ(numbers.try_emplace(key, value).second, referenceNumbers.try_emplace(key, value).second);
				EXPECT_EQ(keys.insert(key).second, referenceKeys.insert(key).second);
				break;
			case 1:
				numbers.insert_or_assign(key, value);
				referenceNumbers.insert_or_assign(key, value);
				break;
			case 2:
				EXPECT_EQ(numbers.erase(key), referenceNumbers.erase(key));
				EXPECT_EQ(keys.erase(key), referenceKeys.erase(key));
				break;
			case 3:
				EXPECT_EQ(numbers.contains(key), referenceNumbers.contains(key));
				EXPECT_EQ(keys.contains(key), referenceKeys.contains(key));
				break;
			case 4:
				numbers.rehash(numbers.bucket_count());
				keys.rehash(keys.bucket_count());
				break;
			default: FAIL() << "unreachable operation " << operation;
			}

			ASSERT_EQ(numbers.size(), referenceNumbers.size());
			ASSERT_EQ(keys.size(), referenceKeys.size());
			for (const auto & entry : numbers)
			{
				ASSERT_EQ(entry.second, referenceNumbers.at(entry.first));
			}

			for (int stored : keys)
			{
				ASSERT_TRUE(referenceKeys.contains(stored));
			}
		}
	}

	TEST(FlatHash, SmallTablesUnderChurnMatchStandardContainers)
	{
		static constexpr int keyRange = 48;

		azo::flat_hash_map<int, int> numbers;
		std::unordered_map<int, int> referenceNumbers;
		std::mt19937 random(4411);
		for (int step = 0; step < 20000; ++step)
		{
			const int key		 = static_cast<int>(random() % keyRange);
			const auto operation = random() % 8;
			if (operation < 4)
			{
				ASSERT_EQ(numbers.try_emplace(key, step).second, referenceNumbers.try_emplace(key, step).second);
			}
			else if (operation < 7)
			{
				ASSERT_EQ(numbers.erase(key), referenceNumbers.erase(key));
			}
			else if (random() % 32 == 0)
			{
				numbers.clear();
				referenceNumbers.clear();
			}

			ASSERT_EQ(numbers.size(), referenceNumbers.size());
			ASSERT_LE(numbers.bucket_count(), 128u);
			for (int probe = 0; probe < keyRange; ++probe)
			{
				const auto found	= numbers.find(probe);
				const auto expected = referenceNumbers.find(probe);
				ASSERT_EQ(found == numbers.end(), expected == referenceNumbers.end()) << "step " << step << " key " << probe;
				if (found != numbers.end())
				{
					ASSERT_EQ(found->second, expected->second);
				}
			}

			std::ptrdiff_t visited = 0;
			for (const auto & [stored, value] : numbers)
			{
				ASSERT_EQ(referenceNumbers.at(stored), value);
				++visited;
			}

			ASSERT_EQ(visited, static_cast<std::ptrdiff_t>(referenceNumbers.size()));
		}
	}

} // namespace
