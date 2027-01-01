/*
 * Copyright (c) 2027-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

#include <hyper_core/result.hpp>

namespace he::rhi {

class VulkanDevice;

class VulkanDescriptors {
public:
    static core::Result<VulkanDescriptors> create(const VulkanDevice &);
    ~VulkanDescriptors();

    VulkanDescriptors(const VulkanDescriptors &) = delete;
    VulkanDescriptors &operator=(const VulkanDescriptors &) = delete;

    VulkanDescriptors(VulkanDescriptors &&other) noexcept
        : m_device(std::exchange(other.m_device, VK_NULL_HANDLE))
        , m_descriptor_pool(std::exchange(other.m_descriptor_pool, VK_NULL_HANDLE))
        , m_storage_buffer_layout(std::exchange(other.m_storage_buffer_layout, VK_NULL_HANDLE))
        , m_storage_buffer_set(std::exchange(other.m_storage_buffer_set, VK_NULL_HANDLE))
        , m_sampled_image_layout(std::exchange(other.m_sampled_image_layout, VK_NULL_HANDLE))
        , m_sampled_image_set(std::exchange(other.m_sampled_image_set, VK_NULL_HANDLE))
        , m_storage_image_layout(std::exchange(other.m_storage_image_layout, VK_NULL_HANDLE))
        , m_storage_image_set(std::exchange(other.m_storage_image_set, VK_NULL_HANDLE))
        , m_sampler_layout(std::exchange(other.m_sampler_layout, VK_NULL_HANDLE))
        , m_sampler_set(std::exchange(other.m_sampler_set, VK_NULL_HANDLE))
    {
    }

    VulkanDescriptors &operator=(VulkanDescriptors &&other) noexcept
    {
        std::swap(m_device, other.m_device);
        std::swap(m_descriptor_pool, other.m_descriptor_pool);
        std::swap(m_storage_buffer_layout, other.m_storage_buffer_layout);
        std::swap(m_storage_buffer_set, other.m_storage_buffer_set);
        std::swap(m_sampled_image_layout, other.m_sampled_image_layout);
        std::swap(m_sampled_image_set, other.m_sampled_image_set);
        std::swap(m_storage_image_layout, other.m_storage_image_layout);
        std::swap(m_storage_image_set, other.m_storage_image_set);
        std::swap(m_sampler_layout, other.m_sampler_layout);
        std::swap(m_sampler_set, other.m_sampler_set);
        return *this;
    }

    VkDescriptorSetLayout storage_buffer_layout() const { return m_storage_buffer_layout; }
    VkDescriptorSetLayout sampled_image_layout() const { return m_sampled_image_layout; }
    VkDescriptorSetLayout storage_image_layout() const { return m_storage_image_layout; }
    VkDescriptorSetLayout sampler_layout() const { return m_sampler_layout; }

private:
    VulkanDescriptors(
        const VkDevice device,
        const VkDescriptorPool descriptor_pool,
        const VkDescriptorSetLayout storage_buffer_layout,
        const VkDescriptorSet storage_buffer_set,
        const VkDescriptorSetLayout sampled_image_layout,
        const VkDescriptorSet sampled_image_set,
        const VkDescriptorSetLayout storage_image_layout,
        const VkDescriptorSet storage_image_set,
        const VkDescriptorSetLayout sampler_layout,
        const VkDescriptorSet sampler_set)
        : m_device(device)
        , m_descriptor_pool(descriptor_pool)
        , m_storage_buffer_layout(storage_buffer_layout)
        , m_storage_buffer_set(storage_buffer_set)
        , m_sampled_image_layout(sampled_image_layout)
        , m_sampled_image_set(sampled_image_set)
        , m_storage_image_layout(storage_image_layout)
        , m_storage_image_set(storage_image_set)
        , m_sampler_layout(sampler_layout)
        , m_sampler_set(sampler_set)
    {
    }

private:
    VkDevice m_device;

    VkDescriptorPool m_descriptor_pool;

    VkDescriptorSetLayout m_storage_buffer_layout;
    VkDescriptorSet m_storage_buffer_set;
    VkDescriptorSetLayout m_sampled_image_layout;
    VkDescriptorSet m_sampled_image_set;
    VkDescriptorSetLayout m_storage_image_layout;
    VkDescriptorSet m_storage_image_set;
    VkDescriptorSetLayout m_sampler_layout;
    VkDescriptorSet m_sampler_set;
};

} // namespace he::rhi
