/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_rhi/vulkan/vulkan_buffer.hpp"

#include "hyper_rhi/vulkan/vulkan_conversion.hpp"
#include "hyper_rhi/vulkan/vulkan_macros.hpp"

namespace he::rhi {

core::Result<core::NonNullRefPtr<VulkanBuffer>>
    VulkanBuffer::create(const BufferDescriptor &desc, const VulkanDevice &device)
{
    const VkBufferCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .size = desc.size,
        .usage = conversion::to_vk_buffer_usage(desc.usage),
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = nullptr,
    };

    const VmaAllocationCreateFlags flags
        = desc.initial_data.empty() ? 0 : VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    const VmaAllocationCreateInfo allocation_create_info = {
        .flags = flags,
        .usage = VMA_MEMORY_USAGE_AUTO,
        .requiredFlags = 0,
        .preferredFlags = 0,
        .memoryTypeBits = 0,
        .pool = VK_NULL_HANDLE,
        .pUserData = nullptr,
        .priority = 0,
    };

    VkBuffer raw = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    HE_VK_CHECK(
        vmaCreateBuffer(device.allocator(), &create_info, &allocation_create_info, &raw, &allocation, nullptr),
        "Failed to create vulkan buffer");

    if (!desc.initial_data.empty()) {
        void *ptr = nullptr;
        HE_VK_CHECK(vmaMapMemory(device.allocator(), allocation, &ptr), "Failed to map vulkan buffer memory");
        memcpy(ptr, desc.initial_data.data(), desc.initial_data.size());
        vmaFlushAllocation(device.allocator(), allocation, 0, VK_WHOLE_SIZE);
        vmaUnmapMemory(device.allocator(), allocation);
    }

    return core::adopt_non_null_ref(new VulkanBuffer(desc, device.allocator(), raw, allocation));
}

VulkanBuffer::~VulkanBuffer() { vmaDestroyBuffer(m_allocator, m_raw, m_allocation); }

} // namespace he::rhi
