/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <optional>
#include <string_view>

#include <hyper_core/ref_counted.hpp>

#include "hyper_rhi/pipeline_layout.hpp"
#include "hyper_rhi/shader.hpp"

namespace he::rhi {

struct ComputePipelineDescriptor {
    std::optional<std::string_view> label = std::nullopt;
    core::NonNullRefPtr<PipelineLayout> layout;
    core::NonNullRefPtr<Shader> shader;
};

class ComputePipeline : public core::RefCounted {
public:
    explicit ComputePipeline(const ComputePipelineDescriptor &desc)
        : m_layout(desc.layout)
        , m_shader(desc.shader)
    {
    }

    const core::NonNullRefPtr<PipelineLayout> &layout() const { return m_layout; }
    const core::NonNullRefPtr<Shader> &shader() const { return m_shader; }

private:
    core::NonNullRefPtr<PipelineLayout> m_layout;
    core::NonNullRefPtr<Shader> m_shader;
};

} // namespace he::rhi
