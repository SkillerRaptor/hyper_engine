/*
 * Copyright (c) 2025-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "engine.hpp"

#include <chrono>

#include <hyper_core/assertion.hpp>
#include <hyper_core/logger.hpp>
#include <hyper_script/compiler/debug.hpp>
#include <hyper_script/compiler/diagnostics.hpp>
#include <hyper_script/compiler/lexer.hpp>
#include <hyper_script/compiler/parser.hpp>
#include <hyper_script/compiler/semantic_analyzer.hpp>
#include <hyper_script/compiler/source_manager.hpp>

namespace he {

core::Result<Engine> Engine::create()
{
    const std::chrono::time_point<std::chrono::steady_clock> start_time = std::chrono::steady_clock::now();

    core::Result<core::NonNullOwnPtr<platform::Window>> window = platform::Window::create("HyperEngine", 1280, 720);
    HE_TRY_WITH_CTX(window, "Failed to create window");

    core::Result<core::NonNullOwnPtr<rhi::GraphicsDevice>> graphics_device
        = rhi::GraphicsDevice::create(rhi::GraphicsApi::Vulkan, *window.value());
    HE_TRY_WITH_CTX(graphics_device, "Failed to create graphics device");

    constexpr std::string_view source = R"(
        def print(value: i32) {
        }

        def foo() {
            let x = 10;
            print(x);
        }
    )";

    compile(
        {
            .path = "./test.hyper",
            .source = std::string(source),
        },
        false);

    const std::chrono::time_point<std::chrono::steady_clock> end_time = std::chrono::steady_clock::now();
    const std::chrono::duration<f32> elapsed_seconds = end_time - start_time;

    HE_INFO("Completed engine initialization (time={:.2}s)", elapsed_seconds.count());

    return Engine(std::move(window.value()), std::move(graphics_device.value()));
}

void Engine::run()
{
    constexpr f32 delta_time = 1.0f / 60.0f;

    f32 total_time = 0.0f;
    f32 accumulator = 0.0f;
    std::chrono::time_point<std::chrono::steady_clock> current_time = std::chrono::steady_clock::now();
    while (!m_window->is_close_requested()) {
        const std::chrono::time_point<std::chrono::steady_clock> new_time = std::chrono::steady_clock::now();
        const std::chrono::duration<f32> frame_time = new_time - current_time;
        current_time = new_time;

        accumulator += frame_time.count();

        m_window->update();
        m_input.update();

        while (accumulator >= delta_time) {
            // Fixed Update
            fixed_update(delta_time);

            accumulator -= delta_time;
            total_time += delta_time;
        }

        // Update
        update(delta_time);

        // Render
        render();
    }
}

void Engine::fixed_update(const f32 delta_time) { (void) delta_time; }

void Engine::update(const f32 delta_time) { (void) delta_time; }

void Engine::render() const { }

void Engine::compile(const File &file, const bool dump)
{
    const std::chrono::time_point<std::chrono::steady_clock> start_time = std::chrono::steady_clock::now();

    script::SourceManager source_manager;
    script::DiagnosticEngine diagnostic_engine;
    const script::DiagnosticRenderer renderer(source_manager);

    const script::SourceId source_id = source_manager.add_file(file.path, file.source);

    const std::chrono::time_point<std::chrono::steady_clock> lexing_start_time = std::chrono::steady_clock::now();

    script::Lexer lexer(source_manager, diagnostic_engine, source_id);
    const std::vector<script::Token> tokens = lexer.lex();
    if (diagnostic_engine.has_errors()) {
        renderer.render_all(diagnostic_engine.diagnostics());
        return;
    }

    const std::chrono::time_point<std::chrono::steady_clock> lexing_end_time = std::chrono::steady_clock::now();

    if (dump) {
        script::dump_tokens(tokens);
    }

    const std::chrono::time_point<std::chrono::steady_clock> parsing_start_time = std::chrono::steady_clock::now();

    script::Parser parser(diagnostic_engine, tokens);
    core::OwnPtr<script::ast::Node> ast = parser.parse();
    if (diagnostic_engine.has_errors()) {
        renderer.render_all(diagnostic_engine.diagnostics());
        return;
    }

    const std::chrono::time_point<std::chrono::steady_clock> parsing_end_time = std::chrono::steady_clock::now();

    if (dump) {
        script::dump_ast(*ast);
    }

    const std::chrono::time_point<std::chrono::steady_clock> semantic_start_time = std::chrono::steady_clock::now();

    script::SemanticAnalyzer semantic_analyzer(diagnostic_engine, *ast);
    semantic_analyzer.analyze();
    if (diagnostic_engine.has_errors()) {
        renderer.render_all(diagnostic_engine.diagnostics());
        return;
    }

    const std::chrono::time_point<std::chrono::steady_clock> semantic_end_time = std::chrono::steady_clock::now();

    const std::chrono::time_point<std::chrono::steady_clock> end_time = std::chrono::steady_clock::now();
    const std::chrono::duration<f32> lexing_elapsed_seconds = lexing_end_time - lexing_start_time;
    const std::chrono::duration<f32> parsing_elapsed_seconds = parsing_end_time - parsing_start_time;
    const std::chrono::duration<f32> semantic_elapsed_seconds = semantic_end_time - semantic_start_time;
    const std::chrono::duration<f32> elapsed_seconds = end_time - start_time;

    HE_INFO(
        "Completed compilation of {} (lexing={:.2}s, parsing={:.2}s, semantic={:.2}s, total={:.2}s)",
        file.path,
        lexing_elapsed_seconds.count(),
        parsing_elapsed_seconds.count(),
        semantic_elapsed_seconds.count(),
        elapsed_seconds.count());
}

} // namespace he
