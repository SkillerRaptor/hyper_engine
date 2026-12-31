/*
 * Copyright (c) 2025-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "hyper_core/result.hpp"
#include "hyper_core/types.hpp"

namespace he::core::fs {

Result<std::vector<u8>> read_to_bytes(std::string_view path);
Result<std::string> read_to_string(std::string_view path);

} // namespace he::core::fs
