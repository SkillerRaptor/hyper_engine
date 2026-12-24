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

#include <hyper_script/ast.hpp>
#include <hyper_script/diagnostics.hpp>
#include <hyper_script/source_manager.hpp>
#include <hyper_script/token.hpp>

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
    const AstNode &parse();

    void require_token_kinds(std::initializer_list<TokenKind> expected) const;
    void require_tokens(std::initializer_list<ExpectedToken> expected) const;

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
    std::unique_ptr<AstNode> m_ast = nullptr;

    bool m_lexed = false;
    bool m_parsed = false;
};

} // namespace he::script::test
