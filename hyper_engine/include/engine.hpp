/*
 * Copyright (c) 2025-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <hyper_core/own_ptr.hpp>
#include <hyper_core/result.hpp>
#include <hyper_platform/input.hpp>
#include <hyper_platform/window.hpp>
#include <hyper_rhi/graphics_device.hpp>

namespace he {

class Engine {
private:
    struct File {
        std::string path;
        std::string source;
    };

public:
    static core::Result<Engine> create();
    ~Engine() = default;

    Engine(const Engine &) = delete;
    Engine &operator=(const Engine &) = delete;

    Engine(Engine &&) noexcept = default;
    Engine &operator=(Engine &&) noexcept = default;

    void run();

private:
    Engine(core::NonNullOwnPtr<platform::Window> window, core::NonNullOwnPtr<rhi::GraphicsDevice> graphics_device)
        : m_window(std::move(window))
        , m_graphics_device(std::move(graphics_device))
    {
    }

    void fixed_update(f32 delta_time);
    void update(f32 delta_time);
    void render() const;

    static void compile(const File &, bool dump);

private:
    core::NonNullOwnPtr<platform::Window> m_window;
    platform::Input m_input;

    core::NonNullOwnPtr<rhi::GraphicsDevice> m_graphics_device;

    bool m_running = true;
};

} // namespace he
