/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <vulkan/vk_enum_string_helper.h>

#include <hyper_core/result.hpp>

#define HE_VK_CHECK(expression, message)                             \
    do {                                                             \
        const VkResult _result = (expression);                       \
        if (_result != VK_SUCCESS) [[unlikely]] {                    \
            return HE_ERR(message ": {}", string_VkResult(_result)); \
        }                                                            \
    } while (false)
