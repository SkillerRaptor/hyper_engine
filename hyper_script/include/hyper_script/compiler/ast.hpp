/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string_view>
#include <vector>

#include <hyper_core/assertion.hpp>
#include <hyper_core/own_ptr.hpp>
#include <hyper_core/types.hpp>

#include "hyper_script/compiler/diagnostics.hpp"

namespace he::script::ast {

enum struct NodeKind : u8 {
    Unknown = 0,

    FunctionDeclaration,
    TranslationUnitDeclaration,
    VariableDeclaration,

    BinaryExpression,
    CallExpression,
    LiteralExpression,
    TypeExpression,
    VariableExpression,

    BooleanLiteral,
    IntegerLiteral,

    AssignStatement,
    CompoundStatement,
    DeclarationStatement,
    ExpressionStatement,
    IfStatement,
    ReturnStatement,
    WhileStatement,
};

struct Node {
    NodeKind kind = NodeKind::Unknown;
    Span span;

    explicit Node(const NodeKind kind, const Span &span)
        : kind(kind)
        , span(span)
    {
    }

    virtual ~Node() = default;
};

struct Declaration : Node {
    explicit Declaration(const NodeKind kind, const Span &span)
        : Node(kind, span)
    {
    }
};

struct Expression : Node {
    explicit Expression(const NodeKind kind, const Span &span)
        : Node(kind, span)
    {
    }
};

struct Literal : Node {
    explicit Literal(const NodeKind kind, const Span &span)
        : Node(kind, span)
    {
    }
};

struct Statement : Node {
    explicit Statement(const NodeKind kind, const Span &span)
        : Node(kind, span)
    {
    }
};

struct Identifier {
    std::string_view value;
    Span span;
};

struct Parameter {
    Identifier identifier;
    core::NonNullOwnPtr<Expression> type;
};

struct FunctionDeclaration : Declaration {
    Identifier identifier;
    std::vector<Parameter> parameters;
    core::OwnPtr<Expression> return_type;
    core::NonNullOwnPtr<Statement> body;

    explicit FunctionDeclaration(
        const Span &span,
        const Identifier &identifier,
        std::vector<Parameter> parameters,
        core::OwnPtr<Expression> return_type,
        core::NonNullOwnPtr<Statement> body)
        : Declaration(NodeKind::FunctionDeclaration, span)
        , identifier(identifier)
        , parameters(std::move(parameters))
        , return_type(std::move(return_type))
        , body(std::move(body))
    {
    }
};

struct TranslationUnitDeclaration : Declaration {
    std::vector<core::NonNullOwnPtr<Declaration>> declarations;

    explicit TranslationUnitDeclaration(const Span &span, std::vector<core::NonNullOwnPtr<Declaration>> declarations)
        : Declaration(NodeKind::TranslationUnitDeclaration, span)
        , declarations(std::move(declarations))
    {
    }
};

struct VariableDeclaration : Declaration {
    Identifier identifier;
    core::OwnPtr<Expression> type;
    core::NonNullOwnPtr<Expression> initializer;

    explicit VariableDeclaration(
        const Span &span,
        const Identifier &identifier,
        core::OwnPtr<Expression> type,
        core::NonNullOwnPtr<Expression> initializer)
        : Declaration(NodeKind::VariableDeclaration, span)
        , identifier(identifier)
        , type(std::move(type))
        , initializer(std::move(initializer))
    {
    }
};

enum struct BinaryOperation : u8 {
    Addition,
    Subtraction,
    Multiplication,
    Division,
    Equal,
    NotEqual,
    LessThan,
    LessThanOrEqual,
    GreaterThan,
    GreaterThanOrEqual,
};

struct BinaryExpression final : Expression {
    BinaryOperation operation;
    core::NonNullOwnPtr<Expression> left;
    core::NonNullOwnPtr<Expression> right;

    BinaryExpression(
        const Span &span,
        const BinaryOperation operation,
        core::NonNullOwnPtr<Expression> left,
        core::NonNullOwnPtr<Expression> right)
        : Expression(NodeKind::BinaryExpression, span)
        , operation(operation)
        , left(std::move(left))
        , right(std::move(right))
    {
    }
};

struct CallExpression : Expression {
    Identifier identifier;
    std::vector<core::NonNullOwnPtr<Expression>> arguments;

