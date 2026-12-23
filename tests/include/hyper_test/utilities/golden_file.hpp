/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <filesystem>

namespace he::test {

void assert_golden_file(const std::filesystem::path &, std::string_view actual, std::string_view stage);

} // namespace he::test
