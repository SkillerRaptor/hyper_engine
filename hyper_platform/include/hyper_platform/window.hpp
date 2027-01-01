/*
 * Copyright (c) 2025-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string_view>

#include <hyper_core/non_null_own_ptr.hpp>
#include <hyper_core/result.hpp>
#include <hyper_core/types.hpp>

struct SDL_Window;

namespace he::platform {

class Window {
public:
    static core::Result<core::NonNullOwnPtr<Window>> create(std::string_view title, u32 width, u32 height);
    ~Window();

    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    Window(Window &&other) noexcept
        : m_native_handle(std::exchange(other.m_native_handle, nullptr))
    {
    }

    Window &operator=(Window &&other) noexcept
    {
        std::swap(m_native_handle, other.m_native_handle);
        return *this;
    }

    void update();

    void set_title(std::string_view);
    std::string_view title() const;

    void set_size(u32 width, u32 height);
    std::pair<u32, u32> size() const;

    void set_fullscreen(bool);
    bool is_fullscreen() const;

    void set_resizable(bool);
    bool is_resizable() const;

    bool is_close_requested() const { return m_close_requested; }

    SDL_Window *native_handle() const { return m_native_handle; }

private:
    explicit Window(SDL_Window *native_handle)
        : m_native_handle(native_handle)
    {
    }

private:
    SDL_Window *m_native_handle = nullptr;
    bool m_close_requested = false;
};

} // namespace he::platform
