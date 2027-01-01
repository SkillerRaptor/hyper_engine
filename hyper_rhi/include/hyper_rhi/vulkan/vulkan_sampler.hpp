/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

#include <hyper_core/non_null_ref_ptr.hpp>
#include <hyper_core/result.hpp>

#include "hyper_rhi/sampler.hpp"
#include "hyper_rhi/vulkan/vulkan_device.hpp"

namespace he::rhi {

class VulkanSampler : public Sampler {
public:
    static core::Result<core::NonNullRefPtr<VulkanSampler>> create(const SamplerDescriptor &, const VulkanDevice &);
    ~VulkanSampler() override;

    VkSampler raw() const { return m_raw; }

private:
    VulkanSampler(const SamplerDescriptor &desc, const VkDevice device, const VkSampler raw)
        : Sampler(desc)
        , m_device(device)
        , m_raw(raw)
    {
    }

private:
    VkDevice m_device = VK_NULL_HANDLE;

    VkSampler m_raw = VK_NULL_HANDLE;
};

} // namespace he::rhi
