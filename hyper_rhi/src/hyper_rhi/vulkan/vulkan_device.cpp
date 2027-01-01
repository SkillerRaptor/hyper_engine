/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_rhi/vulkan/vulkan_device.hpp"

#include <array>
#include <optional>

#include <SDL3/SDL_vulkan.h>

#include "hyper_rhi/vulkan/vulkan_instance.hpp"
#include "hyper_rhi/vulkan/vulkan_macros.hpp"

namespace he::rhi {

core::Result<VulkanDevice> VulkanDevice::create(const VulkanInstance &instance)
{
    core::Result<PhysicalDeviceSelection> physical_device_selection = choose_physical_device(instance);
    HE_TRY_WITH_CTX(physical_device_selection, "Failed to choose physical device");

    core::Result<LogicalDevice> logical_device = create_logical_device(physical_device_selection.value());
    HE_TRY_WITH_CTX(logical_device, "Failed to create logical device");

    core::Result<VmaAllocator> allocator
        = create_allocator(instance, physical_device_selection->physical_device, logical_device->device);
    HE_TRY_WITH_CTX(allocator, "Failed to create allocator");

    return VulkanDevice(
        physical_device_selection->physical_device,
        physical_device_selection->queue_family,
        logical_device->device,
        logical_device->queue,
        allocator.value());
}

VulkanDevice::~VulkanDevice()
{
    if (m_device != VK_NULL_HANDLE) {
        if (m_allocator != VK_NULL_HANDLE) {
            vmaDestroyAllocator(m_allocator);
        }
        vkDestroyDevice(m_device, nullptr);
    }
}

core::Result<VulkanDevice::PhysicalDeviceSelection> VulkanDevice::choose_physical_device(const VulkanInstance &instance)
{
    u32 physical_device_count = 0;
    HE_VK_CHECK(
        vkEnumeratePhysicalDevices(instance.instance(), &physical_device_count, nullptr),
        "Failed to enumerate physical devices");

    std::vector<VkPhysicalDevice> physical_devices(physical_device_count);
    HE_VK_CHECK(
        vkEnumeratePhysicalDevices(instance.instance(), &physical_device_count, physical_devices.data()),
        "Failed to enumerate physical devices");

    VkPhysicalDevice chosen_physical_device = VK_NULL_HANDLE;
    u32 chosen_queue_family = 0;
    for (const VkPhysicalDevice physical_device : physical_devices) {
        u32 queue_family_properties_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &queue_family_properties_count, nullptr);

        std::vector<VkQueueFamilyProperties> queue_family_properties(queue_family_properties_count);
        vkGetPhysicalDeviceQueueFamilyProperties(
            physical_device,
            &queue_family_properties_count,
            queue_family_properties.data());

        std::optional<u32> queue_index = std::nullopt;
        for (u32 i = 0; i < queue_family_properties.size(); ++i) {
            const VkQueueFamilyProperties properties = queue_family_properties[i];
            const bool graphics_supported = properties.queueFlags & VK_QUEUE_GRAPHICS_BIT;
            const bool presentation_supported
                = SDL_Vulkan_GetPresentationSupport(instance.instance(), physical_device, i);

            if (graphics_supported && presentation_supported) {
                queue_index = i;
                break;
            }
        }

        if (!queue_index.has_value()) {
            continue;
        }

        u32 extension_properties_count = 0;
        HE_VK_CHECK(
            vkEnumerateDeviceExtensionProperties(physical_device, nullptr, &extension_properties_count, nullptr),
            "Failed to enumerate device extension properties");

        std::vector<VkExtensionProperties> extension_properties(extension_properties_count);
        HE_VK_CHECK(
            vkEnumerateDeviceExtensionProperties(
                physical_device,
                nullptr,
                &extension_properties_count,
                extension_properties.data()),
            "Failed to enumerate device extension properties");

        bool extension_found = false;
        for (const VkExtensionProperties &properties : extension_properties) {
            if (strcmp(properties.extensionName, s_swapchain_extension) == 0) {
                extension_found = true;
                break;
            }
        }

        if (!extension_found) {
            continue;
        }

        VkPhysicalDeviceVulkan13Features features_13 = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
            .pNext = nullptr,
        };

