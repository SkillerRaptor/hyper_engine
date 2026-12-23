/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

#include <hyper_script/token.hpp>

namespace he::test {

std::string serialize_tokens(const script::SourceManager &, std::span<const script::Token>);

} // namespace he::test
