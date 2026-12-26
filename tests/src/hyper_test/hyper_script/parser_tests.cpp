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
    TestContext context(R"(
        def foo() {
        }

        def bar(one: i32) {
        }

        def baz(one: i64, two: Foo) -> i32 {
        }
    )");
    context.require_parse_success();

    const TranslationUnitDeclaration &translation_unit = context.require_unit();
    context.require_child_kinds(
        translation_unit.declarations,
        {
            AstNodeKind::FunctionDeclaration,
            AstNodeKind::FunctionDeclaration,
            AstNodeKind::FunctionDeclaration,
        });

    CHECK(context.require_function(0).identifier.value == "foo");
    CHECK(context.require_function(0).parameters.size() == 0);

    CHECK(context.require_function(1).identifier.value == "bar");
    CHECK(context.require_function(1).parameters.size() == 1);
    CHECK(context.require_function(1).parameters[0].identifier.value == "one");
    context.require_type_expression(*context.require_function(1).parameters[0].type, "i32");

    CHECK(context.require_function(2).identifier.value == "baz");
    CHECK(context.require_function(2).parameters.size() == 2);
    CHECK(context.require_function(2).parameters[0].identifier.value == "one");
    context.require_type_expression(*context.require_function(2).parameters[0].type, "i64");
    CHECK(context.require_function(2).parameters[1].identifier.value == "two");
    context.require_type_expression(*context.require_function(2).parameters[1].type, "Foo");
    context.require_type_expression(*context.require_function(2).return_type, "i32");
}

TEST_CASE("Parser: Variable declaration", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            let x = 10;
            let y: i32 = 20;
            let z: Foo = 30;
        }
    )");
    context.require_parse_success();

    const DeclarationStatement &x_declaration = context.require_statement<DeclarationStatement>(0, 0);
    const VariableDeclaration &x_variable = context.require_node<VariableDeclaration>(x_declaration.declaration.get());
    CHECK(x_variable.identifier.value == "x");
    CHECK(x_variable.type == nullptr);
    context.require_integer_literal(*x_variable.initializer, 10);

    const DeclarationStatement &y_declaration = context.require_statement<DeclarationStatement>(0, 1);
    const VariableDeclaration &y_variable = context.require_node<VariableDeclaration>(y_declaration.declaration.get());
    CHECK(y_variable.identifier.value == "y");
    context.require_type_expression(*y_variable.type, "i32");
    context.require_integer_literal(*y_variable.initializer, 20);

    const DeclarationStatement &z_declaration = context.require_statement<DeclarationStatement>(0, 2);
    const VariableDeclaration &z_variable = context.require_node<VariableDeclaration>(z_declaration.declaration.get());
    CHECK(z_variable.identifier.value == "z");
    context.require_type_expression(*z_variable.type, "Foo");
    context.require_integer_literal(*z_variable.initializer, 30);
}

TEST_CASE("Parser: Binary expression", "[hyper_script][parser]")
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
        // clang-format off
        TestContext context( fmt::format(R"(
            def main() {{
                let x = 1 {} 2;
            }}
        )", test_case.symbol));
        // clang-format on
        context.require_parse_success();

        const BinaryExpression &binary = context.require_node<BinaryExpression>(context.require_initializer());
        CHECK(binary.operation == test_case.operation);
        context.require_integer_literal(*binary.left, 1);
        context.require_integer_literal(*binary.right, 2);
    }
}

TEST_CASE("Parser: Binary expression - operator precedence", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            let x = 1 + 2 * 3;
    })");
    context.require_parse_success();

    const BinaryExpression &add = context.require_node<BinaryExpression>(context.require_initializer());
    const BinaryExpression &multiply = context.require_node<BinaryExpression>(add.right.get());

    CHECK(add.operation == BinaryOperation::Addition);
    CHECK(multiply.operation == BinaryOperation::Multiplication);
    context.require_integer_literal(*add.left, 1);
    context.require_integer_literal(*multiply.left, 2);
    context.require_integer_literal(*multiply.right, 3);
}

