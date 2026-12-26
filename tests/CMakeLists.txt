#-------------------------------------------------------------------------------------------
# Copyright (c) 2026-present, SkillerRaptor
#
# SPDX-License-Identifier: MIT
#-------------------------------------------------------------------------------------------

enable_testing()

include(${Catch2_SOURCE_DIR}/extras/Catch.cmake)

set(SOURCES
        src/hyper_test/hyper_script/helpers.cpp
        src/hyper_test/hyper_script/lexer_tests.cpp
        src/hyper_test/hyper_script/parser_tests.cpp
        src/hyper_test/hyper_script/semantic_analyzer_tests.cpp)

set(HEADERS
        include/hyper_test/hyper_script/helpers.hpp)

add_executable(tests ${SOURCES} ${HEADERS})
target_link_libraries(
        tests
        PRIVATE
        ProjectWarnings
        ProjectOptions
        Catch2::Catch2WithMain
        hyper_core
        hyper_platform
        hyper_rhi
        hyper_script)
target_include_directories(tests PRIVATE include)
target_compile_options(tests PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor>")

catch_discover_tests(
        tests
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        REPORTER XML
        OUTPUT_DIR .
        OUTPUT_SUFFIX .xml)