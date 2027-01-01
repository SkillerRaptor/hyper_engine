/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_rhi/vulkan/vulkan_shader.hpp"

#include "hyper_rhi/vulkan/vulkan_macros.hpp"

namespace he::rhi {

core::Result<core::NonNullRefPtr<VulkanShader>>
    VulkanShader::create(const ShaderDescriptor &desc, const VulkanDevice &device)
{
    const VkShaderModuleCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .codeSize = desc.byte_code.size(),
        .pCode = reinterpret_cast<const uint32_t *>(desc.byte_code.data()),
    };

    VkShaderModule raw = VK_NULL_HANDLE;
    HE_VK_CHECK(
        vkCreateShaderModule(device.device(), &create_info, nullptr, &raw),
        "Failed to create vulkan shader module");

    return core::adopt_non_null_ref(new VulkanShader(desc, device.device(), raw));
}

VulkanShader::~VulkanShader() { vkDestroyShaderModule(m_device, m_raw, nullptr); }

} // namespace he::rhi
