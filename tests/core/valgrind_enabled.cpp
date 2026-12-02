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
#include "azoth/core/debug/valgrind.hpp"

#include <iterator>

namespace
{
	struct fiber_stack
	{
		AZO_VALGRIND_ID

		fiber_stack()								 = default;
		fiber_stack(const fiber_stack &)			 = delete;
		fiber_stack & operator=(const fiber_stack &) = delete;
		fiber_stack(fiber_stack &&)					 = delete;
		fiber_stack & operator=(fiber_stack &&)		 = delete;

		void register_stack(void * start, void * end)
		{
			AZO_VALGRIND_REGISTER(start, end);
			AZO_VALGRIND_HG_DISABLE_CHECKING(start, 1);
		}

		void swap(fiber_stack & other) AZO_NOEXCEPT
		{
			AZO_VALGRIND_SWAP(*this, other);
		}

		~fiber_stack()
		{
			AZO_VALGRIND_DEREGISTER();
		}
	};

	[[maybe_unused]] void exercise_fiber_stack()
	{
		char memory[64]{};
		fiber_stack first;
		fiber_stack second;
		first.register_stack(std::begin(memory), std::end(memory));
		first.swap(second);
	}
} // namespace
