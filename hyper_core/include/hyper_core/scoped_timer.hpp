/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <chrono>
#include <functional>

#include "hyper_core/types.hpp"

namespace he::core {

class ScopedTimer {
public:
    using Duration = std::chrono::duration<f32>;
    using Callback = std::function<void(const Duration &)>;

private:
    using Clock = std::chrono::steady_clock;

public:
    explicit ScopedTimer(const Callback &callback)
        : m_start_time(Clock::now())
        , m_callback(callback)
    {
        HE_ASSERT(m_callback != nullptr);
    }

    ~ScopedTimer()
    {
        const Duration duration = Clock::now() - m_start_time;
        m_callback(duration);
    }

    ScopedTimer(const ScopedTimer &) = delete;
    ScopedTimer &operator=(const ScopedTimer &) = delete;

    ScopedTimer(ScopedTimer &&) = delete;
    ScopedTimer &operator=(ScopedTimer &&) = delete;

private:
    Clock::time_point m_start_time;
    Callback m_callback;
};

} // namespace he::core
