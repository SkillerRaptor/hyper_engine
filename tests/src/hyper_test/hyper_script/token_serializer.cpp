/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_test/hyper_script/token_serializer.hpp"

#include "hyper_script/debug.hpp"

namespace he::test {

std::string serialize_tokens(const script::SourceManager &source_manager, std::span<const script::Token> tokens)
{
    if (tokens.empty()) {
        return "";
    }

    std::string output;
    for (const script::Token &token : tokens) {
        const script::SourcePosition position
            = source_manager.get_position(token.span.source_id, token.span.start_offset);
        output += fmt::format(
            "{} \"{}\" {}:{}\n",
            script::token_kind_to_string(token.kind),
            token.lexeme,
            position.line,
            position.column);
    }

    return output;
}

} // namespace he::test
