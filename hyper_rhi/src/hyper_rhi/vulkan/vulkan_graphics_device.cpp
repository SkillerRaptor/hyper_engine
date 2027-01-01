/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_rhi/vulkan/vulkan_graphics_device.hpp"

#define VMA_IMPLEMENTATION
#include <array>
#include <vk_mem_alloc.h>

#include <SDL3/SDL_vulkan.h>
#include <vulkan/vk_enum_string_helper.h>

#include <hyper_core/assertion.hpp>
#include <hyper_core/logger.hpp>
#include <hyper_platform/window.hpp>

#include "hyper_rhi/vulkan/vulkan_buffer.hpp"
#include "hyper_rhi/vulkan/vulkan_compute_pipeline.hpp"
#include "hyper_rhi/vulkan/vulkan_macros.hpp"
#include "hyper_rhi/vulkan/vulkan_pipeline_layout.hpp"
#include "hyper_rhi/vulkan/vulkan_render_pipeline.hpp"
#include "hyper_rhi/vulkan/vulkan_sampler.hpp"
#include "hyper_rhi/vulkan/vulkan_shader.hpp"
#include "hyper_rhi/vulkan/vulkan_texture.hpp"
#include "hyper_rhi/vulkan/vulkan_texture_view.hpp"

namespace he::rhi {

core::Result<core::NonNullOwnPtr<GraphicsDevice>> VulkanGraphicsDevice::create(const platform::Window &window)
{
    HE_VK_CHECK(volkInitialize(), "Failed to initialize volk");

    core::Result<VulkanInstance> instance = VulkanInstance::create();
    HE_TRY_WITH_CTX(instance, "Failed to create instance");

    core::Result<VulkanDevice> device = VulkanDevice::create(instance.value());
    HE_TRY_WITH_CTX(device, "Failed to create device");

    core::Result<VulkanSurface> surface = VulkanSurface::create(window, instance.value(), device.value());
    HE_TRY_WITH_CTX(surface, "Failed to create surface");

    core::Result<VulkanDescriptors> descriptors = VulkanDescriptors::create(device.value());
    HE_TRY_WITH_CTX(descriptors, "Failed to create descriptors");

    VkPhysicalDeviceProperties properties = { };
    vkGetPhysicalDeviceProperties(device->physical_device(), &properties);

    const char *device_type = [properties]() {
        switch (properties.deviceType) {
        case VK_PHYSICAL_DEVICE_TYPE_OTHER:
            return "Other";
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
            return "Integrated GPU";
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
            return "Discrete GPU";
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
            return "Virtual GPU";
        case VK_PHYSICAL_DEVICE_TYPE_CPU:
            return "CPU";
        default:
            return "Unknown";
        }
    }();

    HE_INFO(
        "Created graphics device (gpu='{}', type='{}', api_version={}.{}.{})",
        properties.deviceName,
        device_type,
        VK_VERSION_MAJOR(properties.apiVersion),
        VK_VERSION_MINOR(properties.apiVersion),
        VK_VERSION_PATCH(properties.apiVersion));

    return core::adopt_non_null_own(new VulkanGraphicsDevice(
        std::move(instance.value()),
        std::move(device.value()),
        std::move(surface.value()),
        std::move(descriptors.value())));
}

VulkanGraphicsDevice::~VulkanGraphicsDevice() { HE_INFO("Destroyed graphics device"); }

core::Result<core::NonNullRefPtr<Buffer>> VulkanGraphicsDevice::create_buffer_impl(const BufferDescriptor &desc)
{
    return VulkanBuffer::create(desc, m_device);
}

core::Result<core::NonNullRefPtr<Shader>> VulkanGraphicsDevice::create_shader_impl(const ShaderDescriptor &desc)
{
    return VulkanShader::create(desc, m_device);
}

core::Result<core::NonNullRefPtr<Sampler>> VulkanGraphicsDevice::create_sampler_impl(const SamplerDescriptor &desc)
{
    return VulkanSampler::create(desc, m_device);
}

core::Result<core::NonNullRefPtr<Texture>> VulkanGraphicsDevice::create_texture_impl(const TextureDescriptor &desc)
{
    return VulkanTexture::create(desc, m_device);
}

core::Result<core::NonNullRefPtr<TextureView>>
    VulkanGraphicsDevice::create_texture_view_impl(const TextureViewDescriptor &desc)
{
    return VulkanTextureView::create(desc, m_device);
}

core::Result<core::NonNullRefPtr<PipelineLayout>>
    VulkanGraphicsDevice::create_pipeline_layout_impl(const PipelineLayoutDescriptor &desc)
{
    return VulkanPipelineLayout::create(desc, m_device, m_descriptors);
}

core::Result<core::NonNullRefPtr<ComputePipeline>>
    VulkanGraphicsDevice::create_compute_pipeline_impl(const ComputePipelineDescriptor &desc)
{
    return VulkanComputePipeline::create(desc, m_device);
}

core::Result<core::NonNullRefPtr<RenderPipeline>>
    VulkanGraphicsDevice::create_render_pipeline_impl(const RenderPipelineDescriptor &desc)
{
    return VulkanRenderPipeline::create(desc, m_device);
}

} // namespace he::rhi
