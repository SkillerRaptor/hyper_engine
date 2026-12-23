/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <fmt/format.h>

#include <hyper_core/filesystem.hpp>
#include <hyper_script/diagnostics.hpp>
#include <hyper_script/lexer.hpp>
#include <hyper_script/parser.hpp>
#include <hyper_script/source_manager.hpp>

#include "hyper_test/hyper_script/ast_serializer.hpp"
#include "hyper_test/hyper_script/token_serializer.hpp"
#include "hyper_test/utilities/golden_file.hpp"
#include "hyper_test/utilities/test_case.hpp"

namespace he::test {

static bool should_update_golden_files() { return std::getenv("UPDATE_GOLDEN") != nullptr; }

static void run_pipeline_test(const std::filesystem::path &directory)
{
    const std::string name = directory.filename().string();
    const auto file
        = [&](const std::string_view extension) { return directory / fmt::format("{}{}", name, extension); };

    const std::filesystem::path source_file = file(".hyper");
    REQUIRE(std::filesystem::exists(source_file));

    const std::filesystem::path tokens_file = file(".tokens");
    REQUIRE(std::filesystem::exists(tokens_file));

    const std::filesystem::path ast_file = file(".ast");
    REQUIRE(std::filesystem::exists(ast_file));

    script::SourceManager source_manager;
    script::DiagnosticEngine diagnostic_engine;

    const script::SourceId source_id
        = source_manager.add_file(name + ".hyper", core::fs::read_to_string(source_file.string()).value());
    INFO(source_manager.get_path(source_id));
    INFO(source_manager.get_source(source_id));

    script::Lexer lexer(source_manager, diagnostic_engine, source_id);
    const std::vector<script::Token> tokens = lexer.lex();

    SECTION("Lexer Tests")
    {
        REQUIRE_FALSE(diagnostic_engine.has_errors());

        const std::string output = serialize_tokens(source_manager, tokens);
        if (should_update_golden_files()) {
            std::ofstream out(tokens_file, std::ios::binary);
            out << output;
            REQUIRE(out.good());
        }

        assert_golden_file(tokens_file, output, "Lexer");
    }

    script::Parser parser(diagnostic_engine, tokens);
    const std::unique_ptr<script::AstNode> ast = parser.parse();

    SECTION("Parser Tests")
    {
        REQUIRE_FALSE(diagnostic_engine.has_errors());

        const std::string output = serialize_ast(*ast);
        if (should_update_golden_files()) {
            std::ofstream out(ast_file, std::ios::binary);
            out << output;
            REQUIRE(out.good());
        }

        assert_golden_file(ast_file, output, "Parser");
    }
}

static const bool s_registered = [] {
    const std::filesystem::path data_path = "./test_data/hyper_script";
    if (!std::filesystem::exists(data_path)) {
        return false;
    }

    std::vector<std::filesystem::path> directories;
    if (std::filesystem::is_directory(data_path)) {
        for (const std::filesystem::directory_entry &entry : std::filesystem::directory_iterator(data_path)) {
            if (!entry.is_directory()) {
                continue;
            }

            directories.push_back(entry.path());
        }
    }

    if (directories.empty()) {
        return false;
    }

    std::ranges::sort(directories);

    for (const std::filesystem::path &directory : directories) {
        register_test("HyperScript: " + directory.filename().string(), "[hyper_script]", [directory] {
            run_pipeline_test(directory);
        });
    }

    return true;
}();

} // namespace he::test
