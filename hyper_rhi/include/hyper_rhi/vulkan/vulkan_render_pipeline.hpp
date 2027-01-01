/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

#include <hyper_core/non_null_ref_ptr.hpp>
#include <hyper_core/result.hpp>

#include "hyper_rhi/render_pipeline.hpp"
#include "hyper_rhi/vulkan/vulkan_device.hpp"

namespace he::rhi {

class VulkanRenderPipeline : public RenderPipeline {
public:
    static core::Result<core::NonNullRefPtr<VulkanRenderPipeline>>
        create(const RenderPipelineDescriptor &, const VulkanDevice &);
    ~VulkanRenderPipeline() override;

    VkPipeline raw() const { return m_raw; }

private:
    VulkanRenderPipeline(const RenderPipelineDescriptor &desc, const VkDevice device, const VkPipeline raw)
        : RenderPipeline(desc)
        , m_device(device)
        , m_raw(raw)
    {
    }

private:
    VkDevice m_device = VK_NULL_HANDLE;

    VkPipeline m_raw = VK_NULL_HANDLE;
};

} // namespace he::rhi
