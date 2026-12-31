#-------------------------------------------------------------------------------------------
# Copyright (c) 2026-present, SkillerRaptor
#
# SPDX-License-Identifier: MIT
#-------------------------------------------------------------------------------------------

set(SOURCES
        src/hyper_core/filesystem.cpp
        src/hyper_core/logger.cpp
        src/hyper_core/result.cpp)

set(HEADERS
        include/hyper_core/assertion.hpp
        include/hyper_core/bit_flags.hpp
        include/hyper_core/filesystem.hpp
        include/hyper_core/logger.hpp
        include/hyper_core/non_null_own_ptr.hpp
        include/hyper_core/non_null_ref_ptr.hpp
        include/hyper_core/own_ptr.hpp
        include/hyper_core/prerequisites.hpp
        include/hyper_core/ref_counted.hpp
        include/hyper_core/ref_ptr.hpp
        include/hyper_core/result.hpp
        include/hyper_core/scoped_timer.hpp
        include/hyper_core/types.hpp)

he_add_library(hyper_core)
target_link_libraries(
        hyper_core
        PUBLIC
        fmt::fmt)