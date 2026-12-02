// Copyright (c) 2026 Ian Pike.
// SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
//
// Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
// not use this file except in compliance with the License. You may obtain a copy
// of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
// file at the root of the repository or package that contains this file.
//
// Unless a Commercial License covers it, copying, modifying, distributing,
// deploying, installing, or running this file, or Training an AI System on it,
// with notice of the License accepts the License as its Section 8 provides. The
// License allows noncommercial use only, requires everything built from this
// file, including trained models and their weights, to be shared under the
// License with its source, and forbids Military Use and License Washing. Text
// and data mining of this file is reserved under Section 11.5 of the License.
//
// This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
// for the terms governing it.
//
// Commercial licensing: ianpike98cs@gmail.com.

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/stl/__detail/string_find.hpp"
#include "azoth/core/stl/memory_resource.hpp"

#include <gtest/gtest.h>

#include <azoth/core/debug/bounds.hpp>
#include <azoth/core/stl/string.hpp>

#include <algorithm>
#include <compare>
#include <cstddef>
#include <functional>
#include <memory>
#include <random>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

using namespace azo::literals;

namespace
{
	static_assert(std::ranges::contiguous_range<azo::string>);
	static_assert(std::ranges::contiguous_range<const azo::string>);
	static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_constructible_v<azo::string>);
	static_assert(AZOTH_CONFIG_DISABLE_NOEXCEPT || std::is_nothrow_move_assignable_v<azo::string>);
	static_assert(!std::is_convertible_v<std::string_view, azo::string>);
	static_assert(std::is_convertible_v<azo::string, std::string_view>);

	static_assert(
		[]
		{
			azo::string text("hello");
			text += " world, long enough to leave the inline buffer";
			text.replace(0, 5, "HELLO");
			text.insert(5, "!");
			text.erase(text.size() - 6);
			const azo::string copy = text;
			return copy.find("world") == 7 && copy.rfind('o') == 27 && copy.starts_with("HELLO!") && copy.ends_with("inline ") &&
				   copy.find_first_of(",!") == 5 && copy.find_last_not_of(' ') == 44 && copy == "HELLO! world, long enough to leave the inline ";
		}());

	static_assert(
		[]
		{
			azo::string text   = "borrowed literal"_str;
			azo::string suffix = text.substr(9);
			azo::at(text, 0)   = 'B';
			return text == "Borrowed literal" && suffix == "literal" && suffix.capacity() == suffix.size();
		}());

	struct allocation_counts
	{
		int allocations	  = 0;
		int deallocations = 0;
		std::size_t live  = 0;
	};

	struct counting_allocator
	{
		allocation_counts * counts = nullptr;

		[[nodiscard]] void * allocate(std::size_t size, std::size_t alignment) const AZO_NOEXCEPT
		{
			++counts->allocations;
			counts->live += size;

			return azo::heap_allocate(size, alignment);
		}

		void deallocate(void * pointer, std::size_t size, std::size_t alignment) const AZO_NOEXCEPT
		{
			++counts->deallocations;
			counts->live -= size;
			azo::heap_deallocate(pointer, size, alignment);
		}

		[[nodiscard]] friend bool operator==(const counting_allocator &, const counting_allocator &) AZO_NOEXCEPT = default;
	};

	using counted_string = azo::basic_string<counting_allocator>;

	constexpr std::string_view LongText = "a string comfortably longer than the twenty three inline bytes";

	TEST(String, DefaultIsEmptyAndInline)
	{
		const azo::string text;
		EXPECT_TRUE(text.empty());
		EXPECT_EQ(text.size(), 0U);
		EXPECT_STREQ(text.c_str(), "");
		EXPECT_EQ(text.capacity(), azo::string::InlineCapacity);
		EXPECT_EQ(sizeof(azo::string), 32U);
	}

	TEST(String, ConstructsInlineAndOnTheHeap)
	{
		const azo::string small("short");
		EXPECT_EQ(small, "short");
		EXPECT_EQ(small.capacity(), azo::string::InlineCapacity);

		const azo::string exact(std::string_view("12345678901234567890123"));
		EXPECT_EQ(exact.size(), 23U);
		EXPECT_EQ(exact.capacity(), azo::string::InlineCapacity);
		EXPECT_EQ(std::span(exact.c_str(), exact.size() + 1).back(), '\0');

		const azo::string large(LongText);
		EXPECT_EQ(large.view(), LongText);
		EXPECT_GT(large.capacity(), azo::string::InlineCapacity);
		EXPECT_EQ(std::span(large.c_str(), large.size() + 1).back(), '\0');

		EXPECT_EQ(azo::string(5, 'x'), "xxxxx");
		EXPECT_EQ(azo::string(40, 'y'), std::string(40, 'y'));
		EXPECT_EQ((azo::string{ 'a', 'b', 'c' }), "abc");
		EXPECT_EQ(azo::string("abcdef", 3), "abc");
	}

	TEST(String, LiteralBorrowsWithoutAllocating)
	{
		static constexpr const char * source = "a literal that is longer than the inline buffer";
		allocation_counts counts;
		{
			counted_string text(azo::detail_stl::StringLiteral, source, std::char_traits<char>::length(source));
			EXPECT_EQ(text.c_str(), source);
			EXPECT_EQ(text.capacity(), text.size());
			const counted_string copy = text; // NOLINT(performance-unnecessary-copy-initialization): the test counts what a copy allocates.
			EXPECT_EQ(copy.data(), source);
			EXPECT_EQ(counts.allocations, 0);
		}

		EXPECT_EQ(counts.deallocations, 0);

		const azo::string literal = "abc"_str;
		EXPECT_EQ(literal.capacity(), 3U);
		EXPECT_EQ(literal, "abc");
	}

	TEST(String, MutatingABorrowedLiteralCopiesFirst)
	{
		static constexpr const char * source = "borrowed";
		azo::string text(azo::detail_stl::StringLiteral, source, 8);
		azo::at(text, 0) = 'B';
		EXPECT_NE(text.data(), source);
		EXPECT_EQ(text, "Borrowed");
		EXPECT_STREQ(source, "borrowed");
		EXPECT_EQ(text.capacity(), azo::string::InlineCapacity);

		azo::string grown = "short"_str;
		grown.push_back('!');
		EXPECT_EQ(grown, "short!");

		azo::string appended = "short"_str;
		appended.append(LongText);
		EXPECT_EQ(appended.view(), std::string("short").append(LongText));

		azo::string heap(azo::detail_stl::StringLiteral, LongText.data(), LongText.size());
		heap.back() = '!';
		EXPECT_NE(heap.data(), LongText.data());
		EXPECT_EQ(heap.back(), '!');
		EXPECT_EQ(LongText.back(), 's');

		azo::string cleared = "something"_str;
		cleared.clear();
		EXPECT_TRUE(cleared.empty());
		EXPECT_EQ(cleared.capacity(), azo::string::InlineCapacity);

		azo::string popped = "abc"_str;
		popped.pop_back();
		EXPECT_EQ(popped, "ab");

		azo::string erased = "abcdef"_str;
		erased.erase(1, 2);
		EXPECT_EQ(erased, "adef");

		azo::string resized = "abcdef"_str;
		resized.resize(2);
		EXPECT_EQ(resized, "ab");
	}

	TEST(String, AppendingABorrowedLiteralToItselfReadsTheLiteral)
	{
		azo::string text = "abc"_str;
		text.append(text.view());
		EXPECT_EQ(text, "abcabc");

		azo::string longLiteral(azo::detail_stl::StringLiteral, LongText.data(), LongText.size());
		longLiteral.append(longLiteral.view());
		EXPECT_EQ(longLiteral.view(), std::string(LongText) + std::string(LongText));
	}

	TEST(String, SuffixOfABorrowedLiteralStaysBorrowed)
	{
		static constexpr const char * source = "prefix/suffix";
		const azo::string text(azo::detail_stl::StringLiteral, source, 13);
		const azo::string suffix = text.substr(7);
		EXPECT_EQ(suffix.data(), std::string_view(source).substr(7).data());
		EXPECT_EQ(suffix, "suffix");

		const azo::string middle = text.substr(2, 3);
		EXPECT_NE(middle.data(), std::string_view(source).substr(2).data());
		EXPECT_EQ(middle, "efi");
		EXPECT_EQ(std::span(middle.c_str(), middle.size() + 1).back(), '\0');
	}

	TEST(String, AssigningALiteralReleasesTheHeapBuffer)
	{
		allocation_counts counts;
		counted_string text(LongText, counting_allocator{ &counts });
		EXPECT_EQ(counts.allocations, 1);
		text = counted_string(LongText.substr(0, 3), counting_allocator{ &counts });
		EXPECT_EQ(counts.deallocations, 1);
		EXPECT_EQ(text, "a s");
		EXPECT_EQ(counts.live, 0U);

		azo::string heap(LongText);
		heap = "literal"_str;
		EXPECT_EQ(heap.capacity(), heap.size());
		EXPECT_EQ(heap, "literal");
	}

	TEST(String, GrowsGeometricallyAndReleasesEverything)
	{
		allocation_counts counts;
		{
			counted_string text{ counting_allocator{ &counts } };
			std::string reference;
			for (int index = 0; index < 5000; ++index)
			{
				const char value = static_cast<char>('a' + (index % 26));
				text.push_back(value);
				reference.push_back(value);
			}

			EXPECT_EQ(text.view(), reference);
			EXPECT_LE(counts.allocations, 10);
		}

		EXPECT_EQ(counts.allocations, counts.deallocations);
		EXPECT_EQ(counts.live, 0U);
	}

	TEST(String, CopyMoveAndSwapEveryMode)
	{
		const azo::string small("small");
		const azo::string large(LongText);
		const azo::string borrowed = "borrowed"_str;

		for (const azo::string * source : { &small, &large, &borrowed })
		{
			azo::string copy(*source);
			EXPECT_EQ(copy, *source);

			azo::string moved(std::move(copy));
			EXPECT_EQ(moved, *source);
			EXPECT_TRUE(copy.empty()); // NOLINT(bugprone-use-after-move)
			// NOLINTNEXTLINE(clang-analyzer-cplusplus.Move): A moved-from String is empty by contract.
			EXPECT_STREQ(copy.c_str(), "");

			azo::string assigned("to be replaced by something long enough to be on the heap");
			assigned = *source;
			EXPECT_EQ(assigned, *source);

			azo::string moveAssigned(LongText);
			moveAssigned = std::move(assigned);
			EXPECT_EQ(moveAssigned, *source);

			for (const azo::string * other : { &small, &large, &borrowed })
			{
				azo::string left(*source);
				azo::string right(*other);
				swap(left, right);
				EXPECT_EQ(left, *other);
				EXPECT_EQ(right, *source);
			}
		}

		azo::string self(LongText);
		self = self;
		EXPECT_EQ(self.view(), LongText);
	}

	TEST(String, SelfAppendAcrossReallocation)
	{
		azo::string text("0123456789");
		text.append(text.view());
		EXPECT_EQ(text, "01234567890123456789");
		text.append(text.view());
		EXPECT_EQ(text, "0123456789012345678901234567890123456789");
		text.append(text.view().substr(35));
		EXPECT_EQ(text.view().substr(40), "56789");

		azo::string full(LongText);
		full.shrink_to_fit();
		full.append(full.view());
		EXPECT_EQ(full.view(), std::string(LongText) + std::string(LongText));
	}

	TEST(String, ShrinkToFitReturnsToInline)
	{
		azo::string text(LongText);
		text.resize(4);
		text.shrink_to_fit();
		EXPECT_EQ(text.capacity(), azo::string::InlineCapacity);
		EXPECT_EQ(text, "a st");

		azo::string reserved;
		reserved.reserve(1000);
		EXPECT_GE(reserved.capacity(), 1000U);
		reserved.append("abc");
		reserved.shrink_to_fit();
		EXPECT_EQ(reserved.capacity(), azo::string::InlineCapacity);
		EXPECT_EQ(reserved, "abc");
	}

	TEST(String, ResizeAndOverwrite)
	{
		azo::string text("prefix");
		text.resize_and_overwrite(64,
			[](char * buffer, std::size_t count)
			{
				EXPECT_EQ(std::string_view(buffer, 6), "prefix");
				std::ranges::fill(std::span(buffer, count).subspan(6), 'z');
				return count - 10;
			});
		EXPECT_EQ(text.size(), 54U);
		EXPECT_EQ(text.view().substr(0, 7), "prefixz");
		EXPECT_EQ(std::span(text.c_str(), text.size() + 1).back(), '\0');

		text.resize(60, '+');
		EXPECT_EQ(text.view().substr(54), "++++++");
	}

	TEST(String, ComparisonsAndHashing)
	{
		const azo::string apple("apple");
		const azo::string banana("banana");
		EXPECT_TRUE(apple < banana);
		EXPECT_TRUE(apple == "apple");
		EXPECT_TRUE("apple" == apple);
		EXPECT_TRUE(apple == std::string_view("apple"));
		EXPECT_TRUE(std::string_view("apple") == apple);
		EXPECT_TRUE(apple == std::string("apple")); // NOLINT(performance-string-view-conversions): covers comparison against std::string.
		EXPECT_TRUE(apple != banana);
		EXPECT_TRUE(apple < "b");
		EXPECT_EQ(apple <=> azo::string("apple"), std::strong_ordering::equal);
		EXPECT_LT(apple.compare("apples"), 0);
		EXPECT_EQ(std::hash<azo::string>{}(apple), std::hash<std::string_view>{}("apple"));
		EXPECT_EQ(std::hash<azo::string>{}("apple"_str), std::hash<azo::string>{}(apple));
	}

	TEST(String, Concatenation)
	{
		const azo::string left("left");
		EXPECT_EQ(left + "right", "leftright");
		EXPECT_EQ("right" + left, "rightleft");
		EXPECT_EQ(left + '!', "left!");
		EXPECT_EQ(azo::string("a") + LongText, std::string("a") + std::string(LongText));
		EXPECT_EQ(azo::string(LongText) + left, std::string(LongText) + "left");
	}

	TEST(String, EditsMatchStdStringUnderRandomOperations)
	{
		std::mt19937 random(1234);
		auto pick = [&](std::size_t limit)
		{
			return std::uniform_int_distribution<std::size_t>(0, limit)(random);
		};
		auto fragment = [&]
		{
			std::string text(pick(40), ' ');
			for (char & value : text)
			{
				value = static_cast<char>('a' + pick(25));
			}

			return text;
		};

		for (int round = 0; round < 50; ++round)
		{
			azo::string text;
			std::string reference;
			for (int step = 0; step < 400; ++step)
			{
				switch (pick(8))
				{
				case 0:
				{
					const std::string piece = fragment();
					text.append(piece);
					reference.append(piece);
					break;
				}
				case 1:
				{
					const std::size_t position = pick(reference.size());
					const std::string piece	   = fragment();
					text.insert(position, piece);
					reference.insert(position, piece);
					break;
				}
				case 2:
				{
					const std::size_t position = pick(reference.size());
					const std::size_t count	   = pick(20);
					text.erase(position, count);
					reference.erase(position, count);
					break;
				}
				case 3:
				{
					const std::size_t position = pick(reference.size());
					const std::size_t count	   = pick(20);
					const std::string piece	   = fragment();
					text.replace(position, count, piece);
					reference.replace(position, count, piece);
					break;
				}
				case 4:
				{
					const std::size_t position = pick(reference.size());
					const std::size_t count	   = pick(reference.size() - position);
					const std::string piece	   = reference.substr(position, count);
					text.insert(position, text.view().substr(position, count));
					reference.insert(position, piece);
					break;
				}
				case 5:
				{
					const std::size_t count = pick(80);
					text.resize(count, '#');
					reference.resize(count, '#');
					break;
				}
				case 6:
				{
					text.shrink_to_fit();
					break;
				}
				case 7:
				{
					const std::size_t position = pick(reference.size());
					const azo::string sub	   = text.substr(position);
					text					   = sub;
					reference				   = reference.substr(position);
					break;
				}
				default:
				{
					text.push_back('!');
					reference.push_back('!');
					break;
				}
				}

				ASSERT_EQ(text.view(), reference) << "round " << round << " step " << step;
				ASSERT_EQ(std::span(text.c_str(), text.size() + 1).back(), '\0');
			}
		}
	}

	// An exact-size heap block lets the sanitizers flag any read past the haystack.
	std::unique_ptr<char[]> exact_copy(std::string_view text) // NOLINT(*-avoid-c-arrays)
	{
		auto copy = std::make_unique_for_overwrite<char[]>(text.size()); // NOLINT(*-avoid-c-arrays)
		std::ranges::copy(text, copy.get());

		return copy;
	}

	std::string random_text(std::mt19937 & random, std::size_t length, int alphabet)
	{
		std::string text(length, ' ');
		std::uniform_int_distribution<int> letter(0, alphabet - 1);
		for (char & value : text)
		{
			value = static_cast<char>(alphabet == 256 ? letter(random) : 'a' + letter(random));
		}

		return text;
	}

	TEST(StringFind, KernelsMatchStringView)
	{
		namespace find = azo::detail_stl::string_find;
		std::mt19937 random(99);
		for (const int alphabet : { 2, 4, 256 })
		{
			for (std::size_t length = 0; length <= 160; ++length)
			{
				const std::string haystack = random_text(random, length, alphabet);
				const auto exact		   = exact_copy(haystack);
				const std::string_view view(haystack);

				for (std::size_t needleLength = 0; needleLength <= 20; ++needleLength)
				{
					for (int trial = 0; trial < 3; ++trial)
					{
						std::string needle = random_text(random, needleLength, alphabet);
						if (trial == 0 && needleLength <= length)
						{
							needle = haystack.substr(std::uniform_int_distribution<std::size_t>(0, length - needleLength)(random), needleLength);
						}

						const auto exactNeedle = exact_copy(needle);
						ASSERT_EQ(find::find(exact.get(), length, exactNeedle.get(), needleLength), view.find(needle))
							<< "alphabet " << alphabet << " length " << length << " needle " << needle;
						ASSERT_EQ(find::rfind(exact.get(), length, exactNeedle.get(), needleLength), view.rfind(needle))
							<< "alphabet " << alphabet << " length " << length << " needle " << needle;
					}
				}

				for (int value = 0; value < 256; value += alphabet == 256 ? 1 : 97)
				{
					const char needle = static_cast<char>(alphabet == 256 ? value : 'a' + (value % alphabet));
					ASSERT_EQ(find::find_byte(exact.get(), length, needle), view.find(needle)) << length;
					ASSERT_EQ(find::rfind_byte(exact.get(), length, needle), view.rfind(needle)) << length;
				}

				for (int trial = 0; trial < 4; ++trial)
				{
					const std::string members = random_text(random, static_cast<std::size_t>(trial) * 3, alphabet);
					const find::byte_set set(members);
					ASSERT_EQ(find::find_in_set(exact.get(), length, set, true), view.find_first_of(members));
					ASSERT_EQ(find::find_in_set(exact.get(), length, set, false), view.find_first_not_of(members));
					ASSERT_EQ(find::rfind_in_set(exact.get(), length, set, true), view.find_last_of(members));
					ASSERT_EQ(find::rfind_in_set(exact.get(), length, set, false), view.find_last_not_of(members));
				}
			}
		}
	}

	TEST(StringFind, LongHaystacksAndRepetitiveNeedles)
	{
		std::string haystack(1 << 20, 'a');
		const azo::string text(haystack);
		EXPECT_EQ(text.find("aab"), azo::string::npos);
		EXPECT_EQ(text.find(std::string(300, 'a')), 0U);
		EXPECT_EQ(text.rfind(std::string(300, 'a')), haystack.size() - 300);

		haystack.replace(haystack.size() - 3, 3, "aab");
		const azo::string tail(haystack);
		EXPECT_EQ(tail.find("aab"), haystack.size() - 3);
		EXPECT_EQ(tail.find('b'), haystack.size() - 1);
		EXPECT_EQ(tail.rfind('b'), haystack.size() - 1);
		EXPECT_EQ(tail.find_first_of("bc"), haystack.size() - 1);
		EXPECT_EQ(tail.find_last_not_of("b"), haystack.size() - 2);
		EXPECT_EQ(tail.find_first_not_of('a'), haystack.size() - 1);

		std::string needle(1000, 'a');
		needle.back() = 'b';
		EXPECT_EQ(tail.find(needle), haystack.size() - 1000);
	}

	TEST(StringFind, MemberFunctionsHonorPositions)
	{
		const std::string reference = "the quick brown fox jumps over the lazy dog, the end";
		const azo::string text(reference);
		for (std::size_t position = 0; position <= reference.size() + 2; ++position)
		{
			for (const std::string_view needle : { "the", "o", "", "dog, the end", "zzz", "e" })
			{
				ASSERT_EQ(text.find(needle, position), reference.find(needle, position)) << needle << " " << position;
				ASSERT_EQ(text.rfind(needle, position), reference.rfind(needle, position)) << needle << " " << position;
			}

			ASSERT_EQ(text.find('o', position), reference.find('o', position));
			ASSERT_EQ(text.rfind('o', position), reference.rfind('o', position));
			ASSERT_EQ(text.find_first_of("aeiou", position), reference.find_first_of("aeiou", position));
			ASSERT_EQ(text.find_last_of("aeiou", position), reference.find_last_of("aeiou", position));
			ASSERT_EQ(text.find_first_not_of("the ", position), reference.find_first_not_of("the ", position));
			ASSERT_EQ(text.find_last_not_of("dne ", position), reference.find_last_not_of("dne ", position));
			ASSERT_EQ(text.find_first_not_of('t', position), reference.find_first_not_of('t', position));
			ASSERT_EQ(text.find_last_not_of('d', position), reference.find_last_not_of('d', position));
			ASSERT_EQ(text.find_first_of("", position), reference.find_first_of("", position));
		}

		EXPECT_TRUE(text.contains("lazy"));
		EXPECT_FALSE(text.contains("cat"));
		EXPECT_TRUE(text.contains('q'));
		EXPECT_TRUE(text.starts_with('t'));
		EXPECT_TRUE(text.ends_with('d'));

		const azo::string empty;
		EXPECT_EQ(empty.find(""), 0U);
		EXPECT_EQ(empty.rfind(""), 0U);
		EXPECT_EQ(empty.rfind('a'), azo::string::npos);
		EXPECT_EQ(empty.find_last_of("abc"), azo::string::npos);
	}
} // namespace
