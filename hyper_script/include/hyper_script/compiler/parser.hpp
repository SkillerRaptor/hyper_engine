/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <optional>
#include <span>

#include <hyper_core/assertion.hpp>

#include "hyper_script/compiler/ast.hpp"
#include "hyper_script/compiler/diagnostics.hpp"
#include "hyper_script/compiler/token.hpp"

namespace he::script {

class Parser {
public:
    explicit Parser(DiagnosticEngine &diagnostics, const std::span<const Token> tokens)
        : m_diagnostics(diagnostics)
        , m_tokens(tokens)
    {
        HE_ASSERT(!m_tokens.empty());
        HE_ASSERT(m_tokens.back().kind == TokenKind::Eof);
    }

    std::unique_ptr<ast::Node> parse();

private:
    std::unique_ptr<ast::Declaration> parse_declaration();
    std::unique_ptr<ast::Declaration> parse_function_declaration();
    std::unique_ptr<ast::Declaration> parse_translation_unit_declaration();
    std::unique_ptr<ast::Declaration> parse_variable_declaration();

    std::unique_ptr<ast::Expression> parse_primary_expression();
    std::unique_ptr<ast::Expression> parse_binary_expression(u8 precedence);
    std::unique_ptr<ast::Expression> parse_call_expression();
    std::unique_ptr<ast::Expression> parse_type_expression();
    std::unique_ptr<ast::Expression> parse_variable_expression();

    std::unique_ptr<ast::Literal> parse_boolean_literal();
    std::unique_ptr<ast::Literal> parse_integer_literal();

    std::unique_ptr<ast::Statement> parse_statement();
    std::unique_ptr<ast::Statement> parse_assign_statement();
    std::unique_ptr<ast::Statement> parse_compound_statement();
    std::unique_ptr<ast::Statement> parse_if_statement();
    std::unique_ptr<ast::Statement> parse_return_statement();
    std::unique_ptr<ast::Statement> parse_while_statement();

    std::optional<ast::Identifier> parse_identifier();

    void synchronize_declaration();
    void synchronize_statement();

    const Token &current_token() const;
    const Token &peek_token() const;

    bool match(TokenKind) const;

    Token consume();
    std::optional<Token> consume(TokenKind);

    bool has_reached_end() const;

    void expected(TokenKind) const;
    void expected(std::initializer_list<TokenKind>) const;

    static std::optional<u8> get_operator_precedence(TokenKind);
    static std::string_view token_kind_to_string(TokenKind);

private:
    DiagnosticEngine &m_diagnostics;
    std::span<const Token> m_tokens;
    size_t m_current_token_index = 0;
};

} // namespace he::script
