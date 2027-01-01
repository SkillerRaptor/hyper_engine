/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <optional>
#include <span>
#include <string_view>

#include <hyper_core/bit_flags.hpp>
#include <hyper_core/ref_counted.hpp>

#include "hyper_rhi/types.hpp"

namespace he::rhi {

enum class BufferUsage : u8 {
    None = 0,
    TransferSrc = 1 << 0,
    TransferDst = 1 << 1,
    Index = 1 << 2,
    Indirect = 1 << 3,
    Storage = 1 << 4,
};

struct BufferDescriptor {
    std::optional<std::string_view> label = std::nullopt;
    u32 size = 0;
    core::BitFlags<BufferUsage> usage = BufferUsage::None;
    std::span<const u8> initial_data = { };
};

class Buffer : public core::RefCounted {
public:
    explicit Buffer(const BufferDescriptor &desc)
        : m_size(desc.size)
        , m_usage(desc.usage)
    {
    }

    u32 size() const { return m_size; }
    core::BitFlags<BufferUsage> usage() const { return m_usage; }

private:
    u32 m_size;
    core::BitFlags<BufferUsage> m_usage;
};

} // namespace he::rhi
