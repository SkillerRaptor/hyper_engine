/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_script/debug.hpp"

#include <ostream>

#include <hyper_core/assertion.hpp>
#include <hyper_core/logger.hpp>

namespace he::script {

std::string span_to_string(const Span &span)
{
    return fmt::format(
        "Span {{ source_id: {}, start_offset: {}, end_offset: {} }}",
        span.source_id,
        span.start_offset,
        span.end_offset);
}

std::string_view token_kind_to_string(const TokenKind kind)
{
    switch (kind) {
    case TokenKind::LeftBrace:
        return "LeftBrace";
    case TokenKind::RightBrace:
        return "RightBrace";
    case TokenKind::LeftParenthesis:
        return "LeftParenthesis";
    case TokenKind::RightParenthesis:
        return "RightParenthesis";
    case TokenKind::Colon:
        return "Colon";
    case TokenKind::Comma:
        return "Comma";
    case TokenKind::Semicolon:
        return "Semicolon";
    case TokenKind::Plus:
        return "Plus";
    case TokenKind::Minus:
        return "Minus";
    case TokenKind::Star:
        return "Star";
    case TokenKind::Slash:
        return "Slash";
    case TokenKind::Equal:
        return "Equal";
    case TokenKind::EqualEqual:
        return "EqualEqual";
    case TokenKind::NotEqual:
        return "NotEqual";
    case TokenKind::Less:
        return "Less";
    case TokenKind::LessEqual:
        return "LessEqual";
    case TokenKind::Greater:
        return "Greater";
    case TokenKind::GreaterEqual:
        return "GreaterEqual";
    case TokenKind::Def:
        return "Def";
    case TokenKind::Else:
        return "Else";
    case TokenKind::If:
        return "If";
    case TokenKind::Let:
        return "Let";
    case TokenKind::While:
        return "While";
    case TokenKind::Bool:
        return "Bool";
    case TokenKind::I8:
        return "I8";
    case TokenKind::I16:
        return "I16";
    case TokenKind::I32:
        return "I32";
    case TokenKind::I64:
        return "I64";
    case TokenKind::U8:
        return "U8";
    case TokenKind::U16:
        return "U16";
    case TokenKind::U32:
        return "U32";
    case TokenKind::U64:
        return "U64";
    case TokenKind::F32:
        return "F32";
    case TokenKind::F64:
        return "F64";
    case TokenKind::Void:
        return "Void";
    case TokenKind::IntegerLiteral:
        return "IntegerLiteral";
    case TokenKind::Identifier:
        return "Identifier";
    case TokenKind::Eof:
        return "Eof";
    case TokenKind::Error:
        return "Error";
    default:
        return "Unknown";
    }
}

std::string token_to_string(const Token &token)
{
    return fmt::format(
        "Token {{ kind: {}, lexeme: {}, span: {} }}",
        token_kind_to_string(token.kind),
        fmt::format("{:?}", token.lexeme),
        span_to_string(token.span));
}

void dump_tokens(const std::span<const Token> tokens)
{
    if (tokens.empty()) {
        return;
    }

    for (usize i = 0; i < tokens.size() - 1; ++i) {
        HE_INFO("|- {}", token_to_string(tokens[i]));
    }

    HE_INFO("`- {}", token_to_string(tokens.back()));
}

static void dump_node(const AstNode &node, const std::string &prefix, const bool is_last, const bool is_root = false)
{
    const std::string connector = is_root ? "" : (is_last ? "`- " : "|- ");
    const std::string child_prefix = prefix + (is_root ? "" : (is_last ? "   " : "|  "));

    switch (node.kind) {
    case AstNodeKind::FunctionDeclaration: {
        const FunctionDeclaration &declaration = static_cast<const FunctionDeclaration &>(node);
        HE_INFO("{}{}FunctionDeclaration {{ identifier: {} }}", prefix, connector, declaration.identifier);
        dump_node(*declaration.body, child_prefix, true);
        break;
    }
    case AstNodeKind::TranslationUnitDeclaration: {
        const TranslationUnitDeclaration &declaration = static_cast<const TranslationUnitDeclaration &>(node);
        HE_INFO("{}{}TranslationUnitDeclaration", prefix, connector);
        if (declaration.declarations.empty()) {
            break;
        }
        for (usize i = 0; i < declaration.declarations.size() - 1; ++i) {
            dump_node(*declaration.declarations[i], child_prefix, false);
        }
        dump_node(*declaration.declarations.back(), child_prefix, true);
        break;
    }
    case AstNodeKind::VariableDeclaration: {
        const VariableDeclaration &declaration = static_cast<const VariableDeclaration &>(node);
        HE_INFO("{}{}VariableDeclaration {{ identifier: {} }}", prefix, connector, declaration.identifier);
        dump_node(*declaration.initializer, child_prefix, true);
        break;
    }
    case AstNodeKind::BinaryExpression: {
        const BinaryExpression &expression = static_cast<const BinaryExpression &>(node);
        const std::string_view operation = [&]() {
            switch (expression.operation) {
            case BinaryOperation::Addition:
                return "Addition";
            case BinaryOperation::Subtraction:
                return "Subtraction";
            case BinaryOperation::Multiplication:
                return "Multiplication";
            case BinaryOperation::Division:
                return "Division";
            case BinaryOperation::Equal:
                return "Equal";
            case BinaryOperation::NotEqual:
                return "NotEqual";
            case BinaryOperation::LessThan:
                return "LessThan";
            case BinaryOperation::LessThanOrEqual:
                return "LessThanOrEqual";
            case BinaryOperation::GreaterThan:
                return "GreaterThan";
            case BinaryOperation::GreaterThanOrEqual:
                return "GreaterThanOrEqual";
            default:
                HE_UNREACHABLE();
            }
        }();
        HE_INFO("{}{}BinaryExpression {{ operation: {} }}", prefix, connector, operation);
        dump_node(*expression.left, child_prefix, false);
        dump_node(*expression.right, child_prefix, true);
        break;
    }
    case AstNodeKind::CallExpression: {
        const CallExpression &expression = static_cast<const CallExpression &>(node);
        HE_INFO("{}{}CallExpression {{ identifier: {} }}", prefix, connector, expression.identifier);
        if (expression.arguments.empty()) {
            break;
        }
        for (usize i = 0; i < expression.arguments.size() - 1; ++i) {
            dump_node(*expression.arguments[i], child_prefix, false);
        }
        dump_node(*expression.arguments.back(), child_prefix, true);
        break;
    }
    case AstNodeKind::LiteralExpression: {
        const LiteralExpression &expression = static_cast<const LiteralExpression &>(node);
        HE_INFO("{}{}LiteralExpression", prefix, connector);
        dump_node(*expression.literal, child_prefix, true);
        break;
    }
    case AstNodeKind::VariableExpression: {
        const VariableExpression &expression = static_cast<const VariableExpression &>(node);
        HE_INFO("{}{}VariableExpression {{ identifier: {} }}", prefix, connector, expression.identifier);
        break;
    }
    case AstNodeKind::IntegerLiteral: {
        const IntegerLiteral &literal = static_cast<const IntegerLiteral &>(node);
        HE_INFO("{}{}IntegerLiteral {{ value: {} }}", prefix, connector, literal.value);
        break;
    }
    case AstNodeKind::AssignStatement: {
        const AssignStatement &statement = static_cast<const AssignStatement &>(node);
        HE_INFO("{}{}AssignStatement {{ identifier: {} }}", prefix, connector, statement.identifier);
        dump_node(*statement.value, child_prefix, true);
        break;
    }
    case AstNodeKind::CompoundStatement: {
        const CompoundStatement &statement = static_cast<const CompoundStatement &>(node);
        HE_INFO("{}{}CompoundStatement", prefix, connector);
        if (statement.statements.empty()) {
            break;
        }
        for (usize i = 0; i < statement.statements.size() - 1; ++i) {
            dump_node(*statement.statements[i], child_prefix, false);
        }
        dump_node(*statement.statements.back(), child_prefix, true);
        break;
    }
    case AstNodeKind::DeclarationStatement: {
        const DeclarationStatement &statement = static_cast<const DeclarationStatement &>(node);
        HE_INFO("{}{}DeclarationStatement", prefix, connector);
        dump_node(*statement.declaration, child_prefix, true);
        break;
    }
    case AstNodeKind::ExpressionStatement: {
        const ExpressionStatement &statement = static_cast<const ExpressionStatement &>(node);
        HE_INFO("{}{}ExpressionStatement", prefix, connector);
        dump_node(*statement.expression, child_prefix, true);
        break;
    }
    case AstNodeKind::IfStatement: {
        const IfStatement &statement = static_cast<const IfStatement &>(node);
        HE_INFO("{}{}IfStatement", prefix, connector);
        dump_node(*statement.condition, child_prefix, false);
        dump_node(*statement.then_body, child_prefix, statement.else_body == nullptr);
        if (statement.else_body) {
            dump_node(*statement.else_body, child_prefix, true);
        }
        break;
    }
    case AstNodeKind::WhileStatement: {
        const WhileStatement &statement = static_cast<const WhileStatement &>(node);
        HE_INFO("{}{}WhileStatement", prefix, connector);
        dump_node(*statement.condition, child_prefix, false);
        dump_node(*statement.body, child_prefix, true);
        break;
    }
    default:
        HE_PANIC("Encountered an unexpected node while dumping");
    }
}

void dump_ast(const AstNode &node) { dump_node(node, "", true, true); }

} // namespace he::script
