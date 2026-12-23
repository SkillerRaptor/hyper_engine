/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_test/hyper_script/ast_serializer.hpp"

namespace he::test {

static void
    dump_node(std::string &output, const script::AstNode &node, const std::string &prefix, const bool is_root = false)
{
    const std::string connector = is_root ? "" : "  ";
    const std::string child_prefix = prefix + (is_root ? "" : "  ");

    switch (node.kind) {
    case script::AstNodeKind::FunctionDeclaration: {
        const script::FunctionDeclaration &declaration = static_cast<const script::FunctionDeclaration &>(node);
        output
            += fmt::format("{}{}FunctionDeclaration {{ identifier: {} }}\n", prefix, connector, declaration.identifier);
        dump_node(output, *declaration.body, child_prefix);
        break;
    }
    case script::AstNodeKind::TranslationUnitDeclaration: {
        const script::TranslationUnitDeclaration &declaration
            = static_cast<const script::TranslationUnitDeclaration &>(node);
        output += fmt::format("{}{}TranslationUnitDeclaration\n", prefix, connector);
        if (declaration.declarations.empty()) {
            break;
        }
        for (usize i = 0; i < declaration.declarations.size(); ++i) {
            dump_node(output, *declaration.declarations[i], child_prefix);
        }
        break;
    }
    case script::AstNodeKind::VariableDeclaration: {
        const script::VariableDeclaration &declaration = static_cast<const script::VariableDeclaration &>(node);
        output
            += fmt::format("{}{}VariableDeclaration {{ identifier: {} }}\n", prefix, connector, declaration.identifier);
        dump_node(output, *declaration.initializer, child_prefix);
        break;
    }
    case script::AstNodeKind::BinaryExpression: {
        const script::BinaryExpression &expression = static_cast<const script::BinaryExpression &>(node);
        const std::string_view operation = [&]() {
            switch (expression.operation) {
            case script::BinaryOperation::Addition:
                return "Addition";
            case script::BinaryOperation::Subtraction:
                return "Subtraction";
            case script::BinaryOperation::Multiplication:
                return "Multiplication";
            case script::BinaryOperation::Division:
                return "Division";
            case script::BinaryOperation::Equal:
                return "Equal";
            case script::BinaryOperation::NotEqual:
                return "NotEqual";
            case script::BinaryOperation::LessThan:
                return "LessThan";
            case script::BinaryOperation::LessThanOrEqual:
                return "LessThanOrEqual";
            case script::BinaryOperation::GreaterThan:
                return "GreaterThan";
            case script::BinaryOperation::GreaterThanOrEqual:
                return "GreaterThanOrEqual";
            default:
                HE_UNREACHABLE();
            }
        }();
        output += fmt::format("{}{}BinaryExpression {{ operation: {} }}\n", prefix, connector, operation);
        dump_node(output, *expression.left, child_prefix);
        dump_node(output, *expression.right, child_prefix);
        break;
    }
    case script::AstNodeKind::CallExpression: {
        const script::CallExpression &expression = static_cast<const script::CallExpression &>(node);
        output += fmt::format("{}{}CallExpression {{ identifier: {} }}\n", prefix, connector, expression.identifier);
        if (expression.arguments.empty()) {
            break;
        }
        for (usize i = 0; i < expression.arguments.size(); ++i) {
            dump_node(output, *expression.arguments[i], child_prefix);
        }
        break;
    }
    case script::AstNodeKind::LiteralExpression: {
        const script::LiteralExpression &expression = static_cast<const script::LiteralExpression &>(node);
        output += fmt::format("{}{}LiteralExpression\n", prefix, connector);
        dump_node(output, *expression.literal, child_prefix);
        break;
    }
    case script::AstNodeKind::VariableExpression: {
        const script::VariableExpression &expression = static_cast<const script::VariableExpression &>(node);
        output
            += fmt::format("{}{}VariableExpression {{ identifier: {} }}\n", prefix, connector, expression.identifier);
        break;
    }
    case script::AstNodeKind::IntegerLiteral: {
        const script::IntegerLiteral &literal = static_cast<const script::IntegerLiteral &>(node);
        output += fmt::format("{}{}IntegerLiteral {{ value: {} }}\n", prefix, connector, literal.value);
        break;
    }
    case script::AstNodeKind::AssignStatement: {
        const script::AssignStatement &statement = static_cast<const script::AssignStatement &>(node);
        output += fmt::format("{}{}AssignStatement {{ identifier: {} }}\n", prefix, connector, statement.identifier);
        dump_node(output, *statement.value, child_prefix);
        break;
    }
    case script::AstNodeKind::CompoundStatement: {
        const script::CompoundStatement &statement = static_cast<const script::CompoundStatement &>(node);
        output += fmt::format("{}{}CompoundStatement\n", prefix, connector);
        if (statement.statements.empty()) {
            break;
        }
        for (usize i = 0; i < statement.statements.size(); ++i) {
            dump_node(output, *statement.statements[i], child_prefix);
        }
        break;
    }
    case script::AstNodeKind::DeclarationStatement: {
        const script::DeclarationStatement &statement = static_cast<const script::DeclarationStatement &>(node);
        output += fmt::format("{}{}DeclarationStatement\n", prefix, connector);
        dump_node(output, *statement.declaration, child_prefix);
        break;
    }
    case script::AstNodeKind::ExpressionStatement: {
        const script::ExpressionStatement &statement = static_cast<const script::ExpressionStatement &>(node);
        output += fmt::format("{}{}ExpressionStatement\n", prefix, connector);
        dump_node(output, *statement.expression, child_prefix);
        break;
    }
    case script::AstNodeKind::IfStatement: {
        const script::IfStatement &statement = static_cast<const script::IfStatement &>(node);
        output += fmt::format("{}{}IfStatement\n", prefix, connector);
        dump_node(output, *statement.condition, child_prefix);
        dump_node(output, *statement.then_body, child_prefix);
        if (statement.else_body) {
            dump_node(output, *statement.else_body, child_prefix);
        }
        break;
    }
    case script::AstNodeKind::WhileStatement: {
        const script::WhileStatement &statement = static_cast<const script::WhileStatement &>(node);
        output += fmt::format("{}{}WhileStatement\n", prefix, connector);
        dump_node(output, *statement.condition, child_prefix);
        dump_node(output, *statement.body, child_prefix);
        break;
    }
    default:
        HE_PANIC("Encountered an unexpected node while dumping");
    }
}

std::string serialize_ast(const script::AstNode &ast)
{
    std::string output;
    dump_node(output, ast, "", true);
    return output;
}

} // namespace he::test
