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

cmake_minimum_required(VERSION 4.3)
project(AzothCore VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AZOTH_CORE_BUILD_TESTS "Build core tests" ${PROJECT_IS_TOP_LEVEL})
set(AZOTH_PROFILING_TRACY_TARGET "" CACHE STRING "Target providing the Tracy client, empty for none")
option(AZOTH_PROFILING_APPLE_SIGNPOSTS "Emit Instruments signposts on Apple platforms" OFF)
option(AZOTH_CORE_DEV_BUILD "Build a development core: azo::getdevenv reads the environment and paths use the development layout" OFF)

include(cmake/Sources.cmake)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/__harness/InTree.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/__harness/InTree.cmake")
    azoth_package_sources(core)
else()
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/AzothPublicSources.cmake")
    azoth_public_sources(core)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(AzothLibrary)
azoth_library_layout("${CMAKE_CURRENT_SOURCE_DIR}")
include("${AZOTH_LIBRARY_SOURCE_ROOT}/lib/src/core/platform/tsc_clock.cmake")
include("${AZOTH_LIBRARY_SOURCE_ROOT}/lib/src/core/debug/cpptrace.cmake")
include("${AZOTH_LIBRARY_SOURCE_ROOT}/lib/src/core/math/ccmath.cmake")
include("${AZOTH_LIBRARY_SOURCE_ROOT}/lib/src/core/diagnostics/fmt.cmake")

azoth_library_dependency(base AzothBase azoth::base)
if(AZOTH_PROFILING_TRACY_TARGET AND NOT TARGET ${AZOTH_PROFILING_TRACY_TARGET})
    message(FATAL_ERROR "AzothCore: missing target ${AZOTH_PROFILING_TRACY_TARGET}")
endif()

if(NOT TARGET cpptrace::cpptrace)
    if(AZOTH_OSS_DIR AND EXISTS "${AZOTH_OSS_DIR}/cpptrace/CMakeLists.txt" AND NOT FETCHCONTENT_SOURCE_DIR_CPPTRACE)
        set(FETCHCONTENT_SOURCE_DIR_CPPTRACE "${AZOTH_OSS_DIR}/cpptrace")
    endif()
    azoth_library_fetch(cpptrace ${AZOTH_CPPTRACE_REPOSITORY} ${AZOTH_CPPTRACE_TAG})
endif()

if(NOT TARGET cpptrace::cpptrace AND TARGET cpptrace)
    add_library(cpptrace::cpptrace ALIAS cpptrace)
endif()

if(NOT TARGET ccmath::ccmath)
    if(AZOTH_OSS_DIR AND EXISTS "${AZOTH_OSS_DIR}/ccmath/CMakeLists.txt" AND NOT FETCHCONTENT_SOURCE_DIR_CCMATH)
        set(FETCHCONTENT_SOURCE_DIR_CCMATH "${AZOTH_OSS_DIR}/ccmath")
    endif()
    set(CCMATH_INSTALL ${AZOTH_LIBRARIES_INSTALL})
    set(CCMATH_BUILD_TESTS OFF)
    set(CCMATH_BUILD_EXAMPLES OFF)
    set(CCMATH_BUILD_BENCHMARKS OFF)
    azoth_library_fetch(ccmath ${AZOTH_CCMATH_REPOSITORY} ${AZOTH_CCMATH_TAG})
endif()

if(NOT TARGET fmt::fmt)
    if(AZOTH_OSS_DIR AND EXISTS "${AZOTH_OSS_DIR}/fmt/CMakeLists.txt" AND NOT FETCHCONTENT_SOURCE_DIR_FMT)
        set(FETCHCONTENT_SOURCE_DIR_FMT "${AZOTH_OSS_DIR}/fmt")
    endif()
    set(FMT_INSTALL ${AZOTH_LIBRARIES_INSTALL})
    set(FMT_TEST OFF)
    set(FMT_DOC OFF)
    azoth_library_fetch(fmt ${AZOTH_FMT_REPOSITORY} ${AZOTH_FMT_TAG} PATCHES ${AZOTH_FMT_PATCHES})
endif()

list(APPEND AZOTH_CORE_SOURCES ${AZOTH_CORE_PRIVATE_HEADERS})
list(TRANSFORM AZOTH_CORE_SOURCES PREPEND "${AZOTH_LIBRARY_SOURCE_ROOT}/lib/src/")

