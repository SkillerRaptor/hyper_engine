/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace he::test {

std::string sanitize(std::string_view);
std::vector<std::string> split_lines(std::string_view);

} // namespace he::test
