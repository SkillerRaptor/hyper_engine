/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_script/parser.hpp"

#include <hyper_core/assertion.hpp>

namespace he::script {

std::unique_ptr<AstNode> Parser::parse() { return parse_translation_unit_declaration(); }

std::unique_ptr<Declaration> Parser::parse_declaration()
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

std::unique_ptr<Declaration> Parser::parse_function_declaration()
{
    if (!consume(TokenKind::Def)) {
        return nullptr;
    }

    const std::optional<std::string_view> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    if (!consume(TokenKind::LeftParenthesis)) {
        return nullptr;
    }

    std::vector<std::pair<std::string_view, std::unique_ptr<Expression>>> parameters;
    if (!match(TokenKind::RightParenthesis)) {
        while (true) {
            std::optional<std::string_view> parameter_identifier = parse_identifier();
            if (!parameter_identifier) {
                return nullptr;
            }

            if (!consume(TokenKind::Colon)) {
                return nullptr;
            }

            std::unique_ptr<Expression> parameter_type = parse_type_expression();
            if (!parameter_type) {
                return nullptr;
            }

            parameters.push_back(std::make_pair(parameter_identifier.value(), std::move(parameter_type)));

            if (!match(TokenKind::Comma)) {
                break;
            }

            consume(TokenKind::Comma);
        }
    }

    if (!consume(TokenKind::RightParenthesis)) {
        return nullptr;
    }

    std::unique_ptr<Expression> return_type = nullptr;
    if (match(TokenKind::RightArrow)) {
        consume(TokenKind::RightArrow);

        return_type = parse_type_expression();
        if (!return_type) {
            return nullptr;
        }
    }

    std::unique_ptr<Statement> body = parse_compound_statement();
    if (!body) {
        return nullptr;
    }

    return std::make_unique<FunctionDeclaration>(
        *identifier,
        std::move(parameters),
        std::move(return_type),
        std::move(body));
}

std::unique_ptr<Declaration> Parser::parse_translation_unit_declaration()
{
    std::vector<std::unique_ptr<Declaration>> declarations;

    while (!has_reached_end()) {
        const usize previous_index = m_current_token_index;

        if (std::unique_ptr<Declaration> declaration = parse_declaration()) {
            declarations.push_back(std::move(declaration));
        } else {
            synchronize_declaration();
        }

        if (m_current_token_index == previous_index && !has_reached_end()) {
            consume();
        }
    }

    return std::make_unique<TranslationUnitDeclaration>(std::move(declarations));
}

std::unique_ptr<Declaration> Parser::parse_variable_declaration()
{
    if (!consume(TokenKind::Let)) {
        return nullptr;
    }

    const std::optional<std::string_view> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    std::unique_ptr<Expression> type = nullptr;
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

    std::unique_ptr<Expression> initializer = parse_binary_expression(0);
    if (!initializer) {
        return nullptr;
    }

    if (!consume(TokenKind::Semicolon)) {
        return nullptr;
    }

    return std::make_unique<VariableDeclaration>(*identifier, std::move(type), std::move(initializer));
}

std::unique_ptr<Expression> Parser::parse_primary_expression()
{
    switch (current_token().kind) {
    case TokenKind::BooleanLiteral: {
        std::unique_ptr<Literal> literal = parse_boolean_literal();
        if (!literal) {
            return nullptr;
        }

        return std::make_unique<LiteralExpression>(std::move(literal));
    }
    case TokenKind::IntegerLiteral: {
        std::unique_ptr<Literal> literal = parse_integer_literal();
        if (!literal) {
            return nullptr;
        }

        return std::make_unique<LiteralExpression>(std::move(literal));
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

std::unique_ptr<Expression> Parser::parse_binary_expression(const u8 precedence)
{
    std::unique_ptr<Expression> left = parse_primary_expression();
    if (!left) {
        return nullptr;
    }

    while (true) {
        const std::optional<u8> current_precedence = get_operator_precedence(current_token().kind);

        if (!current_precedence.has_value() || current_precedence.value() <= precedence) {
            break;
        }

        const TokenKind operation_kind = consume().kind;

        const std::optional<BinaryOperation> operation = [&]() -> std::optional<BinaryOperation> {
            switch (operation_kind) {
            case TokenKind::Plus:
                return BinaryOperation::Addition;
            case TokenKind::Minus:
                return BinaryOperation::Subtraction;
            case TokenKind::Star:
                return BinaryOperation::Multiplication;
            case TokenKind::Slash:
                return BinaryOperation::Division;
            case TokenKind::EqualEqual:
                return BinaryOperation::Equal;
            case TokenKind::NotEqual:
                return BinaryOperation::NotEqual;
            case TokenKind::Less:
                return BinaryOperation::LessThan;
            case TokenKind::LessEqual:
                return BinaryOperation::LessThanOrEqual;
            case TokenKind::Greater:
                return BinaryOperation::GreaterThan;
            case TokenKind::GreaterEqual:
                return BinaryOperation::GreaterThanOrEqual;
            default:
                return std::nullopt;
            }
        }();

        if (!operation.has_value()) {
            return nullptr;
        }

        std::unique_ptr<Expression> right = parse_binary_expression(current_precedence.value());
        if (!right) {
            return nullptr;
        }

        left = std::make_unique<BinaryExpression>(operation.value(), std::move(left), std::move(right));
    }

    return left;
}

std::unique_ptr<Expression> Parser::parse_call_expression()
{
    const std::optional<std::string_view> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    if (!consume(TokenKind::LeftParenthesis)) {
        return nullptr;
    }

    std::vector<std::unique_ptr<Expression>> arguments;

    if (!match(TokenKind::RightParenthesis)) {
        while (true) {
            std::unique_ptr<Expression> argument = parse_binary_expression(0);
            if (!argument) {
                return nullptr;
            }

            arguments.push_back(std::move(argument));

            if (!match(TokenKind::Comma)) {
                break;
            }

            consume(TokenKind::Comma);
        }
    }

    if (!consume(TokenKind::RightParenthesis)) {
        return nullptr;
    }

    return std::make_unique<CallExpression>(*identifier, std::move(arguments));
}

std::unique_ptr<Expression> Parser::parse_type_expression()
{
    const std::optional<std::string_view> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    // TODO: Add generics

    return std::make_unique<TypeExpression>(*identifier);
}

std::unique_ptr<Expression> Parser::parse_variable_expression()
{
    const std::optional<std::string_view> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    return std::make_unique<VariableExpression>(*identifier);
}

std::unique_ptr<Literal> Parser::parse_boolean_literal()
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

    return std::make_unique<BooleanLiteral>(value);
}

std::unique_ptr<Literal> Parser::parse_integer_literal()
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

    return std::make_unique<IntegerLiteral>(value);
}

std::unique_ptr<Statement> Parser::parse_statement()
{
    switch (current_token().kind) {
    case TokenKind::If:
        return parse_if_statement();
    case TokenKind::Let: {
        std::unique_ptr<Declaration> declaration = parse_variable_declaration();
        if (!declaration) {
            return nullptr;
        }

        return std::make_unique<DeclarationStatement>(std::move(declaration));
    }
    case TokenKind::Return:
        return parse_return_statement();
    case TokenKind::While:
        return parse_while_statement();
    case TokenKind::Identifier: {
        switch (peek_token().kind) {
        case TokenKind::LeftParenthesis: {
            std::unique_ptr<Expression> expression = parse_call_expression();
            if (!expression) {
                return nullptr;
            }

            if (!consume(TokenKind::Semicolon)) {
                return nullptr;
            }

            return std::make_unique<ExpressionStatement>(std::move(expression));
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

std::unique_ptr<Statement> Parser::parse_assign_statement()
{
    const std::optional<std::string_view> identifier = parse_identifier();
    if (!identifier) {
        return nullptr;
    }

    if (!consume(TokenKind::Equal)) {
        return nullptr;
    }

    std::unique_ptr<Expression> value = parse_binary_expression(0);
    if (!value) {
        return nullptr;
    }

    if (!consume(TokenKind::Semicolon)) {
        return nullptr;
    }

    return std::make_unique<AssignStatement>(*identifier, std::move(value));
}

std::unique_ptr<Statement> Parser::parse_compound_statement()
{
    if (!consume(TokenKind::LeftBrace)) {
        return nullptr;
    }

    std::vector<std::unique_ptr<Statement>> statements;
    while (!has_reached_end() && !match(TokenKind::RightBrace)) {
        const usize previous_index = m_current_token_index;

        if (std::unique_ptr<Statement> statement = parse_statement()) {
            statements.push_back(std::move(statement));
        } else {
            synchronize_statement();
        }

        if (m_current_token_index == previous_index && !has_reached_end() && !match(TokenKind::RightBrace)) {
            consume();
        }
    }

    if (!consume(TokenKind::RightBrace)) {
        return nullptr;
    }

    return std::make_unique<CompoundStatement>(std::move(statements));
}

std::unique_ptr<Statement> Parser::parse_if_statement()
{
    if (!consume(TokenKind::If)) {
        return nullptr;
    }

    if (!consume(TokenKind::LeftParenthesis)) {
        return nullptr;
    }

    std::unique_ptr<Expression> condition = parse_binary_expression(0);
    if (!condition) {
        return nullptr;
    }

    if (!consume(TokenKind::RightParenthesis)) {
        return nullptr;
    }

    std::unique_ptr<Statement> then_body = parse_compound_statement();
    if (!then_body) {
        return nullptr;
    }

    std::unique_ptr<Statement> else_body = nullptr;
    if (match(TokenKind::Else)) {
        consume();

        else_body = parse_compound_statement();
        if (!else_body) {
            return nullptr;
        }
    }

    return std::make_unique<IfStatement>(std::move(condition), std::move(then_body), std::move(else_body));
}

std::unique_ptr<Statement> Parser::parse_return_statement()
{
    if (!consume(TokenKind::Return)) {
        return nullptr;
    }

    std::unique_ptr<Expression> value = nullptr;
    if (!match(TokenKind::Semicolon)) {
        value = parse_binary_expression(0);
        if (!value) {
            return nullptr;
        }
    }

    if (!consume(TokenKind::Semicolon)) {
        return nullptr;
    }

    return std::make_unique<ReturnStatement>(std::move(value));
}

std::unique_ptr<Statement> Parser::parse_while_statement()
{
    if (!consume(TokenKind::While)) {
        return nullptr;
    }

    if (!consume(TokenKind::LeftParenthesis)) {
        return nullptr;
    }

    std::unique_ptr<Expression> condition = parse_binary_expression(0);
    if (!condition) {
        return nullptr;
    }

    if (!consume(TokenKind::RightParenthesis)) {
        return nullptr;
    }

    std::unique_ptr<Statement> body = parse_compound_statement();
    if (!body) {
        return nullptr;
    }

    return std::make_unique<WhileStatement>(std::move(condition), std::move(body));
}

std::optional<std::string_view> Parser::parse_identifier()
{
    const std::optional<Token> identifier = consume(TokenKind::Identifier);
    if (!identifier) {
        return std::nullopt;
    }

    return identifier->lexeme;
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
