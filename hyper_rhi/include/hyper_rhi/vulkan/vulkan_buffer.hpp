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

#include <hyper_core/non_null_ref_ptr.hpp>
#include <hyper_core/result.hpp>

#include "hyper_rhi/buffer.hpp"
#include "hyper_rhi/vulkan/vulkan_device.hpp"

namespace he::rhi {

class VulkanBuffer : public Buffer {
public:
    static core::Result<core::NonNullRefPtr<VulkanBuffer>> create(const BufferDescriptor &, const VulkanDevice &);
    ~VulkanBuffer() override;

    VkBuffer raw() const { return m_raw; }
    VmaAllocation allocation() const { return m_allocation; }

private:
    VulkanBuffer(
        const BufferDescriptor &desc, const VmaAllocator allocator, const VkBuffer raw, const VmaAllocation allocation)
        : Buffer(desc)
        , m_allocator(allocator)
        , m_raw(raw)
        , m_allocation(allocation)
    {
    }

private:
    VmaAllocator m_allocator = VK_NULL_HANDLE;

    VkBuffer m_raw = VK_NULL_HANDLE;
    VmaAllocation m_allocation = VK_NULL_HANDLE;
};

} // namespace he::rhi
