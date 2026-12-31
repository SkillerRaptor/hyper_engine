/*
 * Copyright (c) 2025-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include <hyper_core/logger.hpp>

#include "engine.hpp"

int main()
{
#if HE_DEBUG_BUILD
    he::core::logger::initialize(he::core::logger::Level::Debug);
#else
    he::core::logger::initialize(he::core::logger::Level::Info);
#endif

    // TODO: Parse command line arguments

    he::core::Result<he::Engine> engine = he::Engine::create();
    if (!engine.has_value()) {
        engine.error().print();
        return EXIT_FAILURE;
    }

    engine->run();

    return EXIT_SUCCESS;
}
