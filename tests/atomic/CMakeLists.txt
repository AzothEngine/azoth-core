# Copyright (c) 2026 Ian Pike.
# SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
#
# Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
# not use this file except in compliance with the License. You may obtain a copy
# of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
# file at the root of the repository or package that contains this file.
#
# Unless a Commercial License covers it, copying, modifying, distributing,
# deploying, installing, or running this file, or Training an AI System on it,
# with notice of the License accepts the License as its Section 8 provides. The
# License allows noncommercial use only, requires everything built from this
# file, including trained models and their weights, to be shared under the
# License with its source, and forbids Military Use and License Washing. Text
# and data mining of this file is reserved under Section 11.5 of the License.
#
# This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
# for the terms governing it.
#
# Commercial licensing: ianpike98cs@gmail.com.

enable_language(C)
enable_language(CXX)
find_package(Threads REQUIRED)

function(azoth_atomic_build_includes target out_includes)
    set(_prefix "$<BUILD_INTERFACE:")
    string(LENGTH "${_prefix}" _prefix_length)
    get_target_property(_entries ${target} INTERFACE_INCLUDE_DIRECTORIES)
    set(_includes "")
    foreach(_entry IN LISTS _entries)
        string(FIND "${_entry}" "${_prefix}" _build)
        string(FIND "${_entry}" "$<" _expression)
        if(_build EQUAL 0)
            string(LENGTH "${_entry}" _length)
            math(EXPR _length "${_length} - ${_prefix_length} - 1")
            string(SUBSTRING "${_entry}" ${_prefix_length} ${_length} _entry)
            list(APPEND _includes "${_entry}")
        elseif(NOT _expression EQUAL 0)
            list(APPEND _includes "${_entry}")
        endif()
    endforeach()
    set(${out_includes} ${_includes} PARENT_SCOPE)
endfunction()

azoth_atomic_build_includes(azoth::base _atomic_base_includes)
set(AZOTH_ATOMIC_REQUIRED_INCLUDES "${AZOTH_LIBRARY_SOURCE_ROOT}/lib/include" ${_atomic_base_includes})
include(CheckCSourceCompiles)
include(CheckCXXSourceCompiles)
set(_atomic_saved_try_compile_type "${CMAKE_TRY_COMPILE_TARGET_TYPE}")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_REQUIRED_INCLUDES ${AZOTH_ATOMIC_REQUIRED_INCLUDES})
set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 23)
unset(AZOTH_ATOMIC_TEST_TYPED_STORAGE_VALID CACHE)
unset(AZOTH_ATOMIC_TEST_MISMATCHED_STORAGE_VALID CACHE)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/integer.h>\nint main() { azo_atomic_t(uint32_t) storage{0}; return internal_azoth_atomic_load_uint(&storage); }" AZOTH_ATOMIC_TEST_TYPED_STORAGE_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/integer.h>\nint main() { azo_atomic_t(uint32_t) storage{0}; return internal_azoth_atomic_load_ullong(&storage); }" AZOTH_ATOMIC_TEST_MISMATCHED_STORAGE_VALID)
foreach(_check GENERIC_VALID GENERIC_RAW_VALID GENERIC_BOOL_BITWISE_VALID GENERIC_POINTER_BITWISE_VALID GENERIC_CONST_VALID GENERIC_VOLATILE_VALID
        GENERIC_CXX_VALID GENERIC_CXX_RAW_VALID GENERIC_CXX_BOOL_BITWISE_VALID GENERIC_CXX_POINTER_BITWISE_VALID GENERIC_CXX_CONST_VALID
        GENERIC_CXX_VOLATILE_VALID LIFETIME_VALID LIFETIME_RAW_INIT_VALID LIFETIME_RAW_DESTROY_VALID SELECTION_QUALIFIED_VALID
        SELECTION_UNSUPPORTED_VALID SELECTION_TYPED_POINTER_VALID SELECTION_CXX_TEMPLATE_VALID SELECTION_CXX_UNSUPPORTED_VALID
        SELECTION_CXX_TYPED_POINTER_VALID)
    unset(AZOTH_ATOMIC_TEST_${_check} CACHE)