TEST_CASE("Parser: Binary expression - left associativity", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            let x = 1 - 2 - 3;
    })");
    context.require_parse_success();

    const BinaryExpression &outer = context.require_node<BinaryExpression>(context.require_initializer());
    const BinaryExpression &inner = context.require_node<BinaryExpression>(outer.left.get());

    CHECK(outer.operation == BinaryOperation::Subtraction);
    CHECK(inner.operation == BinaryOperation::Subtraction);
    context.require_integer_literal(*inner.left, 1);
    context.require_integer_literal(*inner.right, 2);
    context.require_integer_literal(*outer.right, 3);
}

TEST_CASE("Parser: Call expression", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            foo(1, bar());
        }
    )");
    context.require_parse_success();

    const CallExpression &call = context.require_node<CallExpression>(context.require_expression());
    CHECK(call.identifier.value == "foo");
    context.require_child_kinds(call.arguments, { AstNodeKind::LiteralExpression, AstNodeKind::CallExpression });
    context.require_integer_literal(*call.arguments[0], 1);

    const CallExpression &inner = context.require_node<CallExpression>(call.arguments[1].get());
    CHECK(inner.identifier.value == "bar");
    CHECK(inner.arguments.empty());
}

TEST_CASE("Parser: Assign statement", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            x = y;
        }
    )");
    context.require_parse_success();

    const AssignStatement &assign = context.require_statement<AssignStatement>();
    CHECK(assign.identifier.value == "x");
    context.require_variable_expression(*assign.value, "y");
}

TEST_CASE("Parser: If statement", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            if (x) {
            }
        }
    )");
    context.require_parse_success();

    const IfStatement &statement = context.require_statement<IfStatement>();
    context.require_variable_expression(*statement.condition, "x");
    (void) context.require_node<CompoundStatement>(statement.then_body.get());
    CHECK(statement.else_body == nullptr);
}

TEST_CASE("Parser: If-else statement", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            if (x) {
            } else {
            }
        }
    )");
    context.require_parse_success();

    const IfStatement &statement = context.require_statement<IfStatement>();
    context.require_variable_expression(*statement.condition, "x");
    (void) context.require_node<CompoundStatement>(statement.then_body.get());
    (void) context.require_node<CompoundStatement>(statement.else_body.get());
}

TEST_CASE("Parser: Return statement", "[hyper_script][parser]")
{
    TestContext context(R"(
        def foo() {
            return;
        }

        def bar() -> i32 {
            return 0;
        }

        def baz() -> i32 {
            let x = 1;
            return x;
        }
    )");
    context.require_parse_success();

    const TranslationUnitDeclaration &translation_unit = context.require_unit();
    context.require_child_kinds(
        translation_unit.declarations,
        {
            AstNodeKind::FunctionDeclaration,
            AstNodeKind::FunctionDeclaration,
            AstNodeKind::FunctionDeclaration,
        });

    const ReturnStatement &foo_return = context.require_statement<ReturnStatement>(0, 0);
    CHECK(foo_return.value == nullptr);

    const ReturnStatement &bar_return = context.require_statement<ReturnStatement>(1, 0);
    CHECK(bar_return.value != nullptr);
    CHECK(bar_return.value->kind == AstNodeKind::LiteralExpression);

    const ReturnStatement &baz_return = context.require_statement<ReturnStatement>(2, 1);
    CHECK(baz_return.value != nullptr);
    CHECK(baz_return.value->kind == AstNodeKind::VariableExpression);
}

TEST_CASE("Parser: While statement", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            while (x) {
                x = 0;
            }
        }
    )");
    context.require_parse_success();

    const WhileStatement &statement = context.require_statement<WhileStatement>();
    context.require_variable_expression(*statement.condition, "x");

    const CompoundStatement &body = context.require_node<CompoundStatement>(statement.body.get());
    context.require_child_kinds(body.statements, { AstNodeKind::AssignStatement });
}

