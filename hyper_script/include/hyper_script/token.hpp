/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string_view>

#include <hyper_core/types.hpp>

#include "hyper_script/diagnostics.hpp"

namespace he::script {

enum class TokenKind : u8 {
    LeftBrace,
    RightBrace,
    LeftParenthesis,
    RightParenthesis,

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
    While,

    Bool,
    I8,
    I16,
    I32,
    I64,
    U8,
    U16,
    U32,
    U64,
    F32,
    F64,
    Void,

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
