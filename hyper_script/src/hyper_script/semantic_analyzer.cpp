/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_script/semantic_analyzer.hpp"

#include <hyper_core/logger.hpp>

namespace he::script {

TypeContext::TypeContext()
{
    m_types = {
        { .kind = TypeKind::Error }, { .kind = TypeKind::Void }, { .kind = TypeKind::Bool }, { .kind = TypeKind::I8 },
        { .kind = TypeKind::I16 },   { .kind = TypeKind::I32 },  { .kind = TypeKind::I64 },  { .kind = TypeKind::U8 },
        { .kind = TypeKind::U16 },   { .kind = TypeKind::U32 },  { .kind = TypeKind::U64 },
    };
}

TypeId TypeContext::create(const Type &type)
{
    const TypeId id = static_cast<TypeId>(m_types.size());
    m_types.emplace_back(type);
    return id;
}

TypeId TypeContext::get_builtin(const TypeKind kind) const
{
    switch (kind) {
    case TypeKind::Error:
        return 0;
    case TypeKind::Void:
        return 1;
    case TypeKind::Bool:
        return 2;
    case TypeKind::I8:
        return 3;
    case TypeKind::I16:
        return 4;
    case TypeKind::I32:
        return 5;
    case TypeKind::I64:
        return 6;
    case TypeKind::U8:
        return 7;
    case TypeKind::U16:
        return 8;
    case TypeKind::U32:
        return 9;
    case TypeKind::U64:
        return 10;
    default:
        break;
    }

    HE_PANIC();
}

const Type &TypeContext::get(const TypeId id) const
{
    HE_ASSERT(id < m_types.size());
    return m_types[id];
}

Type &TypeContext::get_mut(const TypeId id)
{
    HE_ASSERT(id < m_types.size());
    return m_types[id];
}

SymbolId SymbolTable::create(const Symbol &symbol)
{
    const SymbolId id = static_cast<SymbolId>(m_symbols.size());
    m_symbols.emplace_back(symbol);
    return id;
}

const Symbol &SymbolTable::get(const SymbolId id) const
{
    HE_ASSERT(id < m_symbols.size());
    return m_symbols[id];
}

Symbol &SymbolTable::get_mut(const SymbolId id)
{
    HE_ASSERT(id < m_symbols.size());
    return m_symbols[id];
}

bool Scope::declare_symbol(const ast::Identifier &identifier, const SymbolId id)
{
    return m_symbols.emplace(identifier.value, id).second;
}

std::optional<SymbolId> Scope::lookup_local(const ast::Identifier &identifier) const
{
    const auto it = m_symbols.find(identifier.value);
    if (it != m_symbols.end()) {
        return it->second;
    }

    return std::nullopt;
}

std::optional<SymbolId> Scope::lookup(const ast::Identifier &identifier) const
{
    const auto it = m_symbols.find(identifier.value);
    if (it != m_symbols.end()) {
        return it->second;
    }

    if (m_parent != nullptr) {
        return m_parent->lookup(identifier);
    }

    return std::nullopt;
}

SemanticResult SemanticAnalyzer::analyze()
{
    const ast::TranslationUnitDeclaration &translation_unit
        = static_cast<const ast::TranslationUnitDeclaration &>(m_ast);

    collect_top_level_declarations(translation_unit);
    // TODO: Resolve all type declarations
    resolve_function_signatures(translation_unit);

    return SemanticResult {
        .symbol_table = m_symbol_table,
        .type_context = m_type_context,
        .hir = analyze_translation_unit(translation_unit),
    };
}

void SemanticAnalyzer::collect_top_level_declarations(const ast::TranslationUnitDeclaration &translation_unit)
{
    for (const std::unique_ptr<ast::Declaration> &declaration : translation_unit.declarations) {
        switch (declaration->kind) {
        case ast::NodeKind::FunctionDeclaration: {
            const ast::FunctionDeclaration &function = static_cast<const ast::FunctionDeclaration &>(*declaration);

            // TODO: Check that identifier does not clash with built-in types

            if (const std::optional<SymbolId> previous_symbol_id = m_global_scope.lookup_local(function.identifier)) {
                const Symbol &previous_symbol = m_symbol_table.get(previous_symbol_id.value());
                m_diagnostics
                    .emit_error(fmt::format("the name '{}' is defined multiple times", function.identifier.value))
                    .with_label(previous_symbol.identifier.span, "previous definition here", LabelStyle::Secondary)
                    .with_label(function.identifier.span, "redefined here", LabelStyle::Primary);
                continue;
            }

            const SymbolId symbol_id = m_symbol_table.create(
                {
                    .identifier = function.identifier,
                    .kind = SymbolKind::Function,
                    .type = s_invalid_type_id,
                });

            const bool inserted = m_global_scope.declare_symbol(function.identifier, symbol_id);
            HE_ASSERT(inserted);
            break;
        }
        default:
            m_diagnostics.emit_error("unsupported top-level declaration")
                .with_label(declaration->span, "unsupported declaration", LabelStyle::Primary);
            break;
        }
    }
}

void SemanticAnalyzer::resolve_function_signatures(const ast::TranslationUnitDeclaration &translation_unit)
{
    for (const std::unique_ptr<ast::Declaration> &declaration : translation_unit.declarations) {
        if (declaration->kind != ast::NodeKind::FunctionDeclaration) {
            continue;
        }

        // NOTE: This does not handle duplicate definitions, maybe keep a list with duplicates and skip them or stop
        // compilation after finding duplicates
        const ast::FunctionDeclaration &function = static_cast<const ast::FunctionDeclaration &>(*declaration);
        const std::optional<SymbolId> symbol_id = m_global_scope.lookup_local(function.identifier);
        HE_ASSERT(symbol_id.has_value());

        std::vector<TypeId> parameter_types;
        for (const ast::Parameter &parameter : function.parameters) {
            HE_ASSERT(parameter.type != nullptr);
            parameter_types.push_back(resolve_type(*parameter.type));
        }

        const FunctionType function_type = {
            .parameter_types = parameter_types,
            .return_type = function.return_type != nullptr ? resolve_type(*function.return_type)
                                                           : m_type_context.get_builtin(TypeKind::Void),
        };

        const TypeId type_id = m_type_context.create(
            {
                .kind = TypeKind::Function,
                .function_type = function_type,
            });

        m_symbol_table.get_mut(symbol_id.value()).type = type_id;
    }
}

hir::TranslationUnitDeclaration
    SemanticAnalyzer::analyze_translation_unit(const ast::TranslationUnitDeclaration &translation_unit)
{
    std::vector<std::unique_ptr<hir::Declaration>> declarations;

    for (const std::unique_ptr<ast::Declaration> &declaration : translation_unit.declarations) {
        switch (declaration->kind) {
        case ast::NodeKind::FunctionDeclaration: {
            const ast::FunctionDeclaration &function = static_cast<const ast::FunctionDeclaration &>(*declaration);
            const std::optional<SymbolId> symbol_id = m_global_scope.lookup_local(function.identifier);
            HE_ASSERT(symbol_id.has_value());

            std::unique_ptr<hir::Declaration> hir_function = analyze_function(function);
            if (hir_function != nullptr) {
                declarations.push_back(std::move(hir_function));
            }

            break;
        }
        default:
            break;
        }
    }

    return hir::TranslationUnitDeclaration(translation_unit.span, std::move(declarations));
}

std::unique_ptr<hir::Declaration> SemanticAnalyzer::analyze_function(const ast::FunctionDeclaration &function)
{
    const std::optional<SymbolId> function_symbol_id = m_global_scope.lookup_local(function.identifier);
    HE_ASSERT(function_symbol_id.has_value());

    const Symbol &function_symbol = m_symbol_table.get(function_symbol_id.value());
    HE_ASSERT(function_symbol.type != s_invalid_type_id);

    const Type &function_type = m_type_context.get(m_symbol_table.get(function_symbol_id.value()).type);
    HE_ASSERT(function_type.kind == TypeKind::Function);
    HE_ASSERT(function_type.function_type.has_value());

    const FunctionType &signature = function_type.function_type.value();

    Scope function_scope(&m_global_scope);
    ScopeGuard guard(m_current_scope, function_scope);

    std::vector<SymbolId> parameters;
    for (usize i = 0; i < function.parameters.size(); ++i) {
        const ast::Parameter &parameter = function.parameters[i];
        const TypeId parameter_type = signature.parameter_types[i];

        if (const std::optional<SymbolId> previous_symbol_id = m_current_scope->lookup_local(parameter.identifier)) {
            const Symbol &previous_symbol = m_symbol_table.get(*previous_symbol_id);

            m_diagnostics
                .emit_error(fmt::format("parameter '{}' is defined multiple times", parameter.identifier.value))
                .with_label(previous_symbol.identifier.span, "previous declaration", LabelStyle::Secondary)
                .with_label(parameter.identifier.span, "redeclared here", LabelStyle::Primary);

            parameters.push_back(s_invalid_symbol_id);
            continue;
        }

        const SymbolId parameter_id = m_symbol_table.create(
            {
                .identifier = parameter.identifier,
                .kind = SymbolKind::Parameter,
                .type = parameter_type,
            });

        const bool inserted = m_current_scope->declare_symbol(parameter.identifier, parameter_id);
        HE_ASSERT(inserted);
        parameters.push_back(parameter_id);
    }

    const TypeId previous_return_type = m_current_return_type;
    m_current_return_type = signature.return_type;

    std::unique_ptr<hir::Statement> body = analyze_statement(*function.body);
    if (body == nullptr) {
        return nullptr;
    }

    m_current_return_type = previous_return_type;

    /*
    if (m_type_context.get(m_current_return_type).kind != TypeKind::Void && !statement_always_returns(*function.body)) {
        m_diagnostics.emit_error("not all control-flow paths return a value")
            .with_label(function.span, "function may finish without returning", LabelStyle::Primary);
    }
    */

    return std::make_unique<hir::FunctionDeclaration>(
        function.span,
        function_symbol_id.value(),
        std::move(parameters),
        std::move(body));
}

std::unique_ptr<hir::Statement> SemanticAnalyzer::analyze_statement(const ast::Statement &statement)
{
    switch (statement.kind) {
    case ast::NodeKind::AssignStatement: {
        const ast::AssignStatement &assignment_statement = static_cast<const ast::AssignStatement &>(statement);
        const std::optional<SymbolId> symbol_id = m_current_scope->lookup(assignment_statement.identifier);

        if (!symbol_id.has_value()) {
            m_diagnostics
                .emit_error(fmt::format("cannot find '{}' in this scope", assignment_statement.identifier.value))
                .with_label(assignment_statement.identifier.span, std::nullopt, LabelStyle::Primary);
            return nullptr;
        }

        const Symbol &symbol = m_symbol_table.get(symbol_id.value());
        if (symbol.kind == SymbolKind::Function) {
            m_diagnostics.emit_error("cannot assign to a function")
                .with_label(symbol.identifier.span, "function declared here", LabelStyle::Secondary)
                .with_label(
                    assignment_statement.identifier.span,
                    "cannot assign to this expression",
                    LabelStyle::Primary);
            return nullptr;
        }

        std::unique_ptr<hir::Expression> value = analyze_expression(*assignment_statement.value);
        if (value == nullptr) {
            return nullptr;
        }

        if (!is_error_type(value->type) && !is_error_type(symbol.type) && value->type != symbol.type) {
            m_diagnostics.emit_error("assignment type mismatch")
                .with_label(assignment_statement.value->span, "value has an incompatible type", LabelStyle::Primary);
            return nullptr;
        }

        return std::make_unique<hir::AssignStatement>(assignment_statement.span, symbol_id.value(), std::move(value));
    }
    case ast::NodeKind::CompoundStatement: {
        const ast::CompoundStatement &compound_statement = static_cast<const ast::CompoundStatement &>(statement);

        Scope block_scope(m_current_scope);
        ScopeGuard guard(m_current_scope, block_scope);

        std::vector<std::unique_ptr<hir::Statement>> statements;
        for (const std::unique_ptr<ast::Statement> &child_statement : compound_statement.statements) {
            std::unique_ptr<hir::Statement> hir_statement = analyze_statement(*child_statement);
            if (hir_statement != nullptr) {
                statements.push_back(std::move(hir_statement));
            }
        }

        return std::make_unique<hir::CompoundStatement>(compound_statement.span, std::move(statements));
    }
    case ast::NodeKind::DeclarationStatement: {
        const ast::DeclarationStatement &declaration_statement
            = static_cast<const ast::DeclarationStatement &>(statement);
        HE_ASSERT(declaration_statement.declaration->kind == ast::NodeKind::VariableDeclaration);

        const ast::VariableDeclaration &variable
            = static_cast<const ast::VariableDeclaration &>(*declaration_statement.declaration);
        if (const std::optional<SymbolId> previous_symbol_id = m_current_scope->lookup_local(variable.identifier)) {
            const Symbol &previous_symbol = m_symbol_table.get(*previous_symbol_id);
            m_diagnostics
                .emit_error(fmt::format("the name '{}' is already defined in this scope", variable.identifier.value))
                .with_label(previous_symbol.identifier.span, "previous declaration", LabelStyle::Secondary)
                .with_label(variable.identifier.span, "redeclared here", LabelStyle::Primary);
            return nullptr;
        }

        std::unique_ptr<hir::Expression> initializer = analyze_expression(*variable.initializer);
        if (initializer == nullptr) {
            return nullptr;
        }

        TypeId type = variable.type != nullptr ? resolve_type(*variable.type) : initializer->type;

        if (initializer != nullptr && !is_error_type(type) && !is_error_type(initializer->type)
            && type != initializer->type) {
            m_diagnostics.emit_error("initializer type mismatch")
                .with_label(variable.initializer->span, "initializer has an incompatible type", LabelStyle::Primary);
            return nullptr;
        }

        if (m_type_context.get(type).kind == TypeKind::Void) {
            m_diagnostics.emit_error("variables cannot have type 'void'")
                .with_label(variable.span, "invalid variable type", LabelStyle::Primary);
            return nullptr;
        }

        const SymbolId symbol_id = m_symbol_table.create(
            {
                .identifier = variable.identifier,
                .kind = SymbolKind::Variable,
                .type = type,
            });

        const bool inserted = m_current_scope->declare_symbol(variable.identifier, symbol_id);
        HE_ASSERT(inserted);

        std::unique_ptr<hir::VariableDeclaration> hir_variable_declaration
            = std::make_unique<hir::VariableDeclaration>(variable.span, symbol_id, type, std::move(initializer));
        return std::make_unique<hir::DeclarationStatement>(std::move(hir_variable_declaration));
    }
    case ast::NodeKind::ExpressionStatement: {
        const ast::ExpressionStatement &expression_statement = static_cast<const ast::ExpressionStatement &>(statement);

        std::unique_ptr<hir::Expression> hir_expression = analyze_expression(*expression_statement.expression);
        if (hir_expression == nullptr) {
            return nullptr;
        }

        return std::make_unique<hir::ExpressionStatement>(std::move(hir_expression));
    }
    case ast::NodeKind::IfStatement: {
        const ast::IfStatement &if_statement = static_cast<const ast::IfStatement &>(statement);

        std::unique_ptr<hir::Expression> condition = analyze_expression(*if_statement.condition);
        if (condition == nullptr) {
            return nullptr;
        }

        const TypeId bool_type = m_type_context.get_builtin(TypeKind::Bool);

        if (!is_error_type(condition->type) && condition->type != bool_type) {
            m_diagnostics.emit_error("if condition must have type 'bool'")
                .with_label(if_statement.condition->span, "expected a boolean expression", LabelStyle::Primary);
            return nullptr;
        }

        std::unique_ptr<hir::Statement> then_body = analyze_statement(*if_statement.then_body);
        if (then_body == nullptr) {
            return nullptr;
        }

        std::unique_ptr<hir::Statement> else_body;
        if (if_statement.else_body != nullptr) {
            else_body = analyze_statement(*if_statement.else_body);

            if (else_body == nullptr) {
                return nullptr;
            }
        }

        return std::make_unique<hir::IfStatement>(
            if_statement.span,
            std::move(condition),
            std::move(then_body),
            std::move(else_body));
    }
    case ast::NodeKind::ReturnStatement: {
        const ast::ReturnStatement &return_statement = static_cast<const ast::ReturnStatement &>(statement);

        const TypeKind return_kind = m_type_context.get(m_current_return_type).kind;

        if (return_statement.value == nullptr) {
            // TODO: Point at return type
            if (return_kind != TypeKind::Void && return_kind != TypeKind::Error) {
                m_diagnostics.emit_error("non-void function must return a value")
                    .with_label(return_statement.span, "missing return value", LabelStyle::Primary);
                return nullptr;
            }

            return std::make_unique<hir::ReturnStatement>(return_statement.span, nullptr);
        }

        std::unique_ptr<hir::Expression> value = analyze_expression(*return_statement.value);
        if (value == nullptr) {
            return nullptr;
        }

        if (return_kind == TypeKind::Void) {
            m_diagnostics.emit_error("void function cannot return a value")
                .with_label(return_statement.value->span, "unexpected return value", LabelStyle::Primary);
            return nullptr;
        }

        if (!is_error_type(value->type) && !is_error_type(m_current_return_type)
            && value->type != m_current_return_type) {
            m_diagnostics.emit_error("return type mismatch")
                .with_label(
                    return_statement.value->span,
                    "returned value has an incompatible type",
                    LabelStyle::Primary);
            return nullptr;
        }

        return std::make_unique<hir::ReturnStatement>(return_statement.span, std::move(value));
    }
    case ast::NodeKind::WhileStatement: {
        const ast::WhileStatement &while_statement = static_cast<const ast::WhileStatement &>(statement);

        std::unique_ptr<hir::Expression> condition = analyze_expression(*while_statement.condition);
        if (condition == nullptr) {
            return nullptr;
        }

        const TypeId bool_type = m_type_context.get_builtin(TypeKind::Bool);

        if (!is_error_type(condition->type) && condition->type != bool_type) {
            m_diagnostics.emit_error("while condition must have type 'bool'")
                .with_label(while_statement.condition->span, "expected a boolean expression", LabelStyle::Primary);
            return nullptr;
        }

        std::unique_ptr<hir::Statement> body = analyze_statement(*while_statement.body);
        if (body == nullptr) {
            return nullptr;
        }

        return std::make_unique<hir::WhileStatement>(while_statement.span, std::move(condition), std::move(body));
    }
    default:
        HE_UNREACHABLE();
    }
}

std::unique_ptr<hir::Expression> SemanticAnalyzer::analyze_expression(const ast::Expression &expression)
{
    switch (expression.kind) {
    case ast::NodeKind::BinaryExpression: {
        const ast::BinaryExpression &binary_expression = static_cast<const ast::BinaryExpression &>(expression);

        std::unique_ptr<hir::Expression> left = analyze_expression(*binary_expression.left);
        std::unique_ptr<hir::Expression> right = analyze_expression(*binary_expression.right);
        if (left == nullptr || right == nullptr) {
            return nullptr;
        }

        const bool has_error = is_error_type(left->type) || is_error_type(right->type);

        TypeId result_type = left->type;

        if (!has_error && left->type != right->type) {
            m_diagnostics.emit_error("binary expression operands must have the same type")
                .with_label(binary_expression.span, "operand types do not match", LabelStyle::Primary);
            return nullptr;
        }

        const TypeKind operand_kind = m_type_context.get(left->type).kind;
        if (is_comparison_operation(binary_expression.operation)) {
            result_type = m_type_context.get_builtin(TypeKind::Bool);

            if (is_relational_operation(binary_expression.operation) && !has_error && !is_integer_type(operand_kind)) {
                m_diagnostics.emit_error("relational operators require integer operands")
                    .with_label(binary_expression.span, "invalid operand type", LabelStyle::Primary);
                return nullptr;
            }
        } else if (!has_error && !is_integer_type(operand_kind)) {
            m_diagnostics.emit_error("arithmetic operators require integer operands")
                .with_label(binary_expression.span, "invalid operand type", LabelStyle::Primary);

            return nullptr;
        }

        return std::make_unique<hir::BinaryExpression>(
            binary_expression.span,
            static_cast<hir::BinaryOperation>(binary_expression.operation),
            std::move(left),
            std::move(right),
            result_type);
    }
    case ast::NodeKind::CallExpression: {
        const ast::CallExpression &call_expression = static_cast<const ast::CallExpression &>(expression);

        const std::optional<SymbolId> symbol_id = m_current_scope->lookup(call_expression.identifier);
        if (!symbol_id.has_value()) {
            m_diagnostics.emit_error(fmt::format("use of undefined function '{}'", call_expression.identifier.value))
                .with_label(call_expression.identifier.span, "not declared in this scope", LabelStyle::Primary);
            return nullptr;
        }

        const Symbol &symbol = m_symbol_table.get(*symbol_id);
        if (symbol.kind != SymbolKind::Function) {
            m_diagnostics.emit_error(fmt::format("'{}' is not a function", call_expression.identifier.value))
                .with_label(call_expression.identifier.span, "not a function", LabelStyle::Primary);
            return nullptr;
        }

        const Type &type = m_type_context.get(symbol.type);
        HE_ASSERT(type.kind == TypeKind::Function);
        HE_ASSERT(type.function_type.has_value());

        const FunctionType &signature = *type.function_type;

        std::vector<std::unique_ptr<hir::Expression>> arguments;

        bool valid = true;
        if (call_expression.arguments.size() != signature.parameter_types.size()) {
            m_diagnostics
                .emit_error(
                    fmt::format(
                        "function '{}' expects {} argument(s), but {} were provided",
                        call_expression.identifier.value,
                        signature.parameter_types.size(),
                        call_expression.arguments.size()))
                .with_label(call_expression.span, "incorrect number of arguments", LabelStyle::Primary);
            valid = false;
        }

        for (usize i = 0; i < call_expression.arguments.size(); ++i) {
            std::unique_ptr<hir::Expression> argument = analyze_expression(*call_expression.arguments[i]);
            if (argument == nullptr) {
                valid = false;
                continue;
            }

            if (i < signature.parameter_types.size()) {
                const TypeId expected = signature.parameter_types[i];

                if (!is_error_type(expected) && !is_error_type(argument->type) && expected != argument->type) {
                    m_diagnostics.emit_error(fmt::format("argument {} has an incompatible type", i + 1))
                        .with_label(
                            call_expression.arguments[i]->span,
                            "argument type does not match parameter",
                            LabelStyle::Primary);

                    valid = false;
                }
            }

            arguments.push_back(std::move(argument));
        }

        if (!valid) {
            return nullptr;
        }

        return std::make_unique<hir::CallExpression>(
            call_expression.span,
            *symbol_id,
            std::move(arguments),
            signature.return_type);
    }
    case ast::NodeKind::LiteralExpression: {
        const ast::LiteralExpression &literal_expression = static_cast<const ast::LiteralExpression &>(expression);

        TypeId type;
        std::unique_ptr<hir::Literal> literal;
        switch (literal_expression.literal->kind) {
        case ast::NodeKind::BooleanLiteral: {
            const ast::BooleanLiteral &boolean = static_cast<const ast::BooleanLiteral &>(*literal_expression.literal);
            type = m_type_context.get_builtin(TypeKind::Bool);
            literal = std::make_unique<hir::BooleanLiteral>(boolean.span, boolean.value);
            break;
        }
        case ast::NodeKind::IntegerLiteral: {
            const ast::IntegerLiteral &integer = static_cast<const ast::IntegerLiteral &>(*literal_expression.literal);
            type = m_type_context.get_builtin(TypeKind::I32); // Assume i32 for every integer literal for now
            literal = std::make_unique<hir::IntegerLiteral>(integer.span, integer.value);
            break;
        }
        default:
            HE_UNREACHABLE();
        }

        return std::make_unique<hir::LiteralExpression>(std::move(literal), type);
    }
    case ast::NodeKind::VariableExpression: {
        const ast::VariableExpression &variable_expression = static_cast<const ast::VariableExpression &>(expression);

        const std::optional<SymbolId> symbol_id = m_current_scope->lookup(variable_expression.identifier);
        if (!symbol_id.has_value()) {
            m_diagnostics
                .emit_error(fmt::format("use of undefined variable '{}'", variable_expression.identifier.value))
                .with_label(variable_expression.identifier.span, "not declared in this scope", LabelStyle::Primary);
            return nullptr;
        }

        const Symbol &symbol = m_symbol_table.get(*symbol_id);
        if (symbol.kind == SymbolKind::Function) {
            m_diagnostics.emit_error("function cannot be used as a variable")
                .with_label(variable_expression.identifier.span, "function declared here", LabelStyle::Primary);
            return nullptr;
        }

        return std::make_unique<hir::VariableExpression>(variable_expression.span, *symbol_id, symbol.type);
    }
    default:
        HE_UNREACHABLE();
    }
}

TypeId SemanticAnalyzer::resolve_type(const ast::Expression &expression) const
{
    HE_ASSERT(expression.kind == ast::NodeKind::TypeExpression);

    const ast::TypeExpression &type_expression = static_cast<const ast::TypeExpression &>(expression);

    const std::string_view name = type_expression.identifier.value;

    if (name == "void") {
        return m_type_context.get_builtin(TypeKind::Void);
    }

    if (name == "bool") {
        return m_type_context.get_builtin(TypeKind::Bool);
    }

    if (name == "i8") {
        return m_type_context.get_builtin(TypeKind::I8);
    }

    if (name == "i16") {
        return m_type_context.get_builtin(TypeKind::I16);
    }

    if (name == "i32") {
        return m_type_context.get_builtin(TypeKind::I32);
    }

    if (name == "i64") {
        return m_type_context.get_builtin(TypeKind::I64);
    }

    if (name == "u8") {
        return m_type_context.get_builtin(TypeKind::U8);
    }

    if (name == "u16") {
        return m_type_context.get_builtin(TypeKind::U16);
    }

    if (name == "u32") {
        return m_type_context.get_builtin(TypeKind::U32);
    }

    if (name == "u64") {
        return m_type_context.get_builtin(TypeKind::U64);
    }

    // TODO: Resolve user-defined types

    m_diagnostics.emit_error(fmt::format("unknown type '{}'", name))
        .with_label(type_expression.identifier.span, std::nullopt, LabelStyle::Primary);

    return m_type_context.error_type();
}

bool SemanticAnalyzer::is_error_type(const TypeId id) const { return m_type_context.get(id).kind == TypeKind::Error; }

bool SemanticAnalyzer::is_integer_type(const TypeKind kind)
{
    switch (kind) {
    case TypeKind::I8:
    case TypeKind::I16:
    case TypeKind::I32:
    case TypeKind::I64:
    case TypeKind::U8:
    case TypeKind::U16:
    case TypeKind::U32:
    case TypeKind::U64:
        return true;
    default:
        return false;
    }
}

bool SemanticAnalyzer::is_comparison_operation(const ast::BinaryOperation operation)
{
    switch (operation) {
    case ast::BinaryOperation::Equal:
    case ast::BinaryOperation::NotEqual:
    case ast::BinaryOperation::LessThan:
    case ast::BinaryOperation::LessThanOrEqual:
    case ast::BinaryOperation::GreaterThan:
    case ast::BinaryOperation::GreaterThanOrEqual:
        return true;
    default:
        return false;
    }
}

bool SemanticAnalyzer::is_relational_operation(const ast::BinaryOperation operation)
{
    switch (operation) {
    case ast::BinaryOperation::LessThan:
    case ast::BinaryOperation::LessThanOrEqual:
    case ast::BinaryOperation::GreaterThan:
    case ast::BinaryOperation::GreaterThanOrEqual:
        return true;
    default:
        return false;
    }
}

} // namespace he::script