endforeach()
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { azo_atomic_t(int32_t) storage; AZOTH_ATOMIC_INIT(&storage, 0); int32_t before = AZOTH_ATOMIC_FETCH_AND(&storage, 1); AZOTH_ATOMIC_DESTROY(&storage); return before; }" AZOTH_ATOMIC_TEST_GENERIC_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { uint32_t raw = 0; return (int)AZOTH_ATOMIC_LOAD(&raw); }" AZOTH_ATOMIC_TEST_GENERIC_RAW_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { azo_atomic_t(bool) storage = {0}; AZOTH_ATOMIC_OR(&storage, 1); return 0; }" AZOTH_ATOMIC_TEST_GENERIC_BOOL_BITWISE_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { azo_atomic_t(void *) storage = {0}; return (int)AZOTH_ATOMIC_FETCH_XOR(&storage, 1); }" AZOTH_ATOMIC_TEST_GENERIC_POINTER_BITWISE_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { const azo_atomic_t(uint32_t) storage = {0}; return (int)AZOTH_ATOMIC_LOAD(&storage); }" AZOTH_ATOMIC_TEST_GENERIC_CONST_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { volatile azo_atomic_t(uint32_t) storage = {0}; return (int)AZOTH_ATOMIC_LOAD(&storage); }" AZOTH_ATOMIC_TEST_GENERIC_VOLATILE_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\n#include <azoth/core/atomic/cc/integer.h>\n#include <azoth/core/atomic/cc/bool.h>\n#include <azoth/core/atomic/cc/pointer.h>\nint main() { azo_atomic_t(int32_t) storage; internal_azoth_atomic_init_int(&storage, 0); int32_t before = internal_azoth_atomic_fetch_and_int(&storage, 1); internal_azoth_atomic_destroy_int(&storage); return before; }" AZOTH_ATOMIC_TEST_GENERIC_CXX_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\n#include <azoth/core/atomic/cc/integer.h>\n#include <azoth/core/atomic/cc/bool.h>\n#include <azoth/core/atomic/cc/pointer.h>\nint main() { uint32_t raw = 0; return static_cast<int>(internal_azoth_atomic_load_uint(&raw)); }" AZOTH_ATOMIC_TEST_GENERIC_CXX_RAW_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\n#include <azoth/core/atomic/cc/integer.h>\n#include <azoth/core/atomic/cc/bool.h>\n#include <azoth/core/atomic/cc/pointer.h>\nint main() { azo_atomic_t(bool) storage = {}; internal_azoth_atomic_or_bool(&storage, true); return 0; }" AZOTH_ATOMIC_TEST_GENERIC_CXX_BOOL_BITWISE_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\n#include <azoth/core/atomic/cc/integer.h>\n#include <azoth/core/atomic/cc/bool.h>\n#include <azoth/core/atomic/cc/pointer.h>\nint main() { azo_atomic_t(void *) storage = {}; return internal_azoth_atomic_fetch_xor_ptr(&storage, 1) != nullptr; }" AZOTH_ATOMIC_TEST_GENERIC_CXX_POINTER_BITWISE_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\n#include <azoth/core/atomic/cc/integer.h>\n#include <azoth/core/atomic/cc/bool.h>\n#include <azoth/core/atomic/cc/pointer.h>\nint main() { const azo_atomic_t(uint32_t) storage = {}; return static_cast<int>(internal_azoth_atomic_load_uint(&storage)); }" AZOTH_ATOMIC_TEST_GENERIC_CXX_CONST_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\n#include <azoth/core/atomic/cc/integer.h>\n#include <azoth/core/atomic/cc/bool.h>\n#include <azoth/core/atomic/cc/pointer.h>\nint main() { volatile azo_atomic_t(uint32_t) storage = {}; return static_cast<int>(internal_azoth_atomic_load_uint(&storage)); }" AZOTH_ATOMIC_TEST_GENERIC_CXX_VOLATILE_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { azo_atomic_t(bool) boolean; azo_atomic_t(void *) pointer; AZOTH_ATOMIC_INIT(&boolean, 1); AZOTH_ATOMIC_DESTROY(&boolean); AZOTH_ATOMIC_INIT(&pointer, 0); AZOTH_ATOMIC_DESTROY(&pointer); return 0; }" AZOTH_ATOMIC_TEST_LIFETIME_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { uint32_t raw; AZOTH_ATOMIC_INIT(&raw, 0); return 0; }" AZOTH_ATOMIC_TEST_LIFETIME_RAW_INIT_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { uint32_t raw; AZOTH_ATOMIC_DESTROY(&raw); return 0; }" AZOTH_ATOMIC_TEST_LIFETIME_RAW_DESTROY_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { azo_atomic_t(const uint32_t) storage = {0}; AZOTH_ATOMIC_INIT(&storage, 0); AZOTH_ATOMIC_DESTROY(&storage); return 0; }" AZOTH_ATOMIC_TEST_SELECTION_QUALIFIED_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { azo_atomic_t(double) storage = {0}; return 0; }" AZOTH_ATOMIC_TEST_SELECTION_UNSUPPORTED_VALID)
check_c_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main(void) { azo_atomic_t(int *) storage = {0}; return 0; }" AZOTH_ATOMIC_TEST_SELECTION_TYPED_POINTER_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\ntemplate <typename T> struct Holder { azo_atomic_t(T) storage{}; };\nint main() { Holder<const uint32_t> holder; return static_cast<int>(internal_azoth_atomic_load_uint(&holder.storage)); }" AZOTH_ATOMIC_TEST_SELECTION_CXX_TEMPLATE_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main() { azo_atomic_t(double) storage{}; return 0; }" AZOTH_ATOMIC_TEST_SELECTION_CXX_UNSUPPORTED_VALID)
check_cxx_source_compiles("#include <azoth/core/atomic/cc/atomic.h>\nint main() { azo_atomic_t(int *) storage{}; return 0; }" AZOTH_ATOMIC_TEST_SELECTION_CXX_TYPED_POINTER_VALID)
set(CMAKE_TRY_COMPILE_TARGET_TYPE "${_atomic_saved_try_compile_type}")
unset(CMAKE_REQUIRED_INCLUDES)
unset(CMAKE_C_STANDARD)
unset(CMAKE_REQUIRED_DEFINITIONS)

