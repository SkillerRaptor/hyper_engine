/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_rhi/vulkan/vulkan_pipeline_layout.hpp"

#include <array>

#include "hyper_rhi/vulkan/vulkan_macros.hpp"

namespace he::rhi {

core::Result<core::NonNullRefPtr<VulkanPipelineLayout>> VulkanPipelineLayout::create(
    const PipelineLayoutDescriptor &desc, const VulkanDevice &device, const VulkanDescriptors &descriptors)
{
    const VkPushConstantRange push_constant_range = {
        .stageFlags = VK_SHADER_STAGE_ALL,
        .offset = 0,
        .size = desc.push_constant_size,
    };

    const std::array<VkDescriptorSetLayout, 4> descriptor_set_layouts = {
        descriptors.storage_buffer_layout(),
        descriptors.sampled_image_layout(),
        descriptors.storage_image_layout(),
        descriptors.sampler_layout(),
    };

    const VkPipelineLayoutCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .setLayoutCount = static_cast<u32>(descriptor_set_layouts.size()),
        .pSetLayouts = descriptor_set_layouts.data(),
        .pushConstantRangeCount = static_cast<u32>(desc.push_constant_size == 0 ? 0 : 1),
        .pPushConstantRanges = desc.push_constant_size == 0 ? nullptr : &push_constant_range,
    };

    VkPipelineLayout raw = VK_NULL_HANDLE;
    HE_VK_CHECK(
        vkCreatePipelineLayout(device.device(), &create_info, nullptr, &raw),
        "Failed to create vulkan pipeline layout");

    return core::adopt_non_null_ref(new VulkanPipelineLayout(desc, device.device(), raw));
}

VulkanPipelineLayout::~VulkanPipelineLayout() { vkDestroyPipelineLayout(m_device, m_raw, nullptr); }

} // namespace he::rhi
