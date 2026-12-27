#-------------------------------------------------------------------------------------------
# Copyright (c) 2026-present, SkillerRaptor
#
# SPDX-License-Identifier: MIT
#-------------------------------------------------------------------------------------------

set(SOURCES
        src/hyper_script/compiler/debug.cpp
        src/hyper_script/compiler/diagnostics.cpp
        src/hyper_script/compiler/lexer.cpp
        src/hyper_script/compiler/parser.cpp
        src/hyper_script/compiler/semantic_analyzer.cpp
        src/hyper_script/compiler/source_manager.cpp
        src/hyper_script/compiler/symbol.cpp
        src/hyper_script/compiler/type.cpp)

set(HEADERS
        include/hyper_script/compiler/ast.hpp
        include/hyper_script/compiler/debug.hpp
        include/hyper_script/compiler/diagnostics.hpp
        include/hyper_script/compiler/hir.hpp
        include/hyper_script/compiler/lexer.hpp
        include/hyper_script/compiler/parser.hpp
        include/hyper_script/compiler/semantic_analyzer.hpp
        include/hyper_script/compiler/source_manager.hpp
        include/hyper_script/compiler/symbol.hpp
        include/hyper_script/compiler/token.hpp
        include/hyper_script/compiler/type.hpp)

he_add_library(hyper_script)
target_link_libraries(
        hyper_script
        PRIVATE
        hyper_core)