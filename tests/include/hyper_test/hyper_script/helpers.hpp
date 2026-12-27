/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <initializer_list>
#include <memory>
#include <span>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include <hyper_script/compiler/ast.hpp>
#include <hyper_script/compiler/diagnostics.hpp>
#include <hyper_script/compiler/semantic_analyzer.hpp>
#include <hyper_script/compiler/source_manager.hpp>
#include <hyper_script/compiler/token.hpp>

namespace he::script::test {

struct ExpectedToken {
    TokenKind kind;
    std::string_view lexeme;
    std::optional<u32> line;
    std::optional<u32> column;
};

struct ExpectedDiagnostic {
    Severity severity;
    std::string_view message;
    std::optional<std::string_view> source_text;
};

class TestContext {
public:
    explicit TestContext(std::string source);

    std::span<Token> lex();
    const ast::Node &parse();
    SemanticResult analyze();

    void require_parse_success();

    void require_token_kinds(std::initializer_list<TokenKind> expected) const;
    void require_tokens(std::initializer_list<ExpectedToken> expected) const;

    template <typename T>
    const T &require_node(const ast::Node *node) const
    {
        REQUIRE(node != nullptr);

        const T *typed_node = dynamic_cast<const T *>(node);
        REQUIRE(typed_node != nullptr);

        return *typed_node;
    }

    template <typename T>
    const T &require_node(const ast::Node &node) const
    {
        return require_node<T>(&node);
    }

    template <typename T>
    const T &require_root() const
    {
        REQUIRE(m_parsed);
        REQUIRE(m_ast != nullptr);
        return require_node<T>(*m_ast);
    }

    template <typename NodeType>
    void require_child_kinds(
        const std::vector<std::unique_ptr<NodeType>> &nodes, const std::initializer_list<ast::NodeKind> expected) const
    {
        REQUIRE(nodes.size() == expected.size());

        usize index = 0;
        for (const ast::NodeKind kind : expected) {
            CAPTURE(index);
            REQUIRE(nodes[index] != nullptr);
            CHECK(nodes[index]->kind == kind);
            ++index;
        }
    }

    const ast::TranslationUnitDeclaration &require_unit() const;
    const ast::FunctionDeclaration &require_function(usize index = 0) const;
    const ast::CompoundStatement &require_body(usize function_index = 0) const;

    template <typename T>
    const T &require_statement(const usize function_index = 0, const usize index = 0) const
    {
        const ast::CompoundStatement &body = require_body(function_index);
        REQUIRE(index < body.statements.size());
        return require_node<T>(body.statements[index].get());
    }

    const ast::Expression &require_expression() const;
    const ast::Expression &require_initializer(usize statement_index = 0) const;

    void require_integer_literal(const ast::Expression &, u32 expected) const;
    void require_type_expression(const ast::Expression &, std::string_view expected) const;
    void require_variable_expression(const ast::Expression &, std::string_view expected) const;

    void require_errors() const;
    void require_no_errors() const;

    void require_single_error(std::string_view message, std::string_view source_text) const;
    void require_diagnostics(std::initializer_list<ExpectedDiagnostic> expected) const;

private:
    static const Label *find_primary_label(const Diagnostic &);

    std::string_view find_text_at_span(const Span &) const;
    SourcePosition position_at(usize offset) const;

private:
    std::string m_source;

    SourceManager m_source_manager;
    DiagnosticEngine m_diagnostic_engine;
    SourceId m_source_id;

    std::vector<Token> m_tokens;
    std::unique_ptr<ast::Node> m_ast = nullptr;

    bool m_lexed = false;
    bool m_parsed = false;
};

} // namespace he::script::test
