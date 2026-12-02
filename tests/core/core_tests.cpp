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

#include "azoth/base/attr/flag_enum.hpp"
#include "azoth/core/stl/enum_flags.hpp"
#include "azoth/core/stl/hash.hpp"
#include "azoth/core/subsystem/subsystem.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <type_traits>

using namespace azo;

namespace
{
	enum class AZO_ATTR_FLAG_ENUM test_flags : std::uint8_t
	{
		eNone = 0,
		eA	  = 1u << 0u,
		eB	  = 1u << 1u,
		eC	  = 1u << 2u,
	};
	AZO_ENABLE_ENUM_BITWISE(test_flags)

	class NamedSubsystem final : public subsystem
	{
	public:
		explicit NamedSubsystem(bool & destroyed) : m_destroyed(destroyed) {}

		~NamedSubsystem() override
		{
			m_destroyed = true;
		}

		[[nodiscard]] const char * name() const override
		{
			return "core test";
		}

	private:
		bool & m_destroyed;
	};
} // namespace

TEST(EnumFlags, BitwiseOperators)
{
	const test_flags ab = test_flags::eA | test_flags::eB;

	EXPECT_TRUE(has_all(ab, test_flags::eA));
	EXPECT_TRUE(has_all(ab, test_flags::eB));
	EXPECT_EQ(ab & test_flags::eA, test_flags::eA);
	EXPECT_EQ(ab & test_flags::eC, test_flags::eNone);
	EXPECT_EQ(ab ^ test_flags::eA, test_flags::eB);
	EXPECT_EQ(~test_flags::eA & test_flags::eA, test_flags::eNone);
}

TEST(EnumFlags, CompoundAssignment)
{
	test_flags flags = test_flags::eA;
	flags |= test_flags::eB;
	EXPECT_TRUE(has_all(flags, test_flags::eA | test_flags::eB));

	flags &= test_flags::eB;
	EXPECT_EQ(flags, test_flags::eB);

	flags ^= test_flags::eB;
	EXPECT_EQ(flags, test_flags::eNone);
}

TEST(EnumFlags, HasAnyAndHasAllEdges)
{
	const test_flags ab = test_flags::eA | test_flags::eB;

	EXPECT_TRUE(has_any(ab, test_flags::eA));
	EXPECT_FALSE(has_any(test_flags::eA, test_flags::eC));

	// has_any against no bits is always false. has_all against no bits is vacuously true.
	EXPECT_FALSE(has_any(ab, test_flags::eNone));
	EXPECT_TRUE(has_all(ab, test_flags::eNone));

	// A value does not contain a superset it only partly overlaps.
	EXPECT_FALSE(has_all(test_flags::eA, ab));
}

TEST(EnumFlags, BitConversionRoundTrips)
{
	const test_flags value = test_flags::eA | test_flags::eC;
	EXPECT_EQ(ToUnderlying(value), 0b101u);
	EXPECT_EQ(from_bits<test_flags>(to_bits(value)), value);
}

TEST(Hash, Fnv1aVectors)
{
	static_assert(hash::fnv1a64_hash("hello") == 0xa430d84680aabd0bULL);
	static_assert(hash::fnv1a32_hash("hello") == 0x4f9f2cabu);
	EXPECT_EQ(hash::fnv1a64_hash(""), 0xcbf29ce484222325ULL);
	EXPECT_EQ(hash::fnv1a32_hash(""), 0x811c9dc5u);

	const std::string_view text = "hello";
	EXPECT_EQ(hash::fnv1a64_hash(std::as_bytes(std::span(text))), 0xa430d84680aabd0bULL);
}

TEST(Subsystem, PolymorphicDestruction)
{
	static_assert(!std::is_copy_constructible_v<subsystem>);
	static_assert(!std::is_move_constructible_v<subsystem>);
	bool destroyed = false;
	{
		const std::unique_ptr<azo::subsystem> subsystem = std::make_unique<NamedSubsystem>(destroyed);
		EXPECT_STREQ(subsystem->name(), "core test");
		EXPECT_FALSE(destroyed);
	}

	EXPECT_TRUE(destroyed);
}
