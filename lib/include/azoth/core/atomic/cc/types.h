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

#pragma once

#include "azoth/core/atomic/cc/config.h"
#include "azoth/base/cc/std/alignas.h"
#include "azoth/base/cc/std/bool.h"
#include "azoth/base/cc/std/typeof.h"

#ifdef __cplusplus
	#include <cstddef>
	#include <cstdint>
	#include <type_traits>
#else
	#include <stddef.h>
	#include <stdint.h>
#endif

// One row per fundamental integer type. X takes a suffix and a type and the caller's context.
#define INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(X, context)                                                                                                        \
	X(uchar, unsigned char, context)                                                                                                                           \
	X(ushort, unsigned short, context)                                                                                                                         \
	X(uint, unsigned int, context)                                                                                                                             \
	X(ulong, unsigned long, context)                                                                                                                           \
	X(ullong, unsigned long long, context)                                                                                                                     \
	X(schar, signed char, context)                                                                                                                             \
	X(short, short, context)                                                                                                                                   \
	X(int, int, context)                                                                                                                                       \
	X(long, long, context)                                                                                                                                     \
	X(llong, long long, context)

#ifdef __cplusplus
extern "C"
{
#endif

#define INTERNAL_AZOTH_ATOMIC_STORAGE(suffix, type, context)                                                                                                   \
	typedef struct azo_atomic_##suffix                                                                                                                         \
	{                                                                                                                                                          \
		alignas(sizeof(type)) unsigned char opaque[sizeof(type)];                                                                                              \
	} azo_atomic_##suffix;

	INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(INTERNAL_AZOTH_ATOMIC_STORAGE, 0)
	INTERNAL_AZOTH_ATOMIC_STORAGE(bool, bool, 0)
	INTERNAL_AZOTH_ATOMIC_STORAGE(ptr, void *, 0)

#undef INTERNAL_AZOTH_ATOMIC_STORAGE

	typedef struct azo_atomic_flag_t
	{
		alignas(sizeof(uint8_t)) unsigned char opaque[sizeof(uint8_t)];
	} azo_atomic_flag_t;

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
namespace azo::detail_atomic
{
	template <typename T>
	struct atomic_storage;

	#define INTERNAL_AZOTH_ATOMIC_STORAGE_TRAIT(suffix, type, context)                                                                                         \
		template <>                                                                                                                                            \
		struct atomic_storage<type>                                                                                                                            \
		{                                                                                                                                                      \
			using Type = azo_atomic_##suffix;                                                                                                                  \
		};

	INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(INTERNAL_AZOTH_ATOMIC_STORAGE_TRAIT, 0)
	INTERNAL_AZOTH_ATOMIC_STORAGE_TRAIT(bool, bool, 0)
	INTERNAL_AZOTH_ATOMIC_STORAGE_TRAIT(ptr, void *, 0)

	#undef INTERNAL_AZOTH_ATOMIC_STORAGE_TRAIT

	template <typename Enum>
	requires std::is_enum_v<Enum>
	struct atomic_storage<Enum> : atomic_storage<std::underlying_type_t<Enum>>
	{
	};

	template <typename T>
	using atomic_storage_t = atomic_storage<std::remove_cv_t<T>>::Type;
} // namespace azo::detail_atomic

	#define azo_atomic_t(type) azo::detail_atomic::atomic_storage_t<type>
#else
	#define INTERNAL_AZOTH_ATOMIC_STORAGE_CASE(suffix, type, context) , type : (azo_atomic_##suffix){ 0 }

	// The compound literal drops qualifiers. An enum selects through its compatible type.
	#define azo_atomic_t(type)                                                                                                                                 \
		typeof(_Generic((type){ 0 } INTERNAL_AZOTH_ATOMIC_INTEGER_TYPES(INTERNAL_AZOTH_ATOMIC_STORAGE_CASE, 0),                                                \
				bool: (azo_atomic_bool){ 0 },                                                                                                                  \
				void *: (azo_atomic_ptr){ 0 }))
#endif
