/*
 * Copyright (c) 2027-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_rhi/vulkan/vulkan_descriptors.hpp"

#include <array>

#include <hyper_core/assertion.hpp>

#include "hyper_rhi/vulkan/vulkan_device.hpp"
#include "hyper_rhi/vulkan/vulkan_macros.hpp"

namespace he::rhi {

struct DescriptorBinding {
    VkDescriptorType type = VK_DESCRIPTOR_TYPE_MAX_ENUM;
    u32 descriptor_count = 0;
    VkDescriptorSetLayout *layout = nullptr;
    VkDescriptorSet *set = nullptr;
};

core::Result<VulkanDescriptors> VulkanDescriptors::create(const VulkanDevice &device)
{
    static constexpr u32 s_requested_descriptor_count = 1000;

    VkDescriptorSetLayout storage_buffer_layout = VK_NULL_HANDLE;
    VkDescriptorSet storage_buffer_set = VK_NULL_HANDLE;

    VkDescriptorSetLayout sampled_image_layout = VK_NULL_HANDLE;
    VkDescriptorSet sampled_image_set = VK_NULL_HANDLE;

    VkDescriptorSetLayout storage_image_layout = VK_NULL_HANDLE;
    VkDescriptorSet storage_image_set = VK_NULL_HANDLE;

    VkDescriptorSetLayout sampler_layout = VK_NULL_HANDLE;
    VkDescriptorSet sampler_set = VK_NULL_HANDLE;

    std::array<DescriptorBinding, 4> bindings = {
        DescriptorBinding {
            .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .descriptor_count = s_requested_descriptor_count,
            .layout = &storage_buffer_layout,
            .set = &storage_buffer_set,
        },
        DescriptorBinding {
            .type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
            .descriptor_count = s_requested_descriptor_count,
            .layout = &sampled_image_layout,
            .set = &sampled_image_set,
        },
        DescriptorBinding {
            .type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
            .descriptor_count = s_requested_descriptor_count,
            .layout = &storage_image_layout,
            .set = &storage_image_set,
        },
        DescriptorBinding {
            .type = VK_DESCRIPTOR_TYPE_SAMPLER,
            .descriptor_count = s_requested_descriptor_count,
            .layout = &sampler_layout,
            .set = &sampler_set,
        },
    };

    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(device.physical_device(), &properties);

    std::array<VkDescriptorPoolSize, 4> pool_sizes;
    for (usize i = 0; i < bindings.size(); ++i) {
        u32 limit = 0;
        switch (bindings[i].type) {
        case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:
            limit = properties.limits.maxDescriptorSetStorageBuffers;
            break;
        case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
            limit = properties.limits.maxDescriptorSetSampledImages;
            break;
        case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:
            limit = properties.limits.maxDescriptorSetStorageImages;
            break;
        case VK_DESCRIPTOR_TYPE_SAMPLER:
            limit = properties.limits.maxDescriptorSetSamplers;
            break;
        default:
            HE_UNREACHABLE();
        }

        HE_ASSERT(limit > 0);

        bindings[i].descriptor_count = std::min(bindings[i].descriptor_count, limit);

        pool_sizes[i] = VkDescriptorPoolSize {
            .type = bindings[i].type,
            .descriptorCount = bindings[i].descriptor_count,
        };
    }

    const VkDescriptorPoolCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .pNext = nullptr,
        .flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,
        .maxSets = static_cast<u32>(pool_sizes.size()),
        .poolSizeCount = static_cast<u32>(pool_sizes.size()),
        .pPoolSizes = pool_sizes.data(),
    };

    VkDescriptorPool descriptor_pool = VK_NULL_HANDLE;
    HE_VK_CHECK(
        vkCreateDescriptorPool(device.device(), &create_info, nullptr, &descriptor_pool),
        "Failed to create vulkan descriptor pool");

    for (const DescriptorBinding &binding : bindings) {
        const VkDescriptorSetLayoutBinding layout_binding = {
            .binding = 0,
            .descriptorType = binding.type,
            .descriptorCount = binding.descriptor_count,
            .stageFlags = VK_SHADER_STAGE_ALL,
            .pImmutableSamplers = nullptr,
        };

        constexpr VkDescriptorBindingFlags binding_flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT
            | VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;

        const VkDescriptorSetLayoutBindingFlagsCreateInfo binding_flags_info = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
            .pNext = nullptr,
            .bindingCount = 1,
            .pBindingFlags = &binding_flags,
        };

        const VkDescriptorSetLayoutCreateInfo layout_create_info = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .pNext = &binding_flags_info,
            .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
            .bindingCount = 1,
            .pBindings = &layout_binding,
        };

        HE_VK_CHECK(
            vkCreateDescriptorSetLayout(device.device(), &layout_create_info, nullptr, binding.layout),
            "Failed to create vulkan descriptor set layout");

        const VkDescriptorSetVariableDescriptorCountAllocateInfo variable_count_info = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO,
            .pNext = nullptr,
            .descriptorSetCount = 1,
            .pDescriptorCounts = &binding.descriptor_count,
        };

        const VkDescriptorSetAllocateInfo set_allocate_info = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .pNext = &variable_count_info,
            .descriptorPool = descriptor_pool,
            .descriptorSetCount = 1,
            .pSetLayouts = binding.layout,
        };

        HE_VK_CHECK(
            vkAllocateDescriptorSets(device.device(), &set_allocate_info, binding.set),
            "Failed to allocate vulkan descriptor set");
    }

    return VulkanDescriptors(
        device.device(),
        descriptor_pool,
        storage_buffer_layout,
        storage_buffer_set,
        sampled_image_layout,
        sampled_image_set,
        storage_image_layout,
        storage_image_set,
        sampler_layout,
        sampler_set);
}

VulkanDescriptors::~VulkanDescriptors()
{
    if (m_device != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(m_device, m_sampler_layout, nullptr);
        vkDestroyDescriptorSetLayout(m_device, m_storage_image_layout, nullptr);
        vkDestroyDescriptorSetLayout(m_device, m_sampled_image_layout, nullptr);
        vkDestroyDescriptorSetLayout(m_device, m_storage_buffer_layout, nullptr);
        vkDestroyDescriptorPool(m_device, m_descriptor_pool, nullptr);
    }
}

} // namespace he::rhi
