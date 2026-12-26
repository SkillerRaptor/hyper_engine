/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <memory>
#include <unordered_map>

#include "hyper_script/ast.hpp"
#include "hyper_script/diagnostics.hpp"

namespace he::script {

using SymbolId = u32;
static constexpr SymbolId s_invalid_symbol_id = std::numeric_limits<SymbolId>::max();

using TypeId = u32;
static constexpr TypeId s_invalid_type_id = std::numeric_limits<TypeId>::max();

enum class TypeKind {
    Error,
    Void,
    Bool,
    I8,
    I16,
    I32,
    I64,
    U8,
    U16,
    U32,
    U64,
    Function,
};

struct FunctionType {
    std::vector<TypeId> parameter_types;
    TypeId return_type = s_invalid_type_id;
};

struct Type {
    TypeKind kind;
    std::optional<FunctionType> function_type;
};

class TypeContext {
public:
    TypeContext();

    TypeId create(const Type &);
    TypeId get_builtin(TypeKind) const;

    const Type &get(TypeId) const;
    Type &get_mut(TypeId);

    TypeId error_type() const { return get_builtin(TypeKind::Error); }

private:
    std::vector<Type> m_types;
};

enum class SymbolKind {
    Function,
    Parameter,
    Variable,
};

struct Symbol {
    ast::Identifier identifier;
    SymbolKind kind;
    TypeId type = s_invalid_type_id;
};

class SymbolTable {
public:
    SymbolId create(const Symbol &);

    const Symbol &get(SymbolId) const;
    Symbol &get_mut(SymbolId);

private:
    std::vector<Symbol> m_symbols;
};

class Scope {
public:
    explicit Scope(Scope *parent = nullptr)
        : m_parent(parent)
    {
    }

    bool declare_symbol(const ast::Identifier &, SymbolId);

    std::optional<SymbolId> lookup_local(const ast::Identifier &) const;
    std::optional<SymbolId> lookup(const ast::Identifier &) const;

private:
    Scope *m_parent;
    std::unordered_map<std::string_view, SymbolId> m_symbols;
};

class ScopeGuard {
public:
    ScopeGuard(Scope *&current, Scope &scope)
        : m_current(current)
        , m_previous(current)
    {
        current = &scope;
    }

    ~ScopeGuard() { m_current = m_previous; }

    ScopeGuard(const ScopeGuard &) = delete;
    ScopeGuard &operator=(const ScopeGuard &) = delete;

private:
    Scope *&m_current;
    Scope *m_previous;
};

namespace hir {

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

} // namespace hir

struct SemanticResult {
    SymbolTable symbol_table;
    TypeContext type_context;
    hir::TranslationUnitDeclaration hir;
};

class SemanticAnalyzer {
public:
    // TODO: Add support for modules/multiple files
    explicit SemanticAnalyzer(DiagnosticEngine &diagnostics, const ast::Node &ast)
        : m_diagnostics(diagnostics)
        , m_ast(ast)
    {
        HE_ASSERT(m_ast.kind == ast::NodeKind::TranslationUnitDeclaration);

        m_current_scope = &m_global_scope;
    }

    SemanticResult analyze();

private:
    void collect_top_level_declarations(const ast::TranslationUnitDeclaration &);
    void resolve_function_signatures(const ast::TranslationUnitDeclaration &);

    hir::TranslationUnitDeclaration analyze_translation_unit(const ast::TranslationUnitDeclaration &);
    std::unique_ptr<hir::Declaration> analyze_function(const ast::FunctionDeclaration &);

    std::unique_ptr<hir::Statement> analyze_statement(const ast::Statement &);
    std::unique_ptr<hir::Expression> analyze_expression(const ast::Expression &);

    TypeId resolve_type(const ast::Expression &) const;

    bool is_error_type(TypeId) const;

    static bool is_integer_type(TypeKind);
    static bool is_comparison_operation(ast::BinaryOperation);
    static bool is_relational_operation(ast::BinaryOperation);

private:
    DiagnosticEngine &m_diagnostics;
    const ast::Node &m_ast;

    SymbolTable m_symbol_table;
    TypeContext m_type_context;

    Scope m_global_scope;
    Scope *m_current_scope = nullptr;

    TypeId m_current_return_type = s_invalid_type_id;
};

} // namespace he::script
