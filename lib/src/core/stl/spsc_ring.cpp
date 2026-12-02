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

#include "azoth/core/stl/spsc_ring.hpp"

#include "azoth/core/debug/assert.hpp"

#include <bit>
#include <cstddef>
#include <limits>

namespace azo
{

	spsc_byte_ring::spsc_byte_ring(std::size_t capacityBytes)
		: m_capacity(roundUpPow2(capacityBytes < 64 ? 64 : capacityBytes)),
		  m_mask(m_capacity - 1),
		  m_buffer(static_cast<std::byte *>(operator new(m_capacity)))
	{
	}

	spsc_byte_ring::~spsc_byte_ring()
	{
		operator delete(m_buffer);
	}

	std::size_t spsc_byte_ring::capacity() const AZO_NOEXCEPT
	{
		return m_capacity;
	}

	std::size_t spsc_byte_ring::roundUpPow2(std::size_t value)
	{
		constexpr auto largestPowerOfTwo = std::bit_floor(std::numeric_limits<std::size_t>::max());
		AZO_ENFORCE(value <= largestPowerOfTwo, "spsc_byte_ring capacity is not representable", value);

		return std::bit_ceil(value);
	}

} // namespace azo
