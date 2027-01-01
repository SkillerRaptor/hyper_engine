/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

#include <hyper_core/result.hpp>

namespace he::rhi {

class VulkanInstance {
private:
    static constexpr const char *s_validation_layer = "VK_LAYER_KHRONOS_validation";
    static constexpr const char *s_validation_extension = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

public:
    static core::Result<VulkanInstance> create();
    ~VulkanInstance();

    VulkanInstance(const VulkanInstance &) = delete;
    VulkanInstance &operator=(const VulkanInstance &) = delete;

    VulkanInstance(VulkanInstance &&other) noexcept
        : m_instance(std::exchange(other.m_instance, VK_NULL_HANDLE))
        , m_debug_messenger(std::exchange(other.m_debug_messenger, VK_NULL_HANDLE))
    {
    }

    VulkanInstance &operator=(VulkanInstance &&other) noexcept
    {
        std::swap(m_instance, other.m_instance);
        std::swap(m_debug_messenger, other.m_debug_messenger);
        return *this;
    }

    VkInstance instance() const { return m_instance; }

private:
    VulkanInstance(const VkInstance instance, const VkDebugUtilsMessengerEXT debug_messenger)
        : m_instance(instance)
        , m_debug_messenger(debug_messenger)
    {
    }

    static core::Result<bool> check_validation_layer_support();

    static VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
        VkDebugUtilsMessageSeverityFlagBitsEXT,
        VkDebugUtilsMessageTypeFlagsEXT,
        const VkDebugUtilsMessengerCallbackDataEXT *,
        void *);

private:
    VkInstance m_instance;
    VkDebugUtilsMessengerEXT m_debug_messenger;
};

} // namespace he::rhi
