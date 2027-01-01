/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

#include <hyper_core/non_null_ref_ptr.hpp>
#include <hyper_core/result.hpp>

#include "hyper_rhi/pipeline_layout.hpp"
#include "hyper_rhi/vulkan/vulkan_descriptors.hpp"
#include "hyper_rhi/vulkan/vulkan_device.hpp"

namespace he::rhi {

class VulkanPipelineLayout : public PipelineLayout {
public:
    static core::Result<core::NonNullRefPtr<VulkanPipelineLayout>>
        create(const PipelineLayoutDescriptor &, const VulkanDevice &, const VulkanDescriptors &);
    ~VulkanPipelineLayout() override;

    VkPipelineLayout raw() const { return m_raw; }

private:
    VulkanPipelineLayout(const PipelineLayoutDescriptor &desc, const VkDevice device, const VkPipelineLayout raw)
        : PipelineLayout(desc)
        , m_device(device)
        , m_raw(raw)
    {
    }

private:
    VkDevice m_device = VK_NULL_HANDLE;

    VkPipelineLayout m_raw = VK_NULL_HANDLE;
};

} // namespace he::rhi
