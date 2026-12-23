#-------------------------------------------------------------------------------------------
# Copyright (c) 2026-present, SkillerRaptor
#
# SPDX-License-Identifier: MIT
#-------------------------------------------------------------------------------------------

enable_testing()

include(${Catch2_SOURCE_DIR}/extras/Catch.cmake)

set(SOURCES
        src/hyper_test/hyper_script/ast_serializer.cpp
        src/hyper_test/hyper_script/pipeline_tests.cpp
        src/hyper_test/hyper_script/token_serializer.cpp
        src/hyper_test/utilities/dynamic_test_invoker.cpp
        src/hyper_test/utilities/file_utils.cpp
        src/hyper_test/utilities/golden_file.cpp)

set(HEADERS
        include/hyper_test/hyper_script/ast_serializer.hpp
        include/hyper_test/hyper_script/token_serializer.hpp
        include/hyper_test/utilities/dynamic_test_invoker.hpp
        include/hyper_test/utilities/file_utils.hpp
        include/hyper_test/utilities/golden_file.hpp
        include/hyper_test/utilities/test_case.hpp)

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

add_custom_command(
        TARGET tests
        POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_BINARY_DIR}/test_data
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/data ${CMAKE_BINARY_DIR}/test_data)

catch_discover_tests(
        tests
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        REPORTER XML
        OUTPUT_DIR .
        OUTPUT_SUFFIX .xml)