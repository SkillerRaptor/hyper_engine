/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

// clang-format off
#include <volk.h>
#include <vk_mem_alloc.h>
// clang-format on

#include <hyper_core/result.hpp>
#include <hyper_core/types.hpp>

namespace he::rhi {

class VulkanInstance;

class VulkanDevice {
private:
    static constexpr const char *s_swapchain_extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;

    struct PhysicalDeviceSelection {
        VkPhysicalDevice physical_device = VK_NULL_HANDLE;
        u32 queue_family = 0;
    };

    struct LogicalDevice {
        VkDevice device = VK_NULL_HANDLE;
        VkQueue queue = VK_NULL_HANDLE;
    };

public:
    static core::Result<VulkanDevice> create(const VulkanInstance &);
    ~VulkanDevice();

    VulkanDevice(const VulkanDevice &) = delete;
    VulkanDevice &operator=(const VulkanDevice &) = delete;

    VulkanDevice(VulkanDevice &&other) noexcept
        : m_physical_device(std::exchange(other.m_physical_device, VK_NULL_HANDLE))
        , m_queue_family(other.m_queue_family)
        , m_device(std::exchange(other.m_device, VK_NULL_HANDLE))
        , m_queue(std::exchange(other.m_queue, VK_NULL_HANDLE))
        , m_allocator(std::exchange(other.m_allocator, VK_NULL_HANDLE))
    {
    }

    VulkanDevice &operator=(VulkanDevice &&other) noexcept
    {
        std::swap(m_physical_device, other.m_physical_device);
        std::swap(m_queue_family, other.m_queue_family);
        std::swap(m_device, other.m_device);
        std::swap(m_queue, other.m_queue);
        std::swap(m_allocator, other.m_allocator);
        return *this;
    }

    VkPhysicalDevice physical_device() const { return m_physical_device; }
    VkDevice device() const { return m_device; }
    VmaAllocator allocator() const { return m_allocator; }

private:
    VulkanDevice(
        const VkPhysicalDevice physical_device,
        const u32 queue_family,
        const VkDevice device,
        const VkQueue queue,
        const VmaAllocator allocator)
        : m_physical_device(physical_device)
        , m_queue_family(queue_family)
        , m_device(device)
        , m_queue(queue)
        , m_allocator(allocator)
    {
    }

    static core::Result<PhysicalDeviceSelection> choose_physical_device(const VulkanInstance &);
    static core::Result<LogicalDevice> create_logical_device(const PhysicalDeviceSelection &);
    static core::Result<VmaAllocator> create_allocator(const VulkanInstance &, VkPhysicalDevice, VkDevice);

private:
    VkPhysicalDevice m_physical_device;
    u32 m_queue_family;
    VkDevice m_device;
    VkQueue m_queue;

    VmaAllocator m_allocator;
};

} // namespace he::rhi
