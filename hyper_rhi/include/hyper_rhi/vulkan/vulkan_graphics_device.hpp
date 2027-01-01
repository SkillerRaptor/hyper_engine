/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "hyper_rhi/graphics_device.hpp"
#include "hyper_rhi/vulkan/vulkan_descriptors.hpp"
#include "hyper_rhi/vulkan/vulkan_device.hpp"
#include "hyper_rhi/vulkan/vulkan_instance.hpp"
#include "hyper_rhi/vulkan/vulkan_surface.hpp"

namespace he::rhi {

class VulkanGraphicsDevice : public GraphicsDevice {
public:
    static core::Result<core::NonNullOwnPtr<GraphicsDevice>> create(const platform::Window &);
    ~VulkanGraphicsDevice() override;

protected:
    core::Result<core::NonNullRefPtr<Buffer>> create_buffer_impl(const BufferDescriptor &) override;
    core::Result<core::NonNullRefPtr<Shader>> create_shader_impl(const ShaderDescriptor &) override;
    core::Result<core::NonNullRefPtr<Sampler>> create_sampler_impl(const SamplerDescriptor &) override;
    core::Result<core::NonNullRefPtr<Texture>> create_texture_impl(const TextureDescriptor &) override;
    core::Result<core::NonNullRefPtr<TextureView>> create_texture_view_impl(const TextureViewDescriptor &) override;
    core::Result<core::NonNullRefPtr<PipelineLayout>>
        create_pipeline_layout_impl(const PipelineLayoutDescriptor &) override;
    core::Result<core::NonNullRefPtr<ComputePipeline>>
        create_compute_pipeline_impl(const ComputePipelineDescriptor &) override;
    core::Result<core::NonNullRefPtr<RenderPipeline>>
        create_render_pipeline_impl(const RenderPipelineDescriptor &) override;

private:
    VulkanGraphicsDevice(
        VulkanInstance instance, VulkanDevice device, VulkanSurface surface, VulkanDescriptors descriptors)
        : m_instance(std::move(instance))
        , m_device(std::move(device))
        , m_surface(std::move(surface))
        , m_descriptors(std::move(descriptors))
    {
    }

private:
    VulkanInstance m_instance;
    VulkanDevice m_device;
    VulkanSurface m_surface;
    VulkanDescriptors m_descriptors;
};

} // namespace he::rhi
