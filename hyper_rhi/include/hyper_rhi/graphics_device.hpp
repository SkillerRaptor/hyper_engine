/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <hyper_core/non_null_own_ptr.hpp>
#include <hyper_core/non_null_ref_ptr.hpp>
#include <hyper_core/result.hpp>
#include <hyper_core/types.hpp>
#include <hyper_platform/forward.hpp>

#include "hyper_rhi/forward.hpp"

namespace he::rhi {

enum class GraphicsApi {
    D3D12,
    Vulkan,
};

class GraphicsDevice {
protected:
    static constexpr u32 s_frames_in_flight = 3;

public:
    static core::Result<core::NonNullOwnPtr<GraphicsDevice>> create(GraphicsApi, const platform::Window &);
    virtual ~GraphicsDevice() = default;

    core::Result<core::NonNullRefPtr<Buffer>> create_buffer(const BufferDescriptor &);
    core::Result<core::NonNullRefPtr<Shader>> create_shader(const ShaderDescriptor &);
    core::Result<core::NonNullRefPtr<Sampler>> create_sampler(const SamplerDescriptor &);
    core::Result<core::NonNullRefPtr<Texture>> create_texture(const TextureDescriptor &);
    core::Result<core::NonNullRefPtr<TextureView>> create_texture_view(const TextureViewDescriptor &);
    core::Result<core::NonNullRefPtr<PipelineLayout>> create_pipeline_layout(const PipelineLayoutDescriptor &);
    core::Result<core::NonNullRefPtr<ComputePipeline>> create_compute_pipeline(const ComputePipelineDescriptor &);
    core::Result<core::NonNullRefPtr<RenderPipeline>> create_render_pipeline(const RenderPipelineDescriptor &);

protected:
    virtual core::Result<core::NonNullRefPtr<Buffer>> create_buffer_impl(const BufferDescriptor &) = 0;
    virtual core::Result<core::NonNullRefPtr<Shader>> create_shader_impl(const ShaderDescriptor &) = 0;
    virtual core::Result<core::NonNullRefPtr<Sampler>> create_sampler_impl(const SamplerDescriptor &) = 0;
    virtual core::Result<core::NonNullRefPtr<Texture>> create_texture_impl(const TextureDescriptor &) = 0;
    virtual core::Result<core::NonNullRefPtr<TextureView>> create_texture_view_impl(const TextureViewDescriptor &) = 0;
    virtual core::Result<core::NonNullRefPtr<PipelineLayout>>
        create_pipeline_layout_impl(const PipelineLayoutDescriptor &) = 0;
    virtual core::Result<core::NonNullRefPtr<ComputePipeline>>
        create_compute_pipeline_impl(const ComputePipelineDescriptor &) = 0;
    virtual core::Result<core::NonNullRefPtr<RenderPipeline>>
        create_render_pipeline_impl(const RenderPipelineDescriptor &) = 0;

private:
    static void validate_buffer_descriptor(const BufferDescriptor &);
    static void validate_shader_descriptor(const ShaderDescriptor &);
    static void validate_sampler_descriptor(const SamplerDescriptor &);
    static void validate_texture_descriptor(const TextureDescriptor &);
    static void validate_texture_view_descriptor(const TextureViewDescriptor &);
    static void validate_pipeline_layout_descriptor(const PipelineLayoutDescriptor &);
    static void validate_compute_pipeline_descriptor(const ComputePipelineDescriptor &);
    static void validate_render_pipeline_descriptor(const RenderPipelineDescriptor &);
};

} // namespace he::rhi
