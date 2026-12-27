/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <memory>
#include <unordered_map>

#include "hyper_script/compiler/ast.hpp"
#include "hyper_script/compiler/diagnostics.hpp"
#include "hyper_script/compiler/hir.hpp"
#include "hyper_script/compiler/symbol.hpp"
#include "hyper_script/compiler/type.hpp"

namespace he::script {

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
    std::unique_ptr<hir::Statement> analyze_assign_statement(const ast::AssignStatement &);
    std::unique_ptr<hir::Statement> analyze_compound_statement(const ast::CompoundStatement &);
    std::unique_ptr<hir::Statement> analyze_declaration_statement(const ast::DeclarationStatement &);
    std::unique_ptr<hir::Statement> analyze_expression_statement(const ast::ExpressionStatement &);
    std::unique_ptr<hir::Statement> analyze_if_statement(const ast::IfStatement &);
    std::unique_ptr<hir::Statement> analyze_return_statement(const ast::ReturnStatement &);
    std::unique_ptr<hir::Statement> analyze_while_statement(const ast::WhileStatement &);

    std::unique_ptr<hir::Expression> analyze_expression(const ast::Expression &);
    std::unique_ptr<hir::Expression> analyze_binary_expression(const ast::BinaryExpression &);
    std::unique_ptr<hir::Expression> analyze_call_expression(const ast::CallExpression &);
    std::unique_ptr<hir::Expression> analyze_literal_expression(const ast::LiteralExpression &);
    std::unique_ptr<hir::Expression> analyze_variable_expression(const ast::VariableExpression &);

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
