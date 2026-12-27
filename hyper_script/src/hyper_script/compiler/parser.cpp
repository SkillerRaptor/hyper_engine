/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_script/compiler/parser.hpp"

#include <hyper_core/assertion.hpp>

namespace he::script {

core::OwnPtr<ast::Node> Parser::parse() { return parse_translation_unit_declaration(); }

core::OwnPtr<ast::Declaration> Parser::parse_declaration()
{
    switch (current_token().kind) {
    case TokenKind::Def:
        return parse_function_declaration();
    case TokenKind::Error:
        consume();
        return nullptr;
    default:
        expected(TokenKind::Def);
        return nullptr;
    }
}

core::OwnPtr<ast::Declaration> Parser::parse_function_declaration()
{
    const std::optional<Token> start_token = consume(TokenKind::Def);
    if (!start_token) {
        return nullptr;
    }

    const std::optional<ast::Identifier> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    if (!consume(TokenKind::LeftParenthesis)) {
        return nullptr;
    }

    std::vector<ast::Parameter> parameters;
    if (!match(TokenKind::RightParenthesis)) {
        while (true) {
            std::optional<ast::Identifier> parameter_identifier = parse_identifier();
            if (!parameter_identifier) {
                return nullptr;
            }

            if (!consume(TokenKind::Colon)) {
                return nullptr;
            }

            core::OwnPtr<ast::Expression> parameter_type = parse_type_expression();
            if (!parameter_type) {
                return nullptr;
            }

            parameters.emplace_back(
                ast::Parameter {
                    .identifier = parameter_identifier.value(),
                    .type = std::move(parameter_type.into_non_null()),
                });

            if (!match(TokenKind::Comma)) {
                break;
            }

            consume(TokenKind::Comma);
        }
    }

    if (!consume(TokenKind::RightParenthesis)) {
        return nullptr;
    }

    core::OwnPtr<ast::Expression> return_type = nullptr;
    if (match(TokenKind::RightArrow)) {
        consume(TokenKind::RightArrow);

        return_type = parse_type_expression();
        if (!return_type) {
            return nullptr;
        }
    }

    core::OwnPtr<ast::Statement> body = parse_compound_statement();
    if (!body) {
        return nullptr;
    }

    const Span span = {
        .source_id = start_token->span.source_id,
        .start_offset = start_token->span.start_offset,
        .end_offset = body->span.end_offset,
    };

    return core::make_own<ast::FunctionDeclaration>(
        span,
        identifier.value(),
        std::move(parameters),
        std::move(return_type),
        std::move(body.into_non_null()));
}

core::OwnPtr<ast::Declaration> Parser::parse_translation_unit_declaration()
{
    std::vector<core::NonNullOwnPtr<ast::Declaration>> declarations;

    while (!has_reached_end()) {
        const usize previous_index = m_current_token_index;

        if (core::OwnPtr<ast::Declaration> declaration = parse_declaration()) {
            declarations.push_back(std::move(declaration.into_non_null()));
        } else {
            synchronize_declaration();
        }

        if (m_current_token_index == previous_index && !has_reached_end()) {
            consume();
        }
    }

    const usize start_offset
        = declarations.empty() ? m_tokens.back().span.start_offset : declarations.front()->span.start_offset;
    const usize end_offset
        = declarations.empty() ? m_tokens.back().span.end_offset : declarations.back()->span.end_offset;

    const Span span = {
        .source_id = m_tokens.back().span.source_id,
        .start_offset = start_offset,
        .end_offset = end_offset,
    };

    return core::make_own<ast::TranslationUnitDeclaration>(span, std::move(declarations));
}

core::OwnPtr<ast::Declaration> Parser::parse_variable_declaration()
{
    const std::optional<Token> start_token = consume(TokenKind::Let);
    if (!start_token) {
        return nullptr;
    }

    const std::optional<ast::Identifier> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    core::OwnPtr<ast::Expression> type = nullptr;
    if (match(TokenKind::Colon)) {
        consume(TokenKind::Colon);

        type = parse_type_expression();
        if (!type) {
            return nullptr;
        }
    }

    if (!consume(TokenKind::Equal)) {
        return nullptr;
    }

    core::OwnPtr<ast::Expression> initializer = parse_binary_expression(0);
    if (!initializer) {
        return nullptr;
    }

    const std::optional<Token> end_token = consume(TokenKind::Semicolon);
    if (!end_token) {
        return nullptr;
    }

    const Span span = {
        .source_id = start_token->span.source_id,
        .start_offset = start_token->span.start_offset,
        .end_offset = end_token->span.end_offset,
    };

    return core::make_own<ast::VariableDeclaration>(
        span,
        identifier.value(),
        std::move(type),
        std::move(initializer.into_non_null()));
}

core::OwnPtr<ast::Expression> Parser::parse_primary_expression()
{
    switch (current_token().kind) {
    case TokenKind::BooleanLiteral: {
        core::OwnPtr<ast::Literal> literal = parse_boolean_literal();
        if (!literal) {
            return nullptr;
        }

        return core::make_own<ast::LiteralExpression>(std::move(literal.into_non_null()));
    }
    case TokenKind::IntegerLiteral: {
        core::OwnPtr<ast::Literal> literal = parse_integer_literal();
        if (!literal) {
            return nullptr;
        }

        return core::make_own<ast::LiteralExpression>(std::move(literal.into_non_null()));
    }
    case TokenKind::Identifier:
        if (peek_token().kind == TokenKind::LeftParenthesis) {
            return parse_call_expression();
        }

        return parse_variable_expression();
    case TokenKind::Error:
        consume();
        return nullptr;
    default:
        expected({ TokenKind::IntegerLiteral, TokenKind::Identifier });
        return nullptr;
    }
}

core::OwnPtr<ast::Expression> Parser::parse_binary_expression(const u8 precedence)
{
    core::OwnPtr<ast::Expression> left = parse_primary_expression();
    if (!left) {
        return nullptr;
    }

    while (true) {
        const std::optional<u8> current_precedence = get_operator_precedence(current_token().kind);

        if (!current_precedence.has_value() || current_precedence.value() <= precedence) {
            break;
        }

        const TokenKind operation_kind = consume().kind;

        const std::optional<ast::BinaryOperation> operation = [&]() -> std::optional<ast::BinaryOperation> {
            switch (operation_kind) {
            case TokenKind::Plus:
                return ast::BinaryOperation::Addition;
            case TokenKind::Minus:
                return ast::BinaryOperation::Subtraction;
            case TokenKind::Star:
                return ast::BinaryOperation::Multiplication;
            case TokenKind::Slash:
                return ast::BinaryOperation::Division;
            case TokenKind::EqualEqual:
                return ast::BinaryOperation::Equal;
            case TokenKind::NotEqual:
                return ast::BinaryOperation::NotEqual;
            case TokenKind::Less:
                return ast::BinaryOperation::LessThan;
            case TokenKind::LessEqual:
                return ast::BinaryOperation::LessThanOrEqual;
            case TokenKind::Greater:
                return ast::BinaryOperation::GreaterThan;
            case TokenKind::GreaterEqual:
                return ast::BinaryOperation::GreaterThanOrEqual;
            default:
                return std::nullopt;
            }
        }();

        if (!operation.has_value()) {
            return nullptr;
        }

        core::OwnPtr<ast::Expression> right = parse_binary_expression(current_precedence.value());
        if (!right) {
            return nullptr;
        }

        const Span span = {
            .source_id = left->span.source_id,
            .start_offset = left->span.start_offset,
            .end_offset = right->span.end_offset,
        };

        left = core::make_own<ast::BinaryExpression>(
            span,
            operation.value(),
            std::move(left.into_non_null()),
            std::move(right.into_non_null()));
    }

    return left;
}

core::OwnPtr<ast::Expression> Parser::parse_call_expression()
{
    const std::optional<ast::Identifier> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    if (!consume(TokenKind::LeftParenthesis)) {
        return nullptr;
    }

    std::vector<core::NonNullOwnPtr<ast::Expression>> arguments;

    if (!match(TokenKind::RightParenthesis)) {
        while (true) {
            core::OwnPtr<ast::Expression> argument = parse_binary_expression(0);
            if (!argument) {
                return nullptr;
            }

            arguments.push_back(std::move(argument.into_non_null()));

            if (!match(TokenKind::Comma)) {
                break;
            }

            consume(TokenKind::Comma);
        }
    }

    const std::optional<Token> end_token = consume(TokenKind::RightParenthesis);
    if (!end_token) {
        return nullptr;
    }

    const Span span = {
        .source_id = identifier->span.source_id,
        .start_offset = identifier->span.start_offset,
        .end_offset = end_token->span.end_offset,
    };

    return core::make_own<ast::CallExpression>(span, identifier.value(), std::move(arguments));
}

core::OwnPtr<ast::Expression> Parser::parse_type_expression()
{
    const std::optional<ast::Identifier> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    // TODO: Add generics

    return core::make_own<ast::TypeExpression>(identifier.value());
}

core::OwnPtr<ast::Expression> Parser::parse_variable_expression()
{
    const std::optional<ast::Identifier> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    return core::make_own<ast::VariableExpression>(identifier.value());
}

core::OwnPtr<ast::Literal> Parser::parse_boolean_literal()
{
    const std::optional<Token> token = consume(TokenKind::BooleanLiteral);
    if (!token) {
        return nullptr;
    }

    if (token->lexeme != "true" && token->lexeme != "false") {
        m_diagnostics.emit_error("invalid boolean literal").with_label(token->span, std::nullopt, LabelStyle::Primary);
        return nullptr;
    }

    bool value;
    if (token->lexeme == "true") {
        value = true;
    } else if (token->lexeme == "false") {
        value = false;
    } else {
        HE_UNREACHABLE();
    }

    return core::make_own<ast::BooleanLiteral>(token->span, value);
}

core::OwnPtr<ast::Literal> Parser::parse_integer_literal()
{
    const std::optional<Token> token = consume(TokenKind::IntegerLiteral);
    if (!token) {
        return nullptr;
    }

    u32 value = 0;

    const char *begin = token->lexeme.data();
    const char *end = begin + token->lexeme.size();

    const std::from_chars_result result = std::from_chars(begin, end, value);

    if (result.ec == std::errc::result_out_of_range) {
        m_diagnostics.emit_error("integer literal is too large")
            .with_label(token->span, std::nullopt, LabelStyle::Primary);
        return nullptr;
    }

    if (result.ec != std::errc() || result.ptr != end) {
        m_diagnostics.emit_error("invalid integer literal").with_label(token->span, std::nullopt, LabelStyle::Primary);
        return nullptr;
    }

    return core::make_own<ast::IntegerLiteral>(token->span, value);
}

core::OwnPtr<ast::Statement> Parser::parse_statement()
{
    switch (current_token().kind) {
    case TokenKind::If:
        return parse_if_statement();
    case TokenKind::Let: {
        core::OwnPtr<ast::Declaration> declaration = parse_variable_declaration();
        if (!declaration) {
            return nullptr;
        }

        return core::make_own<ast::DeclarationStatement>(std::move(declaration.into_non_null()));
    }
    case TokenKind::Return:
        return parse_return_statement();
    case TokenKind::While:
        return parse_while_statement();
    case TokenKind::Identifier: {
        switch (peek_token().kind) {
        case TokenKind::LeftParenthesis: {
            core::OwnPtr<ast::Expression> expression = parse_call_expression();
            if (!expression) {
                return nullptr;
            }

            if (!consume(TokenKind::Semicolon)) {
                return nullptr;
            }

            return core::make_own<ast::ExpressionStatement>(std::move(expression.into_non_null()));
        }
        case TokenKind::Equal: {
            return parse_assign_statement();
        }
        default:
            expected({ TokenKind::LeftParenthesis, TokenKind::Equal });
            return nullptr;
        }
    }
    case TokenKind::Error:
        consume();
        return nullptr;
    default:
        expected({ TokenKind::If, TokenKind::Let, TokenKind::While, TokenKind::Identifier });
        return nullptr;
    }
}

core::OwnPtr<ast::Statement> Parser::parse_assign_statement()
{
    const std::optional<ast::Identifier> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    if (!consume(TokenKind::Equal)) {
        return nullptr;
    }

    core::OwnPtr<ast::Expression> value = parse_binary_expression(0);
    if (!value) {
        return nullptr;
    }

    const std::optional<Token> end_token = consume(TokenKind::Semicolon);
    if (!end_token) {
        return nullptr;
    }

    return core::make_own<ast::AssignStatement>(
        Span {
            .source_id = identifier->span.source_id,
            .start_offset = identifier->span.start_offset,
            .end_offset = end_token->span.end_offset,
        },
        identifier.value(),
        std::move(value.into_non_null()));
}

core::OwnPtr<ast::Statement> Parser::parse_compound_statement()
{
    const std::optional<Token> start_token = consume(TokenKind::LeftBrace);
    if (!start_token) {
        return nullptr;
    }

    std::vector<core::NonNullOwnPtr<ast::Statement>> statements;
    while (!has_reached_end() && !match(TokenKind::RightBrace)) {
        const usize previous_index = m_current_token_index;

        if (core::OwnPtr<ast::Statement> statement = parse_statement()) {
            statements.push_back(std::move(statement.into_non_null()));
        } else {
            synchronize_statement();
        }

        if (m_current_token_index == previous_index && !has_reached_end() && !match(TokenKind::RightBrace)) {
            consume();
        }
    }

    const std::optional<Token> end_token = consume(TokenKind::RightBrace);
    if (!end_token) {
        return nullptr;
    }

    return core::make_own<ast::CompoundStatement>(
        Span {
            .source_id = start_token->span.source_id,
            .start_offset = start_token->span.start_offset,
            .end_offset = end_token->span.end_offset,
        },
        std::move(statements));
}

core::OwnPtr<ast::Statement> Parser::parse_if_statement()
{
    const std::optional<Token> start_token = consume(TokenKind::If);
    if (!start_token) {
        return nullptr;
    }

    if (!consume(TokenKind::LeftParenthesis)) {
        return nullptr;
    }

    core::OwnPtr<ast::Expression> condition = parse_binary_expression(0);
    if (!condition) {
        return nullptr;
    }

    if (!consume(TokenKind::RightParenthesis)) {
        return nullptr;
    }

    core::OwnPtr<ast::Statement> then_body = parse_compound_statement();
    if (!then_body) {
        return nullptr;
    }

    core::OwnPtr<ast::Statement> else_body = nullptr;
    if (match(TokenKind::Else)) {
        consume();

        else_body = parse_compound_statement();
        if (!else_body) {
            return nullptr;
        }
    }

    const Span span = {
        .source_id = start_token->span.source_id,
        .start_offset = start_token->span.start_offset,
        .end_offset = (else_body != nullptr ? else_body : then_body)->span.end_offset,
    };

    return core::make_own<ast::IfStatement>(
        span,
        std::move(condition.into_non_null()),
        std::move(then_body.into_non_null()),
        std::move(else_body));
}

core::OwnPtr<ast::Statement> Parser::parse_return_statement()
{
    const std::optional<Token> start_token = consume(TokenKind::Return);
    if (!start_token) {
        return nullptr;
    }

    core::OwnPtr<ast::Expression> value = nullptr;
    if (!match(TokenKind::Semicolon)) {
        value = parse_binary_expression(0);
        if (!value) {
            return nullptr;
        }
    }

    const std::optional<Token> end_token = consume(TokenKind::Semicolon);
    if (!end_token) {
        return nullptr;
    }

    const Span span = {
        .source_id = start_token->span.source_id,
        .start_offset = start_token->span.start_offset,
        .end_offset = end_token->span.end_offset,
    };

    return core::make_own<ast::ReturnStatement>(span, std::move(value));
}

core::OwnPtr<ast::Statement> Parser::parse_while_statement()
{
    const std::optional<Token> start_token = consume(TokenKind::While);
    if (!start_token) {
        return nullptr;
    }

    if (!consume(TokenKind::LeftParenthesis)) {
        return nullptr;
    }

    core::OwnPtr<ast::Expression> condition = parse_binary_expression(0);
    if (!condition) {
        return nullptr;
    }

    if (!consume(TokenKind::RightParenthesis)) {
        return nullptr;
    }

    core::OwnPtr<ast::Statement> body = parse_compound_statement();
    if (!body) {
        return nullptr;
    }

    const Span span = {
        .source_id = start_token->span.source_id,
        .start_offset = start_token->span.start_offset,
        .end_offset = body->span.end_offset,
    };

    return core::make_own<ast::WhileStatement>(
        span,
        std::move(condition.into_non_null()),
        std::move(body.into_non_null()));
}

std::optional<ast::Identifier> Parser::parse_identifier()
{
    const std::optional<Token> identifier = consume(TokenKind::Identifier);
    if (!identifier) {
        return std::nullopt;
    }

    return ast::Identifier {
        .value = identifier->lexeme,
        .span = identifier->span,
    };
}

void Parser::synchronize_declaration()
{
    while (!has_reached_end()) {
        switch (current_token().kind) {
        case TokenKind::Def:
            return;
        default:
            consume();
            break;
        }
    }
}

void Parser::synchronize_statement()
{
    while (!has_reached_end()) {
        switch (current_token().kind) {
        case TokenKind::Semicolon:
            consume();
            return;
        case TokenKind::RightBrace:
            return;
        case TokenKind::If:
        case TokenKind::Let:
        case TokenKind::While:
            return;
        default:
            consume();
            break;
        }
    }
}

const Token &Parser::current_token() const
{
    HE_ASSERT(!m_tokens.empty());
    HE_ASSERT(m_current_token_index < m_tokens.size());

    return m_tokens[m_current_token_index];
}

const Token &Parser::peek_token() const
{
    HE_ASSERT(!m_tokens.empty());
    HE_ASSERT(m_current_token_index < m_tokens.size());

    const usize next_index = m_current_token_index + 1;
    if (next_index >= m_tokens.size()) {
        return m_tokens.back();
    }

    return m_tokens[next_index];
}

bool Parser::match(const TokenKind kind) const
{
    const std::optional<Token> token = current_token();
    if (!token) {
        return false;
    }

    return token->kind == kind;
}

Token Parser::consume()
{
    const Token token = current_token();

    if (token.kind != TokenKind::Eof) {
        ++m_current_token_index;
    }

    return token;
}

std::optional<Token> Parser::consume(const TokenKind kind)
{
    if (!match(kind)) {
        expected(kind);
        return std::nullopt;
    }

    return consume();
}

bool Parser::has_reached_end() const { return current_token().kind == TokenKind::Eof; }

void Parser::expected(const TokenKind kind) const
{
    const Token &token = current_token();

    m_diagnostics.emit_error("unexpected token")
        .with_label(token.span, std::nullopt, LabelStyle::Primary)
        .with_note(
            fmt::format("expected '{}', got '{}'", token_kind_to_string(kind), token_kind_to_string(token.kind)));
}

void Parser::expected(const std::initializer_list<TokenKind> token_kinds) const
{
    HE_ASSERT(token_kinds.size() > 0);

    std::string kinds;

    usize i = 0;
    for (const TokenKind &kind : token_kinds) {
        if (i > 0) {
            if (i == token_kinds.size() - 1) {
                kinds += " or ";
            } else {
                kinds += ", ";
            }
        }

        kinds += fmt::format("'{}'", token_kind_to_string(kind));

        i += 1;
    }

    const Token &token = current_token();

    m_diagnostics.emit_error("unexpected token")
        .with_label(token.span, std::nullopt, LabelStyle::Primary)
        .with_note(fmt::format("expected {}, got '{}'", kinds, token_kind_to_string(token.kind)));
}

std::optional<u8> Parser::get_operator_precedence(const TokenKind kind)
{
    switch (kind) {
    case TokenKind::Plus:
    case TokenKind::Minus:
        return 10;
    case TokenKind::Star:
    case TokenKind::Slash:
        return 20;
    case TokenKind::EqualEqual:
    case TokenKind::NotEqual:
        return 30;
    case TokenKind::Less:
    case TokenKind::LessEqual:
    case TokenKind::Greater:
    case TokenKind::GreaterEqual:
        return 40;
    default:
        return std::nullopt;
    }
}

std::string_view Parser::token_kind_to_string(const TokenKind kind)
{
    switch (kind) {
    case TokenKind::LeftBrace:
        return "{";
    case TokenKind::RightBrace:
        return "}";
    case TokenKind::LeftParenthesis:
        return "(";
    case TokenKind::RightParenthesis:
        return ")";
    case TokenKind::Semicolon:
        return ";";
    case TokenKind::Plus:
        return "+";
    case TokenKind::Minus:
        return "-";
    case TokenKind::Star:
        return "*";
    case TokenKind::Slash:
        return "/";
    case TokenKind::Equal:
        return "=";
    case TokenKind::EqualEqual:
        return "==";
    case TokenKind::NotEqual:
        return "!=";
    case TokenKind::Less:
        return "<";
    case TokenKind::LessEqual:
        return "<=";
    case TokenKind::Greater:
        return ">";
    case TokenKind::GreaterEqual:
        return ">=";
    case TokenKind::Def:
        return "def";
    case TokenKind::Else:
        return "else";
    case TokenKind::If:
        return "if";
    case TokenKind::Let:
        return "let";
    case TokenKind::While:
        return "while";
    case TokenKind::IntegerLiteral:
        return "integer literal";
    case TokenKind::Identifier:
        return "identifier";
    case TokenKind::Eof:
        return "end of file";
    case TokenKind::Error:
        return "invalid token";
    default:
        return "unknown token";
    }
}

} // namespace he::script
