/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_test/utilities/dynamic_test_invoker.hpp"

namespace he::test {

void DynamicTestInvoker::invoke() const { m_test_callback(); }

Catch::Detail::unique_ptr<DynamicTestInvoker> create_dynamic_test_invoker(std::function<void()> test_callback)
{
    return Catch::Detail::make_unique<DynamicTestInvoker>(std::move(test_callback));
}

} // namespace he::test
