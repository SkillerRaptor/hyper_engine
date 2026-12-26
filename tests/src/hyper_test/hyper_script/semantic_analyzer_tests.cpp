/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include <catch2/catch_test_macros.hpp>

#include "hyper_test/hyper_script/helpers.hpp"

namespace he::script::test {

TEST_CASE("Semantic Analyzer: Duplicate functions", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def duplicate_function() {}
        def duplicate_function() {}
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("the name 'duplicate_function' is defined multiple times", "duplicate_function");
}

TEST_CASE("Semantic Analyzer: Duplicate parameters", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def duplicate_parameter(one: bool, one: i32) {}
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("parameter 'one' is defined multiple times", "one");
}

TEST_CASE("Semantic Analyzer: Duplicate local variables", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value: i32 = 1;
            let value: i32 = 2;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("the name 'value' is already defined in this scope", "value");
}

TEST_CASE("Semantic Analyzer: Unknown parameter type", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test(value: Foo) {}
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("unknown type 'Foo'", "Foo");
}

TEST_CASE("Semantic Analyzer: Unknown return type", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() -> Foo {
            return 0;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("unknown type 'Foo'", "Foo");
}

TEST_CASE("Semantic Analyzer: Unknown variable type", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value: Foo = 0;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("unknown type 'Foo'", "Foo");
}

TEST_CASE("Semantic Analyzer: Void variable type", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value: void = 0;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("initializer type mismatch", "0");
}

TEST_CASE("Semantic Analyzer: Undefined variable", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value = missing;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("use of undefined variable 'missing'", "missing");
}

TEST_CASE("Semantic Analyzer: Multiple undefined variables", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value = missing_a + missing_b;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_diagnostics(
        {
            { .severity = Severity::Error,
              .message = "use of undefined variable 'missing_a'",
              .source_text = "missing_a" },
            { .severity = Severity::Error,
              .message = "use of undefined variable 'missing_b'",
              .source_text = "missing_b" },
        });
}

TEST_CASE("Semantic Analyzer: Function used as variable", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def foo() {}

        def test() {
            let value = foo;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("function cannot be used as a variable", "foo");
}

TEST_CASE("Semantic Analyzer: Assignment to function", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def foo() {}

        def test() {
            foo = 1;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("cannot assign to a function", "foo");
}

TEST_CASE("Semantic Analyzer: Boolean initializer type mismatch", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value: bool = 1;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("initializer type mismatch", "1");
}

TEST_CASE("Semantic Analyzer: Integer initializer type mismatch", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value: i32 = true;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("initializer type mismatch", "true");
}

TEST_CASE("Semantic Analyzer: Assignment type mismatch", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value: i32 = 0;
            value = false;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("assignment type mismatch", "false");
}

TEST_CASE("Semantic Analyzer: Binary operand type mismatch", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let a = 1;
            let b = false;
            let value = a + b;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("binary expression operands must have the same type", "a + b");
}

TEST_CASE("Semantic Analyzer: Invalid arithmetic operand types", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value = true + false;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("arithmetic operators require integer operands", "true + false");
}

TEST_CASE("Semantic Analyzer: Invalid relational operand types", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value = true < false;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("relational operators require integer operands", "true < false");
}

TEST_CASE("Semantic Analyzer: Undefined function", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            missing();
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("use of undefined function 'missing'", "missing");
}

TEST_CASE("Semantic Analyzer: Calling a variable", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            let value: i32 = 1;
            value();
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("'value' is not a function", "value");
}

TEST_CASE("Semantic Analyzer: Incorrect function argument count", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def bar() {}

        def test() {
            bar(1);
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("function 'bar' expects 0 argument(s), but 1 were provided", "bar(1)");
}

TEST_CASE("Semantic Analyzer: Incorrect function argument type", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def baz(one: bool, two: i32) {}

        def test() {
            baz(true, false);
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("argument 2 has an incompatible type", "false");
}

TEST_CASE("Semantic Analyzer: Return value from void function", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            return 0;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("void function cannot return a value", "0");
}

TEST_CASE("Semantic Analyzer: Missing return value", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() -> i32 {
            return;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("non-void function must return a value", "return;");
}

TEST_CASE("Semantic Analyzer: Return type mismatch", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() -> bool {
            return 0;
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("return type mismatch", "0");
}

TEST_CASE("Semantic Analyzer: Non-boolean if condition", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            if (1) {}
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("if condition must have type 'bool'", "1");
}

TEST_CASE("Semantic Analyzer: Non-boolean while condition", "[hyper_script][semantic_analyzer]")
{
    TestContext context(R"(
        def test() {
            while (1) {}
        }
    )");

    context.require_parse_success();
    context.analyze();

    context.require_single_error("while condition must have type 'bool'", "1");
}

} // namespace he::script::test
