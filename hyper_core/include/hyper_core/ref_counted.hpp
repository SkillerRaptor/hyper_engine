/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <atomic>

#include "hyper_core/assertion.hpp"
#include "hyper_core/types.hpp"

namespace he::core {

class RefCounted {
public:
    RefCounted(const RefCounted &) = delete;
    RefCounted &operator=(const RefCounted &) = delete;

    void ref() const { ++m_count; }

    void unref() const
    {
        HE_ASSERT(m_count > 0);

        --m_count;
        if (m_count == 0) {
            delete this;
        }
    }

protected:
    RefCounted() = default;
    virtual ~RefCounted() = default;

private:
    mutable std::atomic<u32> m_count = 0;
};

} // namespace he::core
