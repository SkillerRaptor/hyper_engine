#-------------------------------------------------------------------------------------------
# Copyright (c) 2026-present, SkillerRaptor
#
# SPDX-License-Identifier: MIT
#-------------------------------------------------------------------------------------------

set(SOURCES
        src/hyper_script/debug.cpp
        src/hyper_script/diagnostics.cpp
        src/hyper_script/lexer.cpp
        src/hyper_script/parser.cpp
        src/hyper_script/semantic_analyzer.cpp
        src/hyper_script/source_manager.cpp
        src/hyper_script/symbol.cpp
        src/hyper_script/type.cpp)

set(HEADERS
        include/hyper_script/ast.hpp
        include/hyper_script/debug.hpp
        include/hyper_script/diagnostics.hpp
        include/hyper_script/hir.hpp
        include/hyper_script/lexer.hpp
        include/hyper_script/parser.hpp
        include/hyper_script/semantic_analyzer.hpp
        include/hyper_script/source_manager.hpp
        include/hyper_script/symbol.hpp
        include/hyper_script/token.hpp
        include/hyper_script/type.hpp)

he_add_library(hyper_script)
target_link_libraries(
        hyper_script
        PRIVATE
        hyper_core)