function(azoth_core_library target linkage)
    add_library(${target} ${linkage} ${ARGN} ${AZOTH_CORE_SOURCES})
    azoth_library_headers(${target} "${AZOTH_LIBRARY_SOURCE_ROOT}" ${AZOTH_CORE_HEADERS})
    set_target_properties(${target} PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_link_libraries(${target} PUBLIC azoth::base ccmath::ccmath fmt::fmt $<COMPILE_ONLY:cpptrace::cpptrace>
            PRIVATE cpptrace::cpptrace)
    if(WIN32)
        target_link_libraries(${target} PUBLIC Synchronization PRIVATE bcrypt)
    endif()

    # The assert macros need __VA_OPT__. clang-cl already preprocesses conformingly and rejects the flag under /WX.
    target_compile_options(${target} PUBLIC $<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor>)
    # Gives MSVC C17 only if no C standard is requested. Reading COMPILE_FEATURES once keeps it transitive.
    target_compile_options(${target} INTERFACE
            "$<$<AND:$<COMPILE_LANG_AND_ID:C,MSVC>,$<STREQUAL:$<TARGET_PROPERTY:C_STANDARD>,>,$<STREQUAL:$<STRING:FIND,$<LIST:JOIN,$<TARGET_PROPERTY:COMPILE_FEATURES>,|>,c_std_>,-1>>:/std:c17>")
    if(AZOTH_PROFILING_TRACY_TARGET)
        target_link_libraries(${target} PUBLIC ${AZOTH_PROFILING_TRACY_TARGET})
        target_compile_definitions(${target} PUBLIC AZOTH_CONFIG_ENABLE_TRACY)
    endif()

    if(AZOTH_PROFILING_APPLE_SIGNPOSTS)
        target_compile_definitions(${target} PUBLIC AZOTH_CONFIG_ENABLE_APPLE_SIGNPOSTS=1)
    endif()

    azoth_configure_tsc_clock(${target} PUBLIC)
    azoth_library_options(${target} AZOTH_CORE)
endfunction()

azoth_library_linkage(_linkage)
azoth_core_library(azoth_core ${_linkage})
add_library(azoth::core ALIAS azoth_core)
if(AZOTH_CORE_DEV_BUILD)
    target_compile_definitions(azoth_core PRIVATE AZOTH_DEV_BUILD=1)
endif()
if(DEFINED AZOTH_MODULE_OUTPUT_DIRECTORY)
    set_target_properties(azoth_core PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${AZOTH_MODULE_OUTPUT_DIRECTORY}" RUNTIME_OUTPUT_DIRECTORY "${AZOTH_MODULE_OUTPUT_DIRECTORY}")
endif()

# Plugins reach the module ABI header alone at the path the engine's azoth::abi publishes.
set(_abi_header "${AZOTH_LIBRARY_SOURCE_ROOT}/lib/include/azoth/core/export/module_abi.h")
set(_abi_tree "${CMAKE_CURRENT_BINARY_DIR}/include/azoth_abi")
add_library(azoth_abi INTERFACE)
add_library(azoth::abi ALIAS azoth_abi)
file(CONFIGURE OUTPUT "${_abi_tree}/azoth/export/module_abi.h"
        CONTENT "#pragma once\n\n#include \"${_abi_header}\" // IWYU pragma: export\n" @ONLY)
target_include_directories(azoth_abi INTERFACE
        "$<BUILD_INTERFACE:${_abi_tree}>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/azoth_abi>")
target_sources(azoth_abi PRIVATE "${_abi_tree}/azoth/export/module_abi.h")
if(AZOTH_LIBRARIES_INSTALL)
    install(FILES "${_abi_header}" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/azoth_abi/azoth/export")
    set_target_properties(azoth_abi PROPERTIES EXPORT_NAME abi)
    install(TARGETS azoth_abi EXPORT AzothCoreTargets)
endif()

set(_tracy_package "")
if(AZOTH_PROFILING_TRACY_TARGET)
    set(_tracy_package Tracy)
endif()

azoth_library_install(azoth_core AzothCore core AzothBase cpptrace ccmath fmt ${_tracy_package})
azoth_library_notices(AzothCore "${AZOTH_LIBRARY_SOURCE_ROOT}" "${CMAKE_CURRENT_SOURCE_DIR}" ${AZOTH_CORE_NOTICES})

if(AZOTH_CORE_BUILD_TESTS)
    enable_testing()
    azoth_library_test_dependency()
    include(GoogleTest)
    set(_tests "${AZOTH_LIBRARY_SOURCE_ROOT}/tests")

    # Static so the tests reach internal symbols and fsync and fcntl calls bind to the recorders in the pool tests.
    azoth_core_library(azoth_core_internal STATIC EXCLUDE_FROM_ALL)
    target_compile_definitions(azoth_core_internal PRIVATE AZOTH_DEV_BUILD=1)

    set_source_files_properties("${_tests}/core/valgrind_enabled.cpp" PROPERTIES
            COMPILE_DEFINITIONS AZOTH_CONFIG_VALGRIND
            INCLUDE_DIRECTORIES "${_tests}/core/stubs")
    add_executable(azoth_core_tests "${_tests}/core/core_tests.cpp" "${_tests}/core/print_tests.cpp"
            "${_tests}/core/sanitizers_tests.cpp" "${_tests}/core/valgrind_enabled.cpp")
    target_link_libraries(azoth_core_tests PRIVATE GTest::gtest_main azoth::core)
    azoth_library_options(azoth_core_tests AZOTH_CORE_TESTS)
    gtest_discover_tests(azoth_core_tests)

    add_executable(azoth_debug_tests "${_tests}/core/assert_tests.cpp" "${_tests}/core/bounds_tests.cpp")
    target_include_directories(azoth_debug_tests PRIVATE "${AZOTH_LIBRARY_SOURCE_ROOT}/lib/src/core")
    target_link_libraries(azoth_debug_tests PRIVATE GTest::gtest_main azoth_core_internal)
    gtest_discover_tests(azoth_debug_tests)

    add_executable(azoth_export_tests "${_tests}/export/module_abi_tests.cpp" "${_tests}/export/abi_c_compile.c")
    set_target_properties(azoth_export_tests PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_link_libraries(azoth_export_tests PRIVATE GTest::gtest_main azoth::core azoth::abi)
    azoth_library_options(azoth_export_tests AZOTH_EXPORT_TESTS)
    gtest_discover_tests(azoth_export_tests)

    add_executable(azoth_memory_tests "${_tests}/core/arena_tests.cpp" "${_tests}/core/tagged_heap_tests.cpp")
    target_link_libraries(azoth_memory_tests PRIVATE GTest::gtest_main azoth::core)
    gtest_discover_tests(azoth_memory_tests)
    add_executable(azoth_memory_pool_tests "${_tests}/core/memory_pool_tests.cpp" "${_tests}/test_support/sync_order_interpose.cpp")
    target_include_directories(azoth_memory_pool_tests PRIVATE "${_tests}")
    target_link_libraries(azoth_memory_pool_tests PRIVATE GTest::gtest_main azoth_core_internal)
    gtest_discover_tests(azoth_memory_pool_tests)

    foreach(_test arguments_tests arguments_capture_tests arguments_guard_tests arguments_unicode_tests)
        add_executable(azoth_platform_${_test} "${_tests}/core/${_test}.cpp")
        target_link_libraries(azoth_platform_${_test} PRIVATE GTest::gtest azoth::core)
        gtest_discover_tests(azoth_platform_${_test})
    endforeach()
    add_executable(azoth_platform_tests "${_tests}/core/platform_tests.cpp" "${_tests}/core/env_tests.cpp")
    target_link_libraries(azoth_platform_tests PRIVATE GTest::gtest_main azoth_core_internal)
    gtest_discover_tests(azoth_platform_tests)
    # The shipped library is dev-off unless AZOTH_CORE_DEV_BUILD is set.
    add_executable(azoth_platform_env_shipped_tests "${_tests}/core/env_tests.cpp")
    target_link_libraries(azoth_platform_env_shipped_tests PRIVATE GTest::gtest_main azoth::core)
    gtest_discover_tests(azoth_platform_env_shipped_tests TEST_PREFIX "shipped.")
    set(_state "${CMAKE_CURRENT_BINARY_DIR}/state")
    set(_temp "${CMAKE_CURRENT_BINARY_DIR}/temp")
    file(MAKE_DIRECTORY "${_temp}")
    add_executable(azoth_platform_state_dir_tests "${_tests}/core/state_dir_tests.cpp")
    target_compile_definitions(azoth_platform_state_dir_tests PRIVATE "AZOTH_TEST_STATE_DIR=\"${_state}\""
            "AZOTH_TEST_TEMP_DIR=\"${_temp}\"" "AZOTH_TEST_SYSTEM_TEMP_DIR=\"\"" "AZOTH_TEST_PRODUCT_NAME=\"\"")
    target_link_libraries(azoth_platform_state_dir_tests PRIVATE GTest::gtest_main azoth::core)
    add_test(NAME TestStateDir COMMAND azoth_platform_state_dir_tests)
    set_tests_properties(TestStateDir PROPERTIES ENVIRONMENT "AZOTH_STATE_DIR=${_state};TMPDIR=${_temp};TMP=${_temp};TEMP=${_temp}")

    add_executable(azoth_profiling_disabled_tests "${_tests}/core/profiling_tests.cpp")
    target_include_directories(azoth_profiling_disabled_tests PRIVATE "${AZOTH_LIBRARY_SOURCE_ROOT}/lib/include" "${_tests}/test_support")
    target_link_libraries(azoth_profiling_disabled_tests PRIVATE GTest::gtest_main azoth::base)
    gtest_discover_tests(azoth_profiling_disabled_tests TEST_PREFIX "disabled.")
    if(APPLE AND NOT AZOTH_PROFILING_TRACY_TARGET AND AZOTH_PROFILING_APPLE_SIGNPOSTS)
        file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/signposts_required.cpp" CONTENT
                "#ifndef AZOTH_CONFIG_ENABLE_APPLE_SIGNPOSTS\n#error AZOTH_PROFILING_APPLE_SIGNPOSTS did not reach azoth::core consumers\n#endif\n")
        add_executable(azoth_profiling_tests "${_tests}/core/profiling_tests.cpp" "${CMAKE_CURRENT_BINARY_DIR}/signposts_required.cpp")
        target_include_directories(azoth_profiling_tests PRIVATE "${_tests}/test_support")
        target_link_libraries(azoth_profiling_tests PRIVATE GTest::gtest_main azoth::core)
        gtest_discover_tests(azoth_profiling_tests TEST_PREFIX "signposts.")
    elseif(APPLE AND NOT AZOTH_PROFILING_TRACY_TARGET)

        # The signpost suite needs the option on and runs in its own build of this package.
        set(_sources "")
        foreach(_dependency googletest cpptrace ccmath fmt)
            FetchContent_GetProperties(${_dependency} SOURCE_DIR _source)
            if(_source)
                string(TOUPPER "${_dependency}" _upper)
                list(APPEND _sources "-DFETCHCONTENT_SOURCE_DIR_${_upper}=${_source}")
            endif()
        endforeach()
        get_target_property(_base_source azoth::base SOURCE_DIR)
        add_test(NAME signposts.option COMMAND "${CMAKE_CTEST_COMMAND}"
                --build-and-test "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/signposts"
                --build-generator "${CMAKE_GENERATOR}"
                --build-options -DAZOTH_PROFILING_APPLE_SIGNPOSTS=ON -DAZOTH_CORE_BUILD_TESTS=ON
                "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}" ${_sources} "-DAZOTH_BASE_SOURCE_DIR=${_base_source}"
                "-DCMAKE_PROJECT_TOP_LEVEL_INCLUDES=${CMAKE_PROJECT_TOP_LEVEL_INCLUDES}"
                --test-command "${CMAKE_CTEST_COMMAND}" -R "^signposts\\." --no-tests=error)
        set_tests_properties(signposts.option PROPERTIES TIMEOUT 600)
    endif()

    add_executable(azoth_utility_log_tests "${_tests}/core/log_tests.cpp")
    target_link_libraries(azoth_utility_log_tests PRIVATE GTest::gtest_main azoth::core)
    gtest_discover_tests(azoth_utility_log_tests PROPERTIES TIMEOUT 60)
    add_executable(azoth_utility_logging_core_tests "${_tests}/core/logging_core_tests.cpp")
    target_link_libraries(azoth_utility_logging_core_tests PRIVATE GTest::gtest_main azoth::core)
    gtest_discover_tests(azoth_utility_logging_core_tests)

    add_executable(azoth_math_neon_shuffle_probe_tests "${_tests}/core/math_neon_shuffle_probe_tests.cpp")
    target_link_libraries(azoth_math_neon_shuffle_probe_tests PRIVATE GTest::gtest_main azoth::core)
    target_compile_definitions(azoth_math_neon_shuffle_probe_tests PRIVATE AZOTH_SIMD_VECTOR_EXTENSIONS=0)
    gtest_discover_tests(azoth_math_neon_shuffle_probe_tests)
    foreach(_variant native intrinsics)
        if(_variant STREQUAL "intrinsics")
            add_executable(azoth_math_type_headers_${_variant}_tests
                    "${_tests}/core/math_type_headers_intrinsics_tests.cpp" "${_tests}/core/math_type_headers_intrinsics_probe.cpp")
        else()
            add_executable(azoth_math_type_headers_${_variant}_tests "${_tests}/core/math_type_headers_tests.cpp" "${_tests}/core/math_type_headers_probe.cpp")
        endif()
        add_executable(azoth_math_matrix_stack_${_variant}_tests "${_tests}/core/matrix_stack_tests.cpp")
        set(_targets azoth_math_type_headers_${_variant}_tests azoth_math_matrix_stack_${_variant}_tests)
        foreach(_mode debug release)
            add_executable(azoth_math_mat4_inverse_${_variant}_${_mode}_tests "${_tests}/core/mat4_inverse_tests.cpp")
            gtest_discover_tests(azoth_math_mat4_inverse_${_variant}_${_mode}_tests TEST_PREFIX "${_variant}.${_mode}.")
            list(APPEND _targets azoth_math_mat4_inverse_${_variant}_${_mode}_tests)
        endforeach()
        target_compile_options(azoth_math_mat4_inverse_${_variant}_debug_tests PRIVATE
                "$<$<CXX_COMPILER_ID:MSVC>:/Od;/UNDEBUG>" "$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-O0;-UNDEBUG>")
        target_compile_definitions(azoth_math_mat4_inverse_${_variant}_release_tests PRIVATE NDEBUG)
        target_compile_options(azoth_math_mat4_inverse_${_variant}_release_tests PRIVATE
                $<$<CXX_COMPILER_ID:MSVC>:/O2> $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-O2>)
        foreach(_target IN LISTS _targets)
            target_link_libraries(${_target} PRIVATE GTest::gtest_main azoth::core)
            if(_variant STREQUAL "intrinsics" AND NOT _target STREQUAL "azoth_math_type_headers_intrinsics_tests")
                target_compile_definitions(${_target} PRIVATE AZOTH_SIMD_VECTOR_EXTENSIONS=0)
            endif()
        endforeach()
        gtest_discover_tests(azoth_math_type_headers_${_variant}_tests TEST_PREFIX "${_variant}.")
        gtest_discover_tests(azoth_math_matrix_stack_${_variant}_tests TEST_PREFIX "${_variant}.")
    endforeach()
    add_executable(azoth_math_type_headers_software_tests "${_tests}/core/math_type_headers_tests.cpp" "${_tests}/core/math_type_headers_probe.cpp")
    target_link_libraries(azoth_math_type_headers_software_tests PRIVATE GTest::gtest_main azoth::core)
    target_compile_definitions(azoth_math_type_headers_software_tests PRIVATE AZOTH_HALF_USE_F16C=0 AZOTH_HALF_USE_NEON=0 AZOTH_TEST_HALF_SOFTWARE)
    gtest_discover_tests(azoth_math_type_headers_software_tests TEST_PREFIX "software.")

    set(_stl_tests core/array_tests.cpp core/vector_tests.cpp core/string_tests.cpp core/compressed_pair_tests.cpp
            core/compressed_tuple_tests.cpp core/cstring_view_tests.cpp core/cstring_view_regression_tests.cpp
            core/delegate_tests.cpp core/bit_vector_tests.cpp core/flat_hash_tests.cpp core/hazard_pointer_tests.cpp
            core/inplace_vector_tests.cpp core/small_vector_tests.cpp core/sparse_set_tests.cpp core/static_string_tests.cpp
            core/string_interner_tests.cpp core/slot_map_tests.cpp core/variant_tests.cpp core/variant_regression_tests.cpp
            core/stl_align_tests.cpp core/stl_ascii_tests.cpp core/unchecked_access_tests.cpp)
    list(TRANSFORM _stl_tests PREPEND "${_tests}/")
    add_executable(azoth_stl_tests ${_stl_tests})
    target_link_libraries(azoth_stl_tests PRIVATE GTest::gtest_main azoth::core)
    gtest_discover_tests(azoth_stl_tests)

    add_subdirectory(tests/atomic)
endif()
