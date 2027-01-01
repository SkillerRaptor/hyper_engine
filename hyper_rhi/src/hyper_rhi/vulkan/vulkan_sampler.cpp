/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_rhi/vulkan/vulkan_sampler.hpp"

#include "hyper_rhi/vulkan/vulkan_conversion.hpp"
#include "hyper_rhi/vulkan/vulkan_macros.hpp"

namespace he::rhi {

core::Result<core::NonNullRefPtr<VulkanSampler>>
    VulkanSampler::create(const SamplerDescriptor &desc, const VulkanDevice &device)
{
    const VkSamplerCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .magFilter = conversion::to_vk_filter(desc.mag_filter),
        .minFilter = conversion::to_vk_filter(desc.min_filter),
        .mipmapMode = conversion::to_vk_sampler_mipmap_mode(desc.mipmap_filter),
        .addressModeU = conversion::to_vk_sampler_address_mode(desc.address_mode_u),
        .addressModeV = conversion::to_vk_sampler_address_mode(desc.address_mode_v),
        .addressModeW = conversion::to_vk_sampler_address_mode(desc.address_mode_w),
        .mipLodBias = 0.0f,
        .anisotropyEnable = VK_FALSE,
        .maxAnisotropy = 0.0,
        .compareEnable = desc.compare_enable,
        .compareOp = conversion::to_vk_compare_operation(desc.compare_operation),
        .minLod = desc.min_lod,
        .maxLod = desc.max_lod,
        .borderColor = conversion::to_vk_border_color(desc.border_color),
        .unnormalizedCoordinates = VK_FALSE,
    };

    VkSampler raw = VK_NULL_HANDLE;
    HE_VK_CHECK(vkCreateSampler(device.device(), &create_info, nullptr, &raw), "Failed to create vulkan sampler");

    return core::adopt_non_null_ref(new VulkanSampler(desc, device.device(), raw));
}

VulkanSampler::~VulkanSampler() { vkDestroySampler(m_device, m_raw, nullptr); }

} // namespace he::rhi
