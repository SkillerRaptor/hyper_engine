/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string_view>

#include <hyper_core/types.hpp>

#include "hyper_script/compiler/diagnostics.hpp"

namespace he::script {

enum class TokenKind : u8 {
    LeftBrace,
    RightBrace,
    LeftParenthesis,
    RightParenthesis,
    RightArrow,

    Colon,
    Comma,
    Semicolon,

    Plus,
    Minus,
    Star,
    Slash,

    Equal,
    EqualEqual,
    NotEqual,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,

    Def,
    Else,
    If,
    Let,
    Return,
    While,

    BooleanLiteral,
    IntegerLiteral,
    Identifier,

    Eof,
    Error,
};

struct Token {
    TokenKind kind;
    std::string_view lexeme;
    Span span;
};

} // namespace he::script
