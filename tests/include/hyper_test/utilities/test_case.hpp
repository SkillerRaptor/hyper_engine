/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string_view>

#include <catch2/internal/catch_test_registry.hpp>

#include "hyper_test/utilities/dynamic_test_invoker.hpp"

namespace he::test {

template <typename F>
void register_test(const std::string_view name, const std::string_view tags, F &&test)
{
    Catch::AutoReg(
        create_dynamic_test_invoker(std::move(test)),
        CATCH_INTERNAL_LINEINFO,
        Catch::StringRef(),
        Catch::NameAndTags(std::string(name), std::string(tags)));
}

} // namespace he::test