if(NOT AZOTH_ATOMIC_TEST_TYPED_STORAGE_VALID OR AZOTH_ATOMIC_TEST_MISMATCHED_STORAGE_VALID)
    message(FATAL_ERROR "Atomic storage widths: valid rejected or mismatch accepted")
endif()

if(NOT AZOTH_ATOMIC_TEST_GENERIC_VALID OR AZOTH_ATOMIC_TEST_GENERIC_RAW_VALID OR AZOTH_ATOMIC_TEST_GENERIC_BOOL_BITWISE_VALID
        OR AZOTH_ATOMIC_TEST_GENERIC_POINTER_BITWISE_VALID OR AZOTH_ATOMIC_TEST_GENERIC_CONST_VALID OR AZOTH_ATOMIC_TEST_GENERIC_VOLATILE_VALID)
    message(FATAL_ERROR "Atomic C selection: valid rejected or invalid accepted")
endif()

if(NOT AZOTH_ATOMIC_TEST_GENERIC_CXX_VALID OR AZOTH_ATOMIC_TEST_GENERIC_CXX_RAW_VALID OR AZOTH_ATOMIC_TEST_GENERIC_CXX_BOOL_BITWISE_VALID
        OR AZOTH_ATOMIC_TEST_GENERIC_CXX_POINTER_BITWISE_VALID OR AZOTH_ATOMIC_TEST_GENERIC_CXX_CONST_VALID OR AZOTH_ATOMIC_TEST_GENERIC_CXX_VOLATILE_VALID)
    message(FATAL_ERROR "Atomic C++ calls: valid rejected or invalid accepted")
endif()

if(NOT AZOTH_ATOMIC_TEST_LIFETIME_VALID OR AZOTH_ATOMIC_TEST_LIFETIME_RAW_INIT_VALID OR AZOTH_ATOMIC_TEST_LIFETIME_RAW_DESTROY_VALID)
    message(FATAL_ERROR "Atomic C lifetime: valid rejected or raw storage accepted")
endif()

if(NOT AZOTH_ATOMIC_TEST_SELECTION_QUALIFIED_VALID OR AZOTH_ATOMIC_TEST_SELECTION_UNSUPPORTED_VALID OR AZOTH_ATOMIC_TEST_SELECTION_TYPED_POINTER_VALID
        OR NOT AZOTH_ATOMIC_TEST_SELECTION_CXX_TEMPLATE_VALID OR AZOTH_ATOMIC_TEST_SELECTION_CXX_UNSUPPORTED_VALID
        OR AZOTH_ATOMIC_TEST_SELECTION_CXX_TYPED_POINTER_VALID)
    message(FATAL_ERROR "Atomic storage selection: supported rejected or unsupported accepted")
endif()

foreach(_header atomic fence order)
    try_compile(_atomic_c11 SOURCE_FROM_CONTENT c11_${_header}.c "#include <azoth/core/atomic/cc/${_header}.h>\nint main(void) { return 0; }\n"
            NO_CACHE CMAKE_FLAGS "-DINCLUDE_DIRECTORIES:STRING=${AZOTH_ATOMIC_REQUIRED_INCLUDES}" C_STANDARD 11 C_EXTENSIONS OFF
            OUTPUT_VARIABLE _atomic_c11_output)
    string(FIND "${_atomic_c11_output}" "require C17 or later" _atomic_c11_guard)
    if(_atomic_c11 OR _atomic_c11_guard EQUAL -1)
        message(FATAL_ERROR "${_header}.h: C11 guard failed:\n${_atomic_c11_output}")
    endif()
endforeach()

include(CheckIPOSupported)
set(_tests "${AZOTH_LIBRARY_SOURCE_ROOT}/tests/atomic")
check_ipo_supported(RESULT _atomic_ipo_supported OUTPUT _atomic_ipo_error LANGUAGES C CXX)

