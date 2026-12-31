/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_core/result.hpp"

#include "hyper_core/logger.hpp"

namespace he::core {

void Error::print() const
{
    if (contexts.empty()) {
        HE_ERROR("{}", message);
        return;
    }

    HE_ERROR("{}", contexts.back());
    HE_ERROR("");
    HE_ERROR("Caused by:");

    usize i = 0;
    for (auto it = contexts.rbegin() + 1; it != contexts.rend(); ++it) {
        HE_ERROR("  {}: {}", i, *it);
        ++i;
    }

    HE_ERROR("  {}: {}", i, message);
}

} // namespace he::core
