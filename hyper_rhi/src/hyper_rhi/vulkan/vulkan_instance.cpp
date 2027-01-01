/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_rhi/vulkan/vulkan_instance.hpp"

#include <SDL3/SDL_vulkan.h>

#include <hyper_core/logger.hpp>

#include "hyper_rhi/vulkan/vulkan_macros.hpp"

namespace he::rhi {

core::Result<VulkanInstance> VulkanInstance::create()
{
    core::Result<bool> validation_supported = check_validation_layer_support();
    HE_TRY_WITH_CTX(validation_supported, "Failed to check for validation layer support");

    constexpr VkApplicationInfo application_info = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pNext = nullptr,
        .pApplicationName = "HyperEngine",
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = "HyperEngine",
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .apiVersion = VK_API_VERSION_1_4,
    };

    constexpr VkDebugUtilsMessengerCreateInfoEXT debug_create_info = {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .pNext = nullptr,
        .flags = 0,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT
            | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debug_callback,
        .pUserData = nullptr,
    };

    u32 required_extension_count = 0;
    const char *const *required_instance_extensions = SDL_Vulkan_GetInstanceExtensions(&required_extension_count);

    std::vector<const char *> extensions(
        required_instance_extensions,
        required_instance_extensions + required_extension_count);

    if (validation_supported) {
        extensions.push_back(s_validation_extension);
    }

    VkInstanceCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .pApplicationInfo = &application_info,
        .enabledLayerCount = 1,
        .ppEnabledLayerNames = &s_validation_layer,
        .enabledExtensionCount = static_cast<u32>(extensions.size()),
        .ppEnabledExtensionNames = extensions.data(),
    };

    if (validation_supported.value()) {
        create_info.pNext = &debug_create_info;
    }

    VkInstance instance = VK_NULL_HANDLE;
    HE_VK_CHECK(vkCreateInstance(&create_info, nullptr, &instance), "Failed to create vulkan instance");
    volkLoadInstance(instance);

    VkDebugUtilsMessengerEXT debug_messenger = VK_NULL_HANDLE;
    if (validation_supported.value()) {
        HE_VK_CHECK(
            vkCreateDebugUtilsMessengerEXT(instance, &debug_create_info, nullptr, &debug_messenger),
            "Failed to create vulkan debug messenger");
    }

    return VulkanInstance(instance, debug_messenger);
}

VulkanInstance::~VulkanInstance()
{
    if (m_instance != VK_NULL_HANDLE) {
        if (m_debug_messenger != VK_NULL_HANDLE) {
            vkDestroyDebugUtilsMessengerEXT(m_instance, m_debug_messenger, nullptr);
        }

        vkDestroyInstance(m_instance, nullptr);
    }
}

core::Result<bool> VulkanInstance::check_validation_layer_support()
{
    u32 layer_count = 0;
    HE_VK_CHECK(
        vkEnumerateInstanceLayerProperties(&layer_count, nullptr),
        "Failed to enumerate instance layer properties");

    std::vector<VkLayerProperties> layer_properties(layer_count);
    HE_VK_CHECK(
        vkEnumerateInstanceLayerProperties(&layer_count, layer_properties.data()),
        "Failed to enumerate instance layer properties");

    bool found_layer = false;
    for (const VkLayerProperties &properties : layer_properties) {
        if (strcmp(properties.layerName, s_validation_layer) == 0) {
            found_layer = true;
            break;
        }
    }

    if (!found_layer) {
        return false;
    }

    u32 extension_count = 0;
    HE_VK_CHECK(
        vkEnumerateInstanceExtensionProperties(nullptr, &extension_count, nullptr),
        "Failed to enumerate instance extension properties");

    std::vector<VkExtensionProperties> extension_properties(extension_count);
    HE_VK_CHECK(
        vkEnumerateInstanceExtensionProperties(nullptr, &extension_count, extension_properties.data()),
        "Failed to enumerate instance extension properties");

    bool found_extension = false;
    for (const VkExtensionProperties &properties : extension_properties) {
        if (strcmp(properties.extensionName, s_validation_extension) == 0) {
            found_extension = true;
            break;
        }
    }

    if (!found_extension) {
        return false;
    }

    return true;
}

VKAPI_ATTR VkBool32 VKAPI_CALL VulkanInstance::debug_callback(
    const VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    const VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT *callback_data,
    void *)
{
    switch (severity) {
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
        HE_TRACE("{}", callback_data->pMessage);
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
        HE_INFO("{}", callback_data->pMessage);
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
        HE_WARN("{}", callback_data->pMessage);
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        HE_ERROR("{}", callback_data->pMessage);
        break;
    default:
        break;
    }

    return VK_FALSE;
}

} // namespace he::rhi
