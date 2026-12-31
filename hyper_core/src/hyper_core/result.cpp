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

    for (usize i = contexts.size() - 1; i > 0; --i) {
        HE_ERROR("  {}: {}", contexts.size() - 1 - i, contexts[i - 1]);
    }

    HE_ERROR("  {}: {}", contexts.size() - 1, message);
}

} // namespace he::core
