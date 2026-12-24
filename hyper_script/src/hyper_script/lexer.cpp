/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_script/lexer.hpp"

#include <cctype>

#include <hyper_core/assertion.hpp>

namespace he::script {

std::vector<Token> Lexer::lex()
{
    std::vector<Token> tokens;

    while (true) {
        const Token token = next_token();
        tokens.push_back(token);

        if (token.kind == TokenKind::Eof) {
            break;
        }
    }

    return tokens;
}

Token Lexer::next_token()
{
    skip_whitespaces();

    const usize start_index = m_current_index;

    const std::optional<char> character = advance();
    if (!character.has_value()) {
        return Token {
            .kind = TokenKind::Eof,
            .lexeme = "",
            .span = make_span(start_index),
        };
    }

    const char current_character = character.value();

    if (std::isalpha(static_cast<unsigned char>(current_character)) || current_character == '_') {
        return lex_identifier(start_index);
    }

    if (std::isdigit(static_cast<unsigned char>(current_character))) {
        return lex_number(start_index);
    }

    auto make_token = [&](const TokenKind kind) {
        const usize length = m_current_index - start_index;
        return Token {
            .kind = kind,
            .lexeme = m_source.substr(start_index, length),
            .span = make_span(start_index),
        };
    };

    switch (current_character) {
    case '{':
        return make_token(TokenKind::LeftBrace);
    case '}':
        return make_token(TokenKind::RightBrace);
    case '(':
        return make_token(TokenKind::LeftParenthesis);
    case ')':
        return make_token(TokenKind::RightParenthesis);
    case ':':
        return make_token(TokenKind::Colon);
    case ',':
        return make_token(TokenKind::Comma);
    case ';':
        return make_token(TokenKind::Semicolon);
    case '+':
        return make_token(TokenKind::Plus);
    case '-':
        return make_token(TokenKind::Minus);
    case '*':
        return make_token(TokenKind::Star);
    case '/':
        return make_token(TokenKind::Slash);
    case '=':
        return make_token(match('=') ? TokenKind::EqualEqual : TokenKind::Equal);
    case '!':
        if (match('=')) {
            return make_token(TokenKind::NotEqual);
        }

        m_diagnostics.emit_error("unexpected character '!'")
            .with_label(make_span(start_index), std::nullopt, LabelStyle::Primary)
            .with_help("did you mean '!='?");

        return make_token(TokenKind::Error);
    case '<':
        return make_token(match('=') ? TokenKind::LessEqual : TokenKind::Less);
    case '>':
        return make_token(match('=') ? TokenKind::GreaterEqual : TokenKind::Greater);
    default:
        m_diagnostics.emit_error("unexpected character")
            .with_label(make_span(start_index), std::nullopt, LabelStyle::Primary)
            .with_help("remove the character");

        return make_token(TokenKind::Error);
    }
}

Token Lexer::lex_number(const usize start_index)
{
    HE_ASSERT(start_index < m_current_index);
    HE_ASSERT(m_current_index <= m_source.size());

    while (const std::optional<char> character = peek()) {
        if (!std::isdigit(character.value())) {
            break;
        }

        advance();
    }

    const std::string_view value = m_source.substr(start_index, m_current_index - start_index);

    return Token {
        .kind = TokenKind::IntegerLiteral,
        .lexeme = value,
        .span = make_span(start_index),
    };
}

Token Lexer::lex_identifier(const usize start_index)
{
    HE_ASSERT(start_index < m_current_index);
    HE_ASSERT(m_current_index <= m_source.size());

    while (const std::optional<char> character = peek()) {
        const char c = character.value();

        if (!std::isalnum(c) && c != '_') {
            break;
        }

        advance();
    }

    const std::string_view value = m_source.substr(start_index, m_current_index - start_index);

    return Token {
        .kind = get_keyword_kind(value),
        .lexeme = value,
        .span = make_span(start_index),
    };
}

TokenKind Lexer::get_keyword_kind(const std::string_view identifier)
{
    if (identifier == "def") {
        return TokenKind::Def;
    }

    if (identifier == "else") {
        return TokenKind::Else;
    }

    if (identifier == "if") {
        return TokenKind::If;
    }

    if (identifier == "let") {
        return TokenKind::Let;
    }

    if (identifier == "while") {
        return TokenKind::While;
    }

    if (identifier == "bool") {
        return TokenKind::Bool;
    }

    if (identifier == "i8") {
        return TokenKind::I8;
    }

    if (identifier == "i16") {
        return TokenKind::I16;
    }

    if (identifier == "i32") {
        return TokenKind::I32;
    }

    if (identifier == "i64") {
        return TokenKind::I64;
    }

    if (identifier == "u8") {
        return TokenKind::U8;
    }

    if (identifier == "u16") {
        return TokenKind::U16;
    }

    if (identifier == "u32") {
        return TokenKind::U32;
    }

    if (identifier == "u64") {
        return TokenKind::U64;
    }

    if (identifier == "f32") {
        return TokenKind::F32;
    }

    if (identifier == "f64") {
        return TokenKind::F64;
    }

    if (identifier == "void") {
        return TokenKind::Void;
    }

    return TokenKind::Identifier;
}

std::optional<char> Lexer::advance()
{
    HE_ASSERT(m_current_index <= m_source.size());

    if (has_reached_end()) {
        return std::nullopt;
    }

    return m_source[m_current_index++];
}

std::optional<char> Lexer::peek(const usize offset) const
{
    HE_ASSERT(m_current_index <= m_source.size());

    if (offset >= m_source.size() - m_current_index) {
        return std::nullopt;
    }

    return m_source[m_current_index + offset];
}

bool Lexer::match(const char expected)
{
    const std::optional<char> character = peek();
    if (!character.has_value() || character.value() != expected) {
        return false;
    }

    advance();

    return true;
}

void Lexer::skip_whitespaces()
{
    while (const std::optional<char> character = peek()) {
        switch (character.value()) {
        case ' ':
        case '\t':
        case '\n':
        case '\r':
            advance();
            break;
        default:
            return;
        }
    }
}

bool Lexer::has_reached_end() const
{
    HE_ASSERT(m_current_index <= m_source.size());
    return m_current_index == m_source.length();
}

Span Lexer::make_span(const usize start) const
{
    HE_ASSERT(start <= m_current_index);
    HE_ASSERT(m_current_index <= m_source.size());

    return Span {
        .source_id = m_source_id,
        .start_offset = start,
        .end_offset = m_current_index,
    };
}

} // namespace he::script
