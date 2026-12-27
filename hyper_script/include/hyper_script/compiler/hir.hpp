/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <hyper_core/assertion.hpp>

#include "hyper_script/compiler/diagnostics.hpp"
#include "hyper_script/compiler/symbol.hpp"
#include "hyper_script/compiler/type.hpp"

namespace he::script::hir {

enum struct NodeKind : u8 {
    Unknown = 0,

    FunctionDeclaration,
    TranslationUnitDeclaration,
    VariableDeclaration,

    BinaryExpression,
    CallExpression,
    LiteralExpression,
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
    TypeId type = s_invalid_type_id;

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

struct FunctionDeclaration : Declaration {
    SymbolId symbol;
    std::vector<SymbolId> parameters;
    std::unique_ptr<Statement> body;

    explicit FunctionDeclaration(
        const Span &span, const SymbolId symbol, std::vector<SymbolId> parameters, std::unique_ptr<Statement> body)
        : Declaration(NodeKind::FunctionDeclaration, span)
        , symbol(symbol)
        , parameters(std::move(parameters))
        , body(std::move(body))
    {
        HE_ASSERT(this->symbol != s_invalid_symbol_id);
        HE_ASSERT(this->body != nullptr);
    }
};

struct TranslationUnitDeclaration : Declaration {
    std::vector<std::unique_ptr<hir::Declaration>> declarations;

    explicit TranslationUnitDeclaration(const Span &span, std::vector<std::unique_ptr<Declaration>> declarations)
        : Declaration(NodeKind::TranslationUnitDeclaration, span)
        , declarations(std::move(declarations))
    {
    }
};

struct VariableDeclaration : Declaration {
    SymbolId symbol;
    TypeId type;
    std::unique_ptr<Expression> initializer;

    explicit VariableDeclaration(
        const Span &span, const SymbolId symbol, const TypeId type, std::unique_ptr<Expression> initializer)
        : Declaration(NodeKind::VariableDeclaration, span)
        , symbol(symbol)
        , type(type)
        , initializer(std::move(initializer))
    {
        HE_ASSERT(this->symbol != s_invalid_symbol_id);
        HE_ASSERT(this->type != s_invalid_type_id);
        HE_ASSERT(this->initializer != nullptr);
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
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;

    BinaryExpression(
        const Span &span,
        const BinaryOperation operation,
        std::unique_ptr<Expression> left,
        std::unique_ptr<Expression> right,
        const TypeId type)
        : Expression(NodeKind::BinaryExpression, span)
        , operation(operation)
        , left(std::move(left))
        , right(std::move(right))
    {
        HE_ASSERT(this->left != nullptr);
        HE_ASSERT(this->right != nullptr);
        HE_ASSERT(type != s_invalid_type_id);
        this->type = type;
    }
};

struct CallExpression : Expression {
    SymbolId function;
    std::vector<std::unique_ptr<Expression>> arguments;

    CallExpression(
        const Span &span,
        const SymbolId function,
        std::vector<std::unique_ptr<Expression>> arguments,
        const TypeId type)
        : Expression(NodeKind::CallExpression, span)
        , function(function)
        , arguments(std::move(arguments))
    {
        HE_ASSERT(this->function != s_invalid_symbol_id);
        HE_ASSERT(type != s_invalid_type_id);
        this->type = type;
    }
};

struct LiteralExpression : Expression {
    std::unique_ptr<Literal> literal;

    explicit LiteralExpression(std::unique_ptr<Literal> literal, const TypeId type)
        : Expression(NodeKind::LiteralExpression, literal->span)
        , literal(std::move(literal))
    {
        HE_ASSERT(this->literal != nullptr);
        HE_ASSERT(type != s_invalid_type_id);

        this->type = type;
    }
};

struct VariableExpression : Expression {
    SymbolId symbol;

    explicit VariableExpression(const Span &span, const SymbolId symbol, const TypeId type)
        : Expression(NodeKind::VariableExpression, span)
        , symbol(symbol)
    {
        HE_ASSERT(this->symbol != s_invalid_symbol_id);
        HE_ASSERT(type != s_invalid_type_id);
        this->type = type;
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
    SymbolId symbol;
    std::unique_ptr<Expression> value;

    explicit AssignStatement(const Span &span, const SymbolId symbol, std::unique_ptr<Expression> value)
        : Statement(NodeKind::AssignStatement, span)
        , symbol(symbol)
        , value(std::move(value))
    {
        HE_ASSERT(this->symbol != s_invalid_symbol_id);
        HE_ASSERT(this->value != nullptr);
    }
};

struct CompoundStatement : Statement {
    std::vector<std::unique_ptr<Statement>> statements;

    explicit CompoundStatement(const Span &span, std::vector<std::unique_ptr<Statement>> statements)
        : Statement(NodeKind::CompoundStatement, span)
        , statements(std::move(statements))
    {
    }
};

struct DeclarationStatement : Statement {
    std::unique_ptr<Declaration> declaration;

    explicit DeclarationStatement(std::unique_ptr<Declaration> declaration)
        : Statement(NodeKind::DeclarationStatement, declaration->span)
        , declaration(std::move(declaration))
    {
        HE_ASSERT(this->declaration != nullptr);
    }
};

struct ExpressionStatement : Statement {
    std::unique_ptr<Expression> expression;

    explicit ExpressionStatement(std::unique_ptr<Expression> expression)
        : Statement(NodeKind::ExpressionStatement, expression->span)
        , expression(std::move(expression))
    {
        HE_ASSERT(this->expression != nullptr);
    }
};

struct IfStatement : Statement {
    std::unique_ptr<Expression> condition;
    std::unique_ptr<Statement> then_body;
    std::unique_ptr<Statement> else_body;

    explicit IfStatement(
        const Span &span,
        std::unique_ptr<Expression> condition,
        std::unique_ptr<Statement> then_body,
        std::unique_ptr<Statement> else_body)
        : Statement(NodeKind::IfStatement, span)
        , condition(std::move(condition))
        , then_body(std::move(then_body))
        , else_body(std::move(else_body))
    {
        HE_ASSERT(this->condition != nullptr);
        HE_ASSERT(this->then_body != nullptr);
    }
};

struct ReturnStatement : Statement {
    std::unique_ptr<Expression> value;

    explicit ReturnStatement(const Span &span, std::unique_ptr<Expression> value)
        : Statement(NodeKind::ReturnStatement, span)
        , value(std::move(value))
    {
    }
};

struct WhileStatement : Statement {
    std::unique_ptr<Expression> condition;
    std::unique_ptr<Statement> body;

    explicit WhileStatement(const Span &span, std::unique_ptr<Expression> condition, std::unique_ptr<Statement> body)
        : Statement(NodeKind::WhileStatement, span)
        , condition(std::move(condition))
        , body(std::move(body))
    {
        HE_ASSERT(this->condition != nullptr);
        HE_ASSERT(this->body != nullptr);
    }
};

} // namespace he::script::hir