        VkPhysicalDeviceVulkan12Features features_12 = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
            .pNext = &features_13,
        };

        VkPhysicalDeviceFeatures2 features = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &features_12,
        };

        vkGetPhysicalDeviceFeatures2(physical_device, &features);

        const std::array<VkBool32, 16> features_supported = {
            features.features.sampleRateShading,
            features_12.shaderUniformBufferArrayNonUniformIndexing,
            features_12.shaderSampledImageArrayNonUniformIndexing,
            features_12.shaderStorageBufferArrayNonUniformIndexing,
            features_12.shaderStorageImageArrayNonUniformIndexing,
            features_12.descriptorBindingUniformBufferUpdateAfterBind,
            features_12.descriptorBindingSampledImageUpdateAfterBind,
            features_12.descriptorBindingStorageImageUpdateAfterBind,
            features_12.descriptorBindingStorageBufferUpdateAfterBind,
            features_12.descriptorBindingUpdateUnusedWhilePending,
            features_12.descriptorBindingPartiallyBound,
            features_12.descriptorBindingVariableDescriptorCount,
            features_12.runtimeDescriptorArray,
            features_12.timelineSemaphore,
            features_13.synchronization2,
            features_13.dynamicRendering,
        };

        bool all_supported = true;
        for (const VkBool32 supported : features_supported) {
            if (supported == VK_FALSE) {
                all_supported = false;
                break;
            }
        }

        if (!all_supported) {
            continue;
        }

        VkPhysicalDeviceProperties device_properties = { };
        vkGetPhysicalDeviceProperties(physical_device, &device_properties);

        if (device_properties.limits.timestampPeriod == 0.0f) {
            continue;
        }

        if (device_properties.limits.timestampComputeAndGraphics == VK_FALSE) {
            continue;
        }

        // NOTE: This picks the first suitable device, maybe add selection for physical device
        chosen_physical_device = physical_device;
        chosen_queue_family = queue_index.value();
        break;
    }

    if (chosen_physical_device == VK_NULL_HANDLE) {
        return HE_ERR("Failed to find suitable physical device");
    }

    return PhysicalDeviceSelection {
        .physical_device = chosen_physical_device,
        .queue_family = chosen_queue_family,
    };
}

core::Result<VulkanDevice::LogicalDevice>
    VulkanDevice::create_logical_device(const PhysicalDeviceSelection &physical_device_selection)
{
    constexpr f32 queue_priority = 1.0f;
    const VkDeviceQueueCreateInfo queue_create_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .queueFamilyIndex = physical_device_selection.queue_family,
        .queueCount = 1,
        .pQueuePriorities = &queue_priority,
    };

    VkPhysicalDeviceVulkan13Features features_13 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = nullptr,
        .synchronization2 = VK_TRUE,
        .dynamicRendering = VK_TRUE,
    };

    VkPhysicalDeviceVulkan12Features features_12 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .pNext = &features_13,
        .shaderUniformBufferArrayNonUniformIndexing = VK_TRUE,
        .shaderSampledImageArrayNonUniformIndexing = VK_TRUE,
        .shaderStorageBufferArrayNonUniformIndexing = VK_TRUE,
        .shaderStorageImageArrayNonUniformIndexing = VK_TRUE,
        .descriptorBindingUniformBufferUpdateAfterBind = VK_TRUE,
        .descriptorBindingSampledImageUpdateAfterBind = VK_TRUE,
        .descriptorBindingStorageImageUpdateAfterBind = VK_TRUE,
        .descriptorBindingStorageBufferUpdateAfterBind = VK_TRUE,
        .descriptorBindingUpdateUnusedWhilePending = VK_TRUE,
        .descriptorBindingPartiallyBound = VK_TRUE,
        .descriptorBindingVariableDescriptorCount = VK_TRUE,
        .runtimeDescriptorArray = VK_TRUE,
        .scalarBlockLayout = VK_TRUE,
        .timelineSemaphore = VK_TRUE,
    };

    VkPhysicalDeviceFeatures2 features = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &features_12,
        .features = {
            .sampleRateShading = VK_TRUE,
        },
    };

    VkDeviceCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &features,
        .flags = 0,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queue_create_info,
        .enabledLayerCount = 0,
        .ppEnabledLayerNames = nullptr,
        .enabledExtensionCount = 1,
        .ppEnabledExtensionNames = &s_swapchain_extension,
        .pEnabledFeatures = nullptr,
    };

    VkDevice device = VK_NULL_HANDLE;
    HE_VK_CHECK(
        vkCreateDevice(physical_device_selection.physical_device, &create_info, nullptr, &device),
        "Failed to create vulkan device");
    volkLoadDevice(device);

    VkQueue queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(device, physical_device_selection.queue_family, 0, &queue);

    return LogicalDevice {
        .device = device,
        .queue = queue,
    };
}

