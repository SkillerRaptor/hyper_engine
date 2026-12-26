/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include <catch2/catch_test_macros.hpp>

#include "hyper_test/hyper_script/helpers.hpp"

namespace he::script::test {

TEST_CASE("Lexer: Punctuation", "[hyper_script][lexer]")
{
    TestContext context("{ } ( ) -> : , ;");
    context.lex();
    context.require_no_errors();
    context.require_tokens(
        {
            { .kind = TokenKind::LeftBrace, .lexeme = "{" },
            { .kind = TokenKind::RightBrace, .lexeme = "}" },
            { .kind = TokenKind::LeftParenthesis, .lexeme = "(" },
            { .kind = TokenKind::RightParenthesis, .lexeme = ")" },
            { .kind = TokenKind::RightArrow, .lexeme = "->" },
            { .kind = TokenKind::Colon, .lexeme = ":" },
            { .kind = TokenKind::Comma, .lexeme = "," },
            { .kind = TokenKind::Semicolon, .lexeme = ";" },
            { .kind = TokenKind::Eof, .lexeme = "" },
        });
}

TEST_CASE("Lexer: Operators", "[hyper_script][lexer]")
{
    TestContext context("+ - * / == != < <= > >=");
    context.lex();
    context.require_no_errors();
    context.require_tokens(
        {
            { .kind = TokenKind::Plus, .lexeme = "+" },
            { .kind = TokenKind::Minus, .lexeme = "-" },
            { .kind = TokenKind::Star, .lexeme = "*" },
            { .kind = TokenKind::Slash, .lexeme = "/" },
            { .kind = TokenKind::EqualEqual, .lexeme = "==" },
            { .kind = TokenKind::NotEqual, .lexeme = "!=" },
            { .kind = TokenKind::Less, .lexeme = "<" },
            { .kind = TokenKind::LessEqual, .lexeme = "<=" },
            { .kind = TokenKind::Greater, .lexeme = ">" },
            { .kind = TokenKind::GreaterEqual, .lexeme = ">=" },
            { .kind = TokenKind::Eof, .lexeme = "" },
        });
}

TEST_CASE("Lexer: Keywords", "[hyper_script][lexer]")
{
    TestContext context("def else if let return while");
    context.lex();
    context.require_no_errors();
    context.require_tokens(
        {
            { .kind = TokenKind::Def, .lexeme = "def" },
            { .kind = TokenKind::Else, .lexeme = "else" },
            { .kind = TokenKind::If, .lexeme = "if" },
            { .kind = TokenKind::Let, .lexeme = "let" },
            { .kind = TokenKind::Return, .lexeme = "return" },
            { .kind = TokenKind::While, .lexeme = "while" },
            { .kind = TokenKind::Eof, .lexeme = "" },
        });
}

TEST_CASE("Lexer: Built-in types as identifiers", "[hyper_script][lexer]")
{
    TestContext context("bool i8 i16 i32 i64 u8 u16 u32 u64 f32 f64 void");
    context.lex();
    context.require_no_errors();
    context.require_tokens(
        {
            { .kind = TokenKind::Identifier, .lexeme = "bool" },
            { .kind = TokenKind::Identifier, .lexeme = "i8" },
            { .kind = TokenKind::Identifier, .lexeme = "i16" },
            { .kind = TokenKind::Identifier, .lexeme = "i32" },
            { .kind = TokenKind::Identifier, .lexeme = "i64" },
            { .kind = TokenKind::Identifier, .lexeme = "u8" },
            { .kind = TokenKind::Identifier, .lexeme = "u16" },
            { .kind = TokenKind::Identifier, .lexeme = "u32" },
            { .kind = TokenKind::Identifier, .lexeme = "u64" },
            { .kind = TokenKind::Identifier, .lexeme = "f32" },
            { .kind = TokenKind::Identifier, .lexeme = "f64" },
            { .kind = TokenKind::Identifier, .lexeme = "void" },
            { .kind = TokenKind::Eof, .lexeme = "" },
        });
}

TEST_CASE("Lexer: Identifiers", "[hyper_script][lexer]")
{
    TestContext context("foo _bar baz_2 define iff letter Def");
    context.lex();
    context.require_no_errors();
    context.require_tokens(
        {
            { .kind = TokenKind::Identifier, .lexeme = "foo" },
            { .kind = TokenKind::Identifier, .lexeme = "_bar" },
            { .kind = TokenKind::Identifier, .lexeme = "baz_2" },
            { .kind = TokenKind::Identifier, .lexeme = "define" },
            { .kind = TokenKind::Identifier, .lexeme = "iff" },
            { .kind = TokenKind::Identifier, .lexeme = "letter" },
            { .kind = TokenKind::Identifier, .lexeme = "Def" },
            { .kind = TokenKind::Eof, .lexeme = "" },
        });
}

TEST_CASE("Lexer: Boolean literals", "[hyper_script][lexer]")
{
    TestContext context("false true");
    context.lex();
    context.require_no_errors();
    context.require_tokens(
        {
            { .kind = TokenKind::BooleanLiteral, .lexeme = "false" },
            { .kind = TokenKind::BooleanLiteral, .lexeme = "true" },
            { .kind = TokenKind::Eof, .lexeme = "" },
        });
}

TEST_CASE("Lexer: Integer literals", "[hyper_script][lexer]")
{
    TestContext context("0 7 42 1234567890");
    context.lex();
    context.require_no_errors();
    context.require_tokens(
        {
            { .kind = TokenKind::IntegerLiteral, .lexeme = "0" },
            { .kind = TokenKind::IntegerLiteral, .lexeme = "7" },
            { .kind = TokenKind::IntegerLiteral, .lexeme = "42" },
            { .kind = TokenKind::IntegerLiteral, .lexeme = "1234567890" },
            { .kind = TokenKind::Eof, .lexeme = "" },
        });
}

TEST_CASE("Lexer: Adjacent operators", "[hyper_script][lexer]")
{
    TestContext context("= === <== >==");
    context.lex();
    context.require_no_errors();
    context.require_tokens(
        {
            { .kind = TokenKind::Equal, .lexeme = "=" },
            { .kind = TokenKind::EqualEqual, .lexeme = "==" },
            { .kind = TokenKind::Equal, .lexeme = "=" },
            { .kind = TokenKind::LessEqual, .lexeme = "<=" },
            { .kind = TokenKind::Equal, .lexeme = "=" },
            { .kind = TokenKind::GreaterEqual, .lexeme = ">=" },
            { .kind = TokenKind::Equal, .lexeme = "=" },
            { .kind = TokenKind::Eof, .lexeme = "" },
        });
}

TEST_CASE("Lexer: Tokens without whitespace", "[hyper_script][lexer]")
{
    TestContext context("let a=-1;");
    context.lex();
    context.require_no_errors();
    context.require_tokens(
        {
            { .kind = TokenKind::Let, .lexeme = "let" },
            { .kind = TokenKind::Identifier, .lexeme = "a" },
            { .kind = TokenKind::Equal, .lexeme = "=" },
            { .kind = TokenKind::Minus, .lexeme = "-" },
            { .kind = TokenKind::IntegerLiteral, .lexeme = "1" },
            { .kind = TokenKind::Semicolon, .lexeme = ";" },
            { .kind = TokenKind::Eof, .lexeme = "" },
        });
}

TEST_CASE("Lexer: Whitespace only", "[hyper_script][lexer]")
{
    TestContext context(" \t\r\n ");
    context.lex();
    context.require_no_errors();
    context.require_token_kinds({ TokenKind::Eof });
}

TEST_CASE("Lexer: Recovers after an error", "[hyper_script][lexer]")
{
    TestContext context("a @ b");
    context.lex();
    context.require_token_kinds({ TokenKind::Identifier, TokenKind::Error, TokenKind::Identifier, TokenKind::Eof });
    context.require_single_error("unexpected character", "@");
}

TEST_CASE("Lexer: Invalid character", "[hyper_script][lexer]")
{
    TestContext context("@");
    context.lex();
    context.require_errors();
    context.require_token_kinds({ TokenKind::Error, TokenKind::Eof });
    context.require_single_error("unexpected character", "@");
}

} // namespace he::script::test
