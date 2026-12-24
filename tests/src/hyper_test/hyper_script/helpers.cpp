/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_test/hyper_script/helpers.hpp"

#include <algorithm>

#include <catch2/catch_test_macros.hpp>

#include <hyper_core/assertion.hpp>
#include <hyper_script/lexer.hpp>
#include <hyper_script/parser.hpp>

namespace he::script::test {

TestContext::TestContext(std::string source)
    : m_source(std::move(source))
    , m_source_id(m_source_manager.add_file("test.hyper", m_source))
{
}

std::span<Token> TestContext::lex()
{
    REQUIRE_FALSE(m_lexed);

    Lexer lexer(m_source_manager, m_diagnostic_engine, m_source_id);

    m_tokens = lexer.lex();
    m_lexed = true;

    return m_tokens;
}

const AstNode &TestContext::parse()
{
    REQUIRE(m_lexed);
    REQUIRE_FALSE(m_parsed);

    REQUIRE_FALSE(m_diagnostic_engine.has_errors());

    Parser parser(m_diagnostic_engine, m_tokens);

    m_ast = parser.parse();
    m_parsed = true;

    return *m_ast;
}

void TestContext::require_token_kinds(const std::initializer_list<TokenKind> expected) const
{
    REQUIRE(m_lexed);
    REQUIRE(m_tokens.size() == expected.size());

    usize index = 0;

    for (const TokenKind kind : expected) {
        CAPTURE(index);
        CHECK(m_tokens[index].kind == kind);
        ++index;
    }
}

void TestContext::require_tokens(const std::initializer_list<ExpectedToken> expected) const
{
    REQUIRE(m_lexed);
    REQUIRE(m_tokens.size() == expected.size());

    usize index = 0;
    for (const ExpectedToken &expected_token : expected) {
        CAPTURE(index);

        const Token &actual_token = m_tokens[index];
        CHECK(actual_token.kind == expected_token.kind);
        CHECK(actual_token.lexeme == expected_token.lexeme);

        if (expected_token.line.has_value() || expected_token.column.has_value()) {
            const SourcePosition position = position_at(actual_token.span.start_offset);

            if (expected_token.line.has_value()) {
                CHECK(position.line == expected_token.line.value());
            }

            if (expected_token.column.has_value()) {
                CHECK(position.column == expected_token.column.value());
            }
        }

        ++index;
    }
}

void TestContext::require_errors() const { REQUIRE(m_diagnostic_engine.has_errors()); }

void TestContext::require_no_errors() const { REQUIRE_FALSE(m_diagnostic_engine.has_errors()); }

void TestContext::require_single_error(const std::string_view message, const std::string_view source_text) const
{
    require_diagnostics(
        {
            ExpectedDiagnostic {
                .severity = Severity::Error,
                .message = message,
                .source_text = source_text,
            },
        });
}

void TestContext::require_diagnostics(const std::initializer_list<ExpectedDiagnostic> expected) const
{
    const std::span<const Diagnostic> actual = m_diagnostic_engine.diagnostics();
    REQUIRE(actual.size() == expected.size());

    usize index = 0;
    for (const ExpectedDiagnostic &expected_diagnostic : expected) {
        CAPTURE(index);

        const Diagnostic &actual_diagnostic = actual[index];

        CHECK(actual_diagnostic.severity == expected_diagnostic.severity);
        CHECK(actual_diagnostic.message == expected_diagnostic.message);

        if (expected_diagnostic.source_text.has_value()) {
            const Label *label = find_primary_label(actual_diagnostic);
            REQUIRE(label != nullptr);
            CHECK(find_text_at_span(label->span) == *expected_diagnostic.source_text);
        }

        ++index;
    }
}

const Label *TestContext::find_primary_label(const Diagnostic &diagnostic)
{
    const auto it = std::ranges::find_if(diagnostic.labels, [](const Label &label) {
        return label.style == LabelStyle::Primary;
    });

    if (it == diagnostic.labels.end()) {
        return nullptr;
    }

    return &*it;
}

std::string_view TestContext::find_text_at_span(const Span &span) const
{
    REQUIRE(span.source_id == m_source_id);
    REQUIRE(span.start_offset <= span.end_offset);
    REQUIRE(span.end_offset <= m_source.size());
    return std::string_view(m_source).substr(span.start_offset, span.end_offset - span.start_offset);
}

SourcePosition TestContext::position_at(const usize offset) const
{
    REQUIRE(offset <= m_source.size());
    return m_source_manager.get_position(m_source_id, offset);
}
} // namespace he::script::test