core::Result<VmaAllocator> VulkanDevice::create_allocator(
    const VulkanInstance &instance, const VkPhysicalDevice physical_device, const VkDevice device)
{
    const VmaVulkanFunctions functions = {
        .vkGetInstanceProcAddr = vkGetInstanceProcAddr,
        .vkGetDeviceProcAddr = vkGetDeviceProcAddr,
        .vkGetPhysicalDeviceProperties = vkGetPhysicalDeviceProperties,
        .vkGetPhysicalDeviceMemoryProperties = vkGetPhysicalDeviceMemoryProperties,
        .vkAllocateMemory = vkAllocateMemory,
        .vkFreeMemory = vkFreeMemory,
        .vkMapMemory = vkMapMemory,
        .vkUnmapMemory = vkUnmapMemory,
        .vkFlushMappedMemoryRanges = vkFlushMappedMemoryRanges,
        .vkInvalidateMappedMemoryRanges = vkInvalidateMappedMemoryRanges,
        .vkBindBufferMemory = vkBindBufferMemory,
        .vkBindImageMemory = vkBindImageMemory,
        .vkGetBufferMemoryRequirements = vkGetBufferMemoryRequirements,
        .vkGetImageMemoryRequirements = vkGetImageMemoryRequirements,
        .vkCreateBuffer = vkCreateBuffer,
        .vkDestroyBuffer = vkDestroyBuffer,
        .vkCreateImage = vkCreateImage,
        .vkDestroyImage = vkDestroyImage,
        .vkCmdCopyBuffer = vkCmdCopyBuffer,
        .vkGetBufferMemoryRequirements2KHR = vkGetBufferMemoryRequirements2KHR,
        .vkGetImageMemoryRequirements2KHR = vkGetImageMemoryRequirements2KHR,
        .vkBindBufferMemory2KHR = vkBindBufferMemory2KHR,
        .vkBindImageMemory2KHR = vkBindImageMemory2KHR,
        .vkGetPhysicalDeviceMemoryProperties2KHR = vkGetPhysicalDeviceMemoryProperties2KHR,
        .vkGetDeviceBufferMemoryRequirements = vkGetDeviceBufferMemoryRequirements,
        .vkGetDeviceImageMemoryRequirements = vkGetDeviceImageMemoryRequirements,
    };

    const VmaAllocatorCreateInfo allocator_create_info = {
        .flags = 0,
        .physicalDevice = physical_device,
        .device = device,
        .preferredLargeHeapBlockSize = 0,
        .pAllocationCallbacks = nullptr,
        .pDeviceMemoryCallbacks = nullptr,
        .pHeapSizeLimit = nullptr,
        .pVulkanFunctions = &functions,
        .instance = instance.instance(),
        .vulkanApiVersion = VK_API_VERSION_1_3,
        .pTypeExternalMemoryHandleTypes = nullptr,
    };

    VmaAllocator allocator = VK_NULL_HANDLE;
    HE_VK_CHECK(vmaCreateAllocator(&allocator_create_info, &allocator), "Failed to create Vma allocator");

    return allocator;
}

} // namespace he::rhi