add_library(azoth_atomic_compiler_escape OBJECT ${_tests}/compiler_escape.c)
target_link_libraries(azoth_atomic_compiler_escape PRIVATE azoth::base)
set_target_properties(azoth_atomic_compiler_escape PROPERTIES INTERPROCEDURAL_OPTIMIZATION FALSE)

add_executable(azoth_atomic_backend_test ${_tests}/backend_test.cpp ${_tests}/compiler_boundary.cpp)
target_sources(azoth_atomic_backend_test PRIVATE $<TARGET_OBJECTS:azoth_atomic_compiler_escape>)
target_link_libraries(azoth_atomic_backend_test PRIVATE azoth::core Threads::Threads)
target_compile_features(azoth_atomic_backend_test PRIVATE cxx_std_23)
set_target_properties(azoth_atomic_backend_test PROPERTIES CXX_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(azoth_atomic_backend_test PRIVATE /O2)
else()
    target_compile_options(azoth_atomic_backend_test PRIVATE -O3)
endif()

if(_atomic_ipo_supported)
    set_property(TARGET azoth_atomic_backend_test PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
else()
    message(WARNING "Atomic tests: IPO unavailable: ${_atomic_ipo_error}")
endif()
add_test(NAME azoth_atomic_backend_test COMMAND azoth_atomic_backend_test)
set_tests_properties(azoth_atomic_backend_test PROPERTIES TIMEOUT 60)

add_executable(azoth_atomic_c_header_test ${_tests}/c_header_test.c)
target_link_libraries(azoth_atomic_c_header_test PRIVATE azoth::core)
target_compile_features(azoth_atomic_c_header_test PRIVATE c_std_17)
set_target_properties(azoth_atomic_c_header_test PROPERTIES C_EXTENSIONS OFF)
add_test(NAME azoth_atomic_c_header_test COMMAND azoth_atomic_c_header_test)
set_tests_properties(azoth_atomic_c_header_test PROPERTIES TIMEOUT 10)

foreach(_standard 17 23)
    if(NOT "c_std_${_standard}" IN_LIST CMAKE_C_COMPILE_FEATURES)
        continue()
    endif()

    add_executable(azoth_atomic_c${_standard}_api_test ${_tests}/c_api_test.c)
    target_link_libraries(azoth_atomic_c${_standard}_api_test PRIVATE azoth::core)
    target_compile_features(azoth_atomic_c${_standard}_api_test PRIVATE c_std_${_standard})
    set_target_properties(azoth_atomic_c${_standard}_api_test PROPERTIES C_EXTENSIONS OFF)
    add_test(NAME azoth_atomic_c${_standard}_api_test COMMAND azoth_atomic_c${_standard}_api_test)
    set_tests_properties(azoth_atomic_c${_standard}_api_test PROPERTIES TIMEOUT 10)
endforeach()

add_executable(azoth_atomic_cxx_api_test ${_tests}/c_api_cxx_test.cpp ${_tests}/c_api_linkage.c ${_tests}/c_api_linkage.cpp)
target_link_libraries(azoth_atomic_cxx_api_test PRIVATE azoth::core)
set_target_properties(azoth_atomic_cxx_api_test PROPERTIES CXX_EXTENSIONS OFF C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
add_test(NAME azoth_atomic_cxx_api_test COMMAND azoth_atomic_cxx_api_test)
set_tests_properties(azoth_atomic_cxx_api_test PROPERTIES TIMEOUT 10)

foreach(_cxx_test cxx spin_lock)
    add_executable(azoth_atomic_${_cxx_test}_test ${_tests}/${_cxx_test}_test.cpp)
    target_link_libraries(azoth_atomic_${_cxx_test}_test PRIVATE azoth::core Threads::Threads)
    target_compile_features(azoth_atomic_${_cxx_test}_test PRIVATE cxx_std_23)
    set_target_properties(azoth_atomic_${_cxx_test}_test PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME azoth_atomic_${_cxx_test}_test COMMAND azoth_atomic_${_cxx_test}_test)
    set_tests_properties(azoth_atomic_${_cxx_test}_test PROPERTIES TIMEOUT 60)
endforeach()

add_executable(azoth_atomic_lifetime_test ${_tests}/lifetime_test.cpp ${_tests}/c_api_linkage.c ${_tests}/c_api_linkage.cpp)
target_link_libraries(azoth_atomic_lifetime_test PRIVATE azoth::core Threads::Threads)
set_target_properties(azoth_atomic_lifetime_test PROPERTIES CXX_EXTENSIONS OFF C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
add_test(NAME azoth_atomic_lifetime_test COMMAND azoth_atomic_lifetime_test)
set_tests_properties(azoth_atomic_lifetime_test PROPERTIES TIMEOUT 30)
