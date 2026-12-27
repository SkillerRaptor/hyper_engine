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

    const ast::TranslationUnitDeclaration &translation_unit = context.require_unit();
    context.require_child_kinds(
        translation_unit.declarations,
        {
            ast::NodeKind::FunctionDeclaration,
            ast::NodeKind::FunctionDeclaration,
            ast::NodeKind::FunctionDeclaration,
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

    const ast::DeclarationStatement &x_declaration = context.require_statement<ast::DeclarationStatement>(0, 0);
    const ast::VariableDeclaration &x_variable
        = context.require_node<ast::VariableDeclaration>(x_declaration.declaration.as_ptr());
    CHECK(x_variable.identifier.value == "x");
    CHECK(x_variable.type == nullptr);
    context.require_integer_literal(*x_variable.initializer, 10);

    const ast::DeclarationStatement &y_declaration = context.require_statement<ast::DeclarationStatement>(0, 1);
    const ast::VariableDeclaration &y_variable
        = context.require_node<ast::VariableDeclaration>(y_declaration.declaration.as_ptr());
    CHECK(y_variable.identifier.value == "y");
    context.require_type_expression(*y_variable.type, "i32");
    context.require_integer_literal(*y_variable.initializer, 20);

    const ast::DeclarationStatement &z_declaration = context.require_statement<ast::DeclarationStatement>(0, 2);
    const ast::VariableDeclaration &z_variable
        = context.require_node<ast::VariableDeclaration>(z_declaration.declaration.as_ptr());
    CHECK(z_variable.identifier.value == "z");
    context.require_type_expression(*z_variable.type, "Foo");
    context.require_integer_literal(*z_variable.initializer, 30);
}

TEST_CASE("Parser: Binary expression", "[hyper_script][parser]")
{
    struct Case {
        std::string_view symbol;
        ast::BinaryOperation operation;
    };

    constexpr Case cases[] = {
        { .symbol = "+", .operation = ast::BinaryOperation::Addition },
        { .symbol = "-", .operation = ast::BinaryOperation::Subtraction },
        { .symbol = "*", .operation = ast::BinaryOperation::Multiplication },
        { .symbol = "/", .operation = ast::BinaryOperation::Division },
        { .symbol = "==", .operation = ast::BinaryOperation::Equal },
        { .symbol = "!=", .operation = ast::BinaryOperation::NotEqual },
        { .symbol = "<", .operation = ast::BinaryOperation::LessThan },
        { .symbol = "<=", .operation = ast::BinaryOperation::LessThanOrEqual },
        { .symbol = ">", .operation = ast::BinaryOperation::GreaterThan },
        { .symbol = ">=", .operation = ast::BinaryOperation::GreaterThanOrEqual },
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

        const ast::BinaryExpression &binary
            = context.require_node<ast::BinaryExpression>(context.require_initializer());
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

    const ast::BinaryExpression &add = context.require_node<ast::BinaryExpression>(context.require_initializer());
    const ast::BinaryExpression &multiply = context.require_node<ast::BinaryExpression>(add.right.as_ptr());

    CHECK(add.operation == ast::BinaryOperation::Addition);
    CHECK(multiply.operation == ast::BinaryOperation::Multiplication);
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

    const ast::BinaryExpression &outer = context.require_node<ast::BinaryExpression>(context.require_initializer());
    const ast::BinaryExpression &inner = context.require_node<ast::BinaryExpression>(outer.left.as_ptr());

    CHECK(outer.operation == ast::BinaryOperation::Subtraction);
    CHECK(inner.operation == ast::BinaryOperation::Subtraction);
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

    const ast::CallExpression &call = context.require_node<ast::CallExpression>(context.require_expression());
    CHECK(call.identifier.value == "foo");
    context.require_child_kinds(call.arguments, { ast::NodeKind::LiteralExpression, ast::NodeKind::CallExpression });
    context.require_integer_literal(*call.arguments[0], 1);

    const ast::CallExpression &inner = context.require_node<ast::CallExpression>(call.arguments[1].as_ptr());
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

    const ast::AssignStatement &assign = context.require_statement<ast::AssignStatement>();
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

    const ast::IfStatement &statement = context.require_statement<ast::IfStatement>();
    context.require_variable_expression(*statement.condition, "x");
    (void) context.require_node<ast::CompoundStatement>(statement.then_body.as_ptr());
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

    const ast::IfStatement &statement = context.require_statement<ast::IfStatement>();
    context.require_variable_expression(*statement.condition, "x");
    (void) context.require_node<ast::CompoundStatement>(statement.then_body.as_ptr());
    (void) context.require_node<ast::CompoundStatement>(statement.else_body.as_ptr());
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

    const ast::TranslationUnitDeclaration &translation_unit = context.require_unit();
    context.require_child_kinds(
        translation_unit.declarations,
        {
            ast::NodeKind::FunctionDeclaration,
            ast::NodeKind::FunctionDeclaration,
            ast::NodeKind::FunctionDeclaration,
        });

    const ast::ReturnStatement &foo_return = context.require_statement<ast::ReturnStatement>(0, 0);
    CHECK(foo_return.value == nullptr);

    const ast::ReturnStatement &bar_return = context.require_statement<ast::ReturnStatement>(1, 0);
    CHECK(bar_return.value != nullptr);
    CHECK(bar_return.value->kind == ast::NodeKind::LiteralExpression);

    const ast::ReturnStatement &baz_return = context.require_statement<ast::ReturnStatement>(2, 1);
    CHECK(baz_return.value != nullptr);
    CHECK(baz_return.value->kind == ast::NodeKind::VariableExpression);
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

    const ast::WhileStatement &statement = context.require_statement<ast::WhileStatement>();
    context.require_variable_expression(*statement.condition, "x");

    const ast::CompoundStatement &body = context.require_node<ast::CompoundStatement>(statement.body.as_ptr());
    context.require_child_kinds(body.statements, { ast::NodeKind::AssignStatement });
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
    const ast::DeclarationStatement &statement = context.require_statement<ast::DeclarationStatement>();
    CHECK(statement.declaration->kind == ast::NodeKind::VariableDeclaration);

    const ast::VariableDeclaration &declaration = static_cast<const ast::VariableDeclaration &>(*statement.declaration);
    CHECK(declaration.initializer->kind == ast::NodeKind::LiteralExpression);

    const ast::LiteralExpression &expression = static_cast<const ast::LiteralExpression &>(*declaration.initializer);
    CHECK(expression.literal->kind == ast::NodeKind::BooleanLiteral);

    const ast::BooleanLiteral &boolean_literal = static_cast<const ast::BooleanLiteral &>(*expression.literal);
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
    const ast::DeclarationStatement &statement = context.require_statement<ast::DeclarationStatement>();
    CHECK(statement.declaration->kind == ast::NodeKind::VariableDeclaration);

    const ast::VariableDeclaration &declaration = static_cast<const ast::VariableDeclaration &>(*statement.declaration);
    CHECK(declaration.initializer->kind == ast::NodeKind::LiteralExpression);

    const ast::LiteralExpression &expression = static_cast<const ast::LiteralExpression &>(*declaration.initializer);
    CHECK(expression.literal->kind == ast::NodeKind::IntegerLiteral);

    const ast::IntegerLiteral &integer_literal = static_cast<const ast::IntegerLiteral &>(*expression.literal);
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
