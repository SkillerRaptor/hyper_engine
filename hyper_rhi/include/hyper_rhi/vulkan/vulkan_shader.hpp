/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

#include <hyper_core/non_null_ref_ptr.hpp>
#include <hyper_core/result.hpp>

#include "hyper_rhi/shader.hpp"
#include "hyper_rhi/vulkan/vulkan_device.hpp"

namespace he::rhi {

class VulkanShader : public Shader {
public:
    static core::Result<core::NonNullRefPtr<VulkanShader>> create(const ShaderDescriptor &, const VulkanDevice &);
    ~VulkanShader() override;

    VkShaderModule raw() const { return m_raw; }

private:
    VulkanShader(const ShaderDescriptor &desc, const VkDevice device, const VkShaderModule raw)
        : Shader(desc)
        , m_device(device)
        , m_raw(raw)
    {
    }

private:
    VkDevice m_device = VK_NULL_HANDLE;

    VkShaderModule m_raw = VK_NULL_HANDLE;
};

} // namespace he::rhi