    CallExpression(
        const Span &span, const Identifier &identifier, std::vector<core::NonNullOwnPtr<Expression>> arguments)
        : Expression(NodeKind::CallExpression, span)
        , identifier(identifier)
        , arguments(std::move(arguments))
    {
    }
};

struct LiteralExpression : Expression {
    core::NonNullOwnPtr<Literal> literal;

    explicit LiteralExpression(core::NonNullOwnPtr<Literal> literal)
        : Expression(NodeKind::LiteralExpression, literal->span)
        , literal(std::move(literal))
    {
    }
};

struct TypeExpression : Expression {
    Identifier identifier;

    explicit TypeExpression(const Identifier &identifier)
        : Expression(NodeKind::TypeExpression, identifier.span)
        , identifier(identifier)
    {
    }
};

struct VariableExpression : Expression {
    Identifier identifier;

    explicit VariableExpression(const Identifier &identifier)
        : Expression(NodeKind::VariableExpression, identifier.span)
        , identifier(identifier)
    {
    }
};

struct BooleanLiteral : Literal {
    bool value;

    explicit BooleanLiteral(const Span &span, const bool value)
        : Literal(NodeKind::BooleanLiteral, span)
        , value(value)
    {
    }
};

struct IntegerLiteral : Literal {
    u32 value;

    explicit IntegerLiteral(const Span &span, const u32 value)
        : Literal(NodeKind::IntegerLiteral, span)
        , value(value)
    {
    }
};

struct AssignStatement : Statement {
    Identifier identifier;
    core::NonNullOwnPtr<Expression> value;

    explicit AssignStatement(const Span &span, const Identifier &identifier, core::NonNullOwnPtr<Expression> value)
        : Statement(NodeKind::AssignStatement, span)
        , identifier(identifier)
        , value(std::move(value))
    {
    }
};

struct CompoundStatement : Statement {
    std::vector<core::NonNullOwnPtr<Statement>> statements;

    explicit CompoundStatement(const Span &span, std::vector<core::NonNullOwnPtr<Statement>> statements)
        : Statement(NodeKind::CompoundStatement, span)
        , statements(std::move(statements))
    {
    }
};

struct DeclarationStatement : Statement {
    core::NonNullOwnPtr<Declaration> declaration;

    explicit DeclarationStatement(core::NonNullOwnPtr<Declaration> declaration)
        : Statement(NodeKind::DeclarationStatement, declaration->span)
        , declaration(std::move(declaration))
    {
    }
};

struct ExpressionStatement : Statement {
    core::NonNullOwnPtr<Expression> expression;

    explicit ExpressionStatement(core::NonNullOwnPtr<Expression> expression)
        : Statement(NodeKind::ExpressionStatement, expression->span)
        , expression(std::move(expression))
    {
    }
};

struct IfStatement : Statement {
    core::NonNullOwnPtr<Expression> condition;
    core::NonNullOwnPtr<Statement> then_body;
    core::OwnPtr<Statement> else_body;

    explicit IfStatement(
        const Span &span,
        core::NonNullOwnPtr<Expression> condition,
        core::NonNullOwnPtr<Statement> then_body,
        core::OwnPtr<Statement> else_body)
        : Statement(NodeKind::IfStatement, span)
        , condition(std::move(condition))
        , then_body(std::move(then_body))
        , else_body(std::move(else_body))
    {
    }
};

struct ReturnStatement : Statement {
    core::OwnPtr<Expression> value;

    explicit ReturnStatement(const Span &span, core::OwnPtr<Expression> value)
        : Statement(NodeKind::ReturnStatement, span)
        , value(std::move(value))
    {
    }
};

struct WhileStatement : Statement {
    core::NonNullOwnPtr<Expression> condition;
    core::NonNullOwnPtr<Statement> body;

    explicit WhileStatement(
        const Span &span, core::NonNullOwnPtr<Expression> condition, core::NonNullOwnPtr<Statement> body)
        : Statement(NodeKind::WhileStatement, span)
        , condition(std::move(condition))
        , body(std::move(body))
    {
    }
};

} // namespace he::script::ast
