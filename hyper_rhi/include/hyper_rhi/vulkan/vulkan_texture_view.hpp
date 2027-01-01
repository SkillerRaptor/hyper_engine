/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

#include <hyper_core/non_null_ref_ptr.hpp>
#include <hyper_core/result.hpp>

#include "hyper_rhi/texture_view.hpp"
#include "hyper_rhi/vulkan/vulkan_device.hpp"

namespace he::rhi {

class VulkanTextureView : public TextureView {
public:
    static core::Result<core::NonNullRefPtr<VulkanTextureView>>
        create(const TextureViewDescriptor &, const VulkanDevice &);
    ~VulkanTextureView() override;

    VkImageView raw() const { return m_raw; }

private:
    VulkanTextureView(const TextureViewDescriptor &desc, const VkDevice device, const VkImageView raw)
        : TextureView(desc)
        , m_device(device)
        , m_raw(raw)
    {
    }

private:
    VkDevice m_device = VK_NULL_HANDLE;

    VkImageView m_raw = VK_NULL_HANDLE;
};

} // namespace he::rhi
