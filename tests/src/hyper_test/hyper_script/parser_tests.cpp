/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include <catch2/catch_test_macros.hpp>

#include "hyper_test/hyper_script/helpers.hpp"

namespace he::script::test {

TEST_CASE("Parser: Empty translation unit", "[hyper_script][parser]")
{
    TestContext context("");
    context.require_parse_success();

    CHECK(context.require_unit().declarations.empty());
}

TEST_CASE("Parser: Function declarations", "[hyper_script][parser]")
{
    TestContext context("def foo() {} def bar() {}");
    context.require_parse_success();

    const TranslationUnitDeclaration &translation_unit = context.require_unit();

    context.require_child_kinds(
        translation_unit.declarations,
        { AstNodeKind::FunctionDeclaration, AstNodeKind::FunctionDeclaration });

    CHECK(context.require_function(0).identifier == "foo");
    CHECK(context.require_function(1).identifier == "bar");
}

TEST_CASE("Parser: Variable declaration", "[hyper_script][parser]")
{
    TestContext context("def main() { let x = 10; }");
    context.require_parse_success();

    const DeclarationStatement &declaration = context.require_statement<DeclarationStatement>();
    const VariableDeclaration &variable = context.require_node<VariableDeclaration>(declaration.declaration.get());

    CHECK(variable.identifier == "x");
    context.require_integer(*variable.initializer, 10);
}

TEST_CASE("Parser: Assign statement", "[hyper_script][parser]")
{
    TestContext context("def main() { x = y; }");
    context.require_parse_success();

    const AssignStatement &assign = context.require_statement<AssignStatement>();

    CHECK(assign.identifier == "x");
    context.require_variable(*assign.value, "y");
}

TEST_CASE("Parser: Binary operations", "[hyper_script][parser]")
{
    struct Case {
        std::string_view symbol;
        BinaryOperation operation;
    };

    constexpr Case cases[] = {
        { .symbol = "+", .operation = BinaryOperation::Addition },
        { .symbol = "-", .operation = BinaryOperation::Subtraction },
        { .symbol = "*", .operation = BinaryOperation::Multiplication },
        { .symbol = "/", .operation = BinaryOperation::Division },
        { .symbol = "==", .operation = BinaryOperation::Equal },
        { .symbol = "!=", .operation = BinaryOperation::NotEqual },
        { .symbol = "<", .operation = BinaryOperation::LessThan },
        { .symbol = "<=", .operation = BinaryOperation::LessThanOrEqual },
        { .symbol = ">", .operation = BinaryOperation::GreaterThan },
        { .symbol = ">=", .operation = BinaryOperation::GreaterThanOrEqual },
    };

    for (const Case &test_case : cases) {
        CAPTURE(test_case.symbol);

        TestContext context("def main() { let x = 1 " + std::string(test_case.symbol) + " 2; }");
        context.require_parse_success();

        const BinaryExpression &binary = context.require_node<BinaryExpression>(context.require_initializer());

        CHECK(binary.operation == test_case.operation);
        context.require_integer(*binary.left, 1);
        context.require_integer(*binary.right, 2);
    }
}

TEST_CASE("Parser: Operator precedence", "[hyper_script][parser]")
{
    TestContext context("def main() { let x = 1 + 2 * 3; }");
    context.require_parse_success();

    const BinaryExpression &add = context.require_node<BinaryExpression>(context.require_initializer());
    const BinaryExpression &multiply = context.require_node<BinaryExpression>(add.right.get());

    CHECK(add.operation == BinaryOperation::Addition);
    CHECK(multiply.operation == BinaryOperation::Multiplication);
    context.require_integer(*add.left, 1);
    context.require_integer(*multiply.left, 2);
    context.require_integer(*multiply.right, 3);
}

TEST_CASE("Parser: Left associativity", "[hyper_script][parser]")
{
    TestContext context("def main() { let x = 1 - 2 - 3; }");
    context.require_parse_success();

    const BinaryExpression &outer = context.require_node<BinaryExpression>(context.require_initializer());
    const BinaryExpression &inner = context.require_node<BinaryExpression>(outer.left.get());

    CHECK(outer.operation == BinaryOperation::Subtraction);
    CHECK(inner.operation == BinaryOperation::Subtraction);
    context.require_integer(*inner.left, 1);
    context.require_integer(*inner.right, 2);
    context.require_integer(*outer.right, 3);
}

TEST_CASE("Parser: Call expression", "[hyper_script][parser]")
{
    TestContext context("def main() { foo(1, bar()); }");
    context.require_parse_success();

    const CallExpression &call = context.require_node<CallExpression>(context.require_expression());

    CHECK(call.identifier == "foo");
    context.require_child_kinds(call.arguments, { AstNodeKind::LiteralExpression, AstNodeKind::CallExpression });
    context.require_integer(*call.arguments[0], 1);

    const CallExpression &inner = context.require_node<CallExpression>(call.arguments[1].get());
    CHECK(inner.identifier == "bar");
    CHECK(inner.arguments.empty());
}

TEST_CASE("Parser: If statement", "[hyper_script][parser]")
{
    TestContext context("def main() { if (x) {} }");
    context.require_parse_success();

    const IfStatement &statement = context.require_statement<IfStatement>();

    context.require_variable(*statement.condition, "x");
    (void) context.require_node<CompoundStatement>(statement.then_body.get());
    CHECK(statement.else_body == nullptr);
}

TEST_CASE("Parser: If else statement", "[hyper_script][parser]")
{
    TestContext context("def main() { if (x) {} else {} }");
    context.require_parse_success();

    const IfStatement &statement = context.require_statement<IfStatement>();

    context.require_variable(*statement.condition, "x");
    (void) context.require_node<CompoundStatement>(statement.then_body.get());
    (void) context.require_node<CompoundStatement>(statement.else_body.get());
}

TEST_CASE("Parser: While statement", "[hyper_script][parser]")
{
    TestContext context("def main() { while (x) { x = 0; } }");
    context.require_parse_success();

    const WhileStatement &statement = context.require_statement<WhileStatement>();
    context.require_variable(*statement.condition, "x");

    const CompoundStatement &body = context.require_node<CompoundStatement>(statement.body.get());
    context.require_child_kinds(body.statements, { AstNodeKind::AssignStatement });
}

} // namespace he::script::test
