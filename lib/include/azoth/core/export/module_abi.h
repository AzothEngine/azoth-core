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

#ifndef AZOTH_CORE_EXPORT_MODULE_ABI_H
#define AZOTH_CORE_EXPORT_MODULE_ABI_H

#ifndef __cplusplus
	#include <stddef.h>
	#include <stdint.h>
#else
	#include <cstddef>
	#include <cstdint>
#endif

#define AZOTH_MODULE_ABI_VERSION 1

#ifdef _WIN32
	#define AZOTH_MODULE_EXPORT __declspec(dllexport)
#else
	#define AZOTH_MODULE_EXPORT __attribute__((visibility("default")))
#endif

#ifdef AZOTH_MODULE_NAME
	#if defined(AZOTH_MODULE_PLUGIN) && AZOTH_MODULE_PLUGIN
		#define AZOTH_MODULE_ENTRY azoth_module_entry
	#else
		#define AZOTH_MODULE_ENTRY_JOIN(prefix, name) prefix##name
		#define AZOTH_MODULE_ENTRY_NAME(name)		  AZOTH_MODULE_ENTRY_JOIN(azoth_module_entry_, name)
		#define AZOTH_MODULE_ENTRY					  AZOTH_MODULE_ENTRY_NAME(AZOTH_MODULE_NAME)
	#endif
#endif

#ifdef __cplusplus
extern "C"
{
// NOLINTBEGIN(*-use-using, *-use-enum-class, *-redundant-void-arg): C code.
#endif // __cplusplus

	typedef struct az_world * az_world_handle;
	typedef struct az_registry * az_registry_handle;
	typedef struct az_store * az_store_handle;
	typedef struct az_cvar * az_cvar_handle;

	typedef enum az_side // NOLINT(*-use-enum-class)
	{
		AZ_SIDE_SHARED = 0, //!< A system with this side runs on both client and server.
		AZ_SIDE_SERVER = 1,
		AZ_SIDE_CLIENT = 2,
	} az_side;

	typedef enum az_field_type
	{
		AZ_FIELD_BOOL		   = 0,
		AZ_FIELD_I32		   = 1,
		AZ_FIELD_U32		   = 2,
		AZ_FIELD_I64		   = 3,
		AZ_FIELD_U64		   = 4,
		AZ_FIELD_F32		   = 5,
		AZ_FIELD_F64		   = 6,
		AZ_FIELD_ENTITY_ID	   = 7, //!< Scene saves remap the reference and clear it if the target is omitted.
		AZ_FIELD_PERSISTENT_ID = 8,
	} az_field_type;

	// az_host_api.log treats unknown levels as info.
	typedef enum az_log_level
	{
		AZ_LOG_INFO	   = 0,
		AZ_LOG_WARNING = 1,
		AZ_LOG_ERROR   = 2,
	} az_log_level;

	typedef enum az_access_result
	{
		AZ_ACCESS_OK				= 0,
		AZ_ACCESS_UNKNOWN_TYPE		= 1,
		AZ_ACCESS_BUFFER_TOO_SMALL	= 2, //!< Also returned for a null component buffer.
		AZ_ACCESS_MISSING_COMPONENT = 3,
		AZ_ACCESS_UNDECLARED		= 4, //!< Reads accept a declared read or write. Writes require a declared write.
		AZ_ACCESS_INVALID_VALUE		= 5, //!< A rejected field leaves the entire component unchanged.
	} az_access_result;

	typedef enum az_cvar_type
	{
		AZ_CVAR_BOOL   = 0,
		AZ_CVAR_INT	   = 1,
		AZ_CVAR_FLOAT  = 2,
		AZ_CVAR_STRING = 3,
	} az_cvar_type;

	typedef struct az_field_desc
	{
		const char * name;
		uint64_t nameHash;
		uint32_t type;
		uint32_t offset;
		uint32_t size;
		uint32_t elementCount;
	} az_field_desc;

	typedef struct az_component_desc
	{
		uint32_t structSize;
		const char * name;
		uint64_t nameHash;
		uint32_t size;
		uint32_t align;
		const az_field_desc * fields;
		uint32_t fieldCount;
		az_store_handle (*createStore)(void * ctx, az_world_handle);
		void * createStoreCtx;
	} az_component_desc;

	typedef struct az_system_desc
	{
		uint32_t structSize;
		const char * name;
		uint64_t nameHash;
		void (*run)(void * ctx);
		void * runCtx;
		int32_t phase;
		uint32_t side;

		// The host resolves these component name hashes to store addresses.
		const uint64_t * reads;
		uint32_t readCount;
		const uint64_t * writes;
		uint32_t writeCount;
	} az_system_desc;

	typedef struct az_cvar_desc
	{
		uint32_t structSize;
		const char * name;
		const char * help;
		uint32_t type;
		int64_t defaultInt;
		double defaultFloat;
		const char * defaultString;
	} az_cvar_desc;

	typedef struct az_host_api
	{
		uint32_t abiVersion;
		uint64_t buildId;
		void * (*alloc)(void * ctx, size_t size, size_t align);
		void (*free)(void * ctx, void * ptr);
		void * allocCtx;
		void (*log)(void * ctx, int level, const char * msg);
		az_world_handle world;
		az_registry_handle registry;
		void (*registerComponent)(az_world_handle, const az_component_desc *);
		void (*registerSystem)(az_world_handle, const az_system_desc *);

		// Pass allocCtx to identify the module that owns the cvar.
		az_cvar_handle (*registerCvar)(void * ctx, const az_cvar_desc *);
		void (*unregisterCvar)(void * ctx, az_cvar_handle);

		// Bool and int cvars read through cvarInt.
		int64_t (*cvarInt)(az_cvar_handle);
		double (*cvarFloat)(az_cvar_handle);

		// Copies up to capacity - 1 bytes plus NUL if buffer and capacity are nonzero. Returns the length capped at UINT32_MAX or 0 for a null handle.
		uint32_t (*cvarString)(az_cvar_handle, char * buffer, uint32_t capacity);

		// Access declared components by type hash. Both calls return az_access_result.
		int32_t (*readComponent)(az_registry_handle, uint32_t entity, uint64_t typeHash, void * out, uint32_t size);
		int32_t (*writeComponent)(az_registry_handle, uint32_t entity, uint64_t typeHash, const void * in, uint32_t size);

		// Copies up to capacity entity ids and returns the total number holding this type.
		uint32_t (*componentEntities)(az_registry_handle, uint64_t typeHash, uint32_t * out, uint32_t capacity);
	} az_host_api;

	typedef struct az_module_api
	{
		uint32_t abiVersion;
		uint64_t buildId;
		void (*load)(const az_host_api *);
		void (*unload)(void);
	} az_module_api;

	typedef const az_module_api * (*az_module_entry)(const az_host_api *);

#ifdef AZOTH_MODULE_ENTRY
	AZOTH_MODULE_EXPORT const az_module_api * AZOTH_MODULE_ENTRY(const az_host_api * host);
#endif

#ifdef __cplusplus
	// NOLINTEND(*-use-using, *-use-enum-class, *-redundant-void-arg): C code.
} // extern "C"
#endif

#endif // AZOTH_CORE_EXPORT_MODULE_ABI_H
