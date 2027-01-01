/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

#include <hyper_core/non_null_ref_ptr.hpp>
#include <hyper_core/result.hpp>

#include "hyper_rhi/compute_pipeline.hpp"
#include "hyper_rhi/vulkan/vulkan_device.hpp"

namespace he::rhi {

class VulkanComputePipeline : public ComputePipeline {
public:
    static core::Result<core::NonNullRefPtr<VulkanComputePipeline>>
        create(const ComputePipelineDescriptor &, const VulkanDevice &);
    ~VulkanComputePipeline() override;

    VkPipeline raw() const { return m_raw; }

private:
    VulkanComputePipeline(const ComputePipelineDescriptor &desc, const VkDevice device, const VkPipeline raw)
        : ComputePipeline(desc)
        , m_device(device)
        , m_raw(raw)
    {
    }

private:
    VkDevice m_device = VK_NULL_HANDLE;

    VkPipeline m_raw = VK_NULL_HANDLE;
};

} // namespace he::rhi
