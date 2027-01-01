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

#include "hyper_rhi/texture.hpp"
#include "hyper_rhi/vulkan/vulkan_device.hpp"

namespace he::rhi {

class VulkanTexture : public Texture {
public:
    static core::Result<core::NonNullRefPtr<VulkanTexture>> create(const TextureDescriptor &, const VulkanDevice &);
    ~VulkanTexture() override;

    VkImage raw() const { return m_raw; }
    VmaAllocation allocation() const { return m_allocation; }

private:
    VulkanTexture(
        const TextureDescriptor &desc, const VmaAllocator allocator, const VkImage raw, const VmaAllocation allocation)
        : Texture(desc)
        , m_allocator(allocator)
        , m_raw(raw)
        , m_allocation(allocation)
    {
    }

private:
    VmaAllocator m_allocator = VK_NULL_HANDLE;

    VkImage m_raw = VK_NULL_HANDLE;
    VmaAllocation m_allocation = VK_NULL_HANDLE;
};

} // namespace he::rhi