TEST_CASE("Parser: Boolean literal", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            let x = true;
        }
    )");
    context.require_parse_success();

    // TODO: Add helpers
    const DeclarationStatement &statement = context.require_statement<DeclarationStatement>();
    CHECK(statement.declaration->kind == AstNodeKind::VariableDeclaration);

    const VariableDeclaration &declaration = static_cast<const VariableDeclaration &>(*statement.declaration);
    CHECK(declaration.initializer->kind == AstNodeKind::LiteralExpression);

    const LiteralExpression &expression = static_cast<const LiteralExpression &>(*declaration.initializer);
    CHECK(expression.literal->kind == AstNodeKind::BooleanLiteral);

    const BooleanLiteral &boolean_literal = static_cast<const BooleanLiteral &>(*expression.literal);
    CHECK(boolean_literal.value == true);
}

TEST_CASE("Parser: Integer literal", "[hyper_script][parser]")
{
    TestContext context(R"(
        def main() {
            let x = 1;
        }
    )");
    context.require_parse_success();

    // TODO: Add helpers
    const DeclarationStatement &statement = context.require_statement<DeclarationStatement>();
    CHECK(statement.declaration->kind == AstNodeKind::VariableDeclaration);

    const VariableDeclaration &declaration = static_cast<const VariableDeclaration &>(*statement.declaration);
    CHECK(declaration.initializer->kind == AstNodeKind::LiteralExpression);

    const LiteralExpression &expression = static_cast<const LiteralExpression &>(*declaration.initializer);
    CHECK(expression.literal->kind == AstNodeKind::IntegerLiteral);

    const IntegerLiteral &integer_literal = static_cast<const IntegerLiteral &>(*expression.literal);
    CHECK(integer_literal.value == 1);
}

TEST_CASE("Parser: Integer literal too large", "[hyper_script][lexer]")
{
    TestContext context(R"(
        def foo() {
            let x = 999999999999999999999999999;
        }
    )");
    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_single_error("integer literal is too large", "999999999999999999999999999");
}

TEST_CASE("Parser: Missing function identifier", "[hyper_script][parser]")
{
    TestContext context("def");
    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_single_error("unexpected token", "");
}

TEST_CASE("Parser: Missing closing parenthesis", "[hyper_script][parser]")
{
    TestContext context("def foo(");
    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_single_error("unexpected token", "");
}

TEST_CASE("Parser: Missing closing brace", "[hyper_script][parser]")
{
    TestContext context("def foo() {");
    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_single_error("unexpected token", "");
}

TEST_CASE("Parser: Missing variable initializer", "[hyper_script][parser]")
{
    TestContext context(R"(
        def foo() {
            let x = ;
        }
    )");
    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_single_error("unexpected token", ";");
}

TEST_CASE("Parser: Missing right operand", "[hyper_script][parser]")
{
    TestContext context(R"(
        def foo() {
            let x = 1 + ;
        }
    )");
    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_single_error("unexpected token", ";");
}

TEST_CASE("Parser: Missing call closing parenthesis", "[hyper_script][parser]")
{
    TestContext context(R"(
        def foo() {
            foo(1;
        }
    )");
    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_single_error("unexpected token", ";");
}

TEST_CASE("Parser: Missing condition closing parenthesis", "[hyper_script][parser]")
{
    TestContext context(R"(
        def foo() {
            if (1 {
            }
        }
    )");

    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_diagnostics(
        {
            { Severity::Error, "unexpected token", "{" },
            { Severity::Error, "unexpected token", "}" },
        });
}

TEST_CASE("Parser: Missing function closing brace after while", "[hyper_script][parser]")
{
    TestContext context(R"(
        def foo() {
            while (1) {
            }
    )");

    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_single_error("unexpected token", "");
}

TEST_CASE("Parser: Unexpected closing brace", "[hyper_script][parser]")
{
    TestContext context(R"(
        def foo() {
            }
        }
    )");

    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_single_error("unexpected token", "}");
}

TEST_CASE("Parser: Multiple errors", "[hyper_script][parser]")
{
    TestContext context(R"(
        def foo() {
            let x = ;
            let y = ;
        }
    )");

    context.lex();
    context.require_no_errors();
    context.parse();
    context.require_errors();

    context.require_diagnostics(
        {
            { .severity = Severity::Error, .message = "unexpected token", .source_text = ";" },
            { .severity = Severity::Error, .message = "unexpected token", .source_text = ";" },
        });
}

} // namespace he::script::test
