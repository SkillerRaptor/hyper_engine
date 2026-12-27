/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_script/compiler/source_manager.hpp"

#include <algorithm>

#include <hyper_core/assertion.hpp>
#include <hyper_core/logger.hpp>

namespace he::script {

SourceId SourceManager::add_file(std::string path, const std::string &source)
{
    HE_ASSERT(m_files.size() <= std::numeric_limits<SourceId>::max());

    std::string normalized_source;
    normalized_source.reserve(source.size());

    for (usize i = 0; i < source.size(); ++i) {
        if (source[i] == '\r') {
            normalized_source.push_back('\n');

            if (i + 1 < source.size() && source[i + 1] == '\n') {
                ++i;
            }

            continue;
        }

        normalized_source.push_back(source[i]);
    }

    const SourceId id = static_cast<u32>(m_files.size());
    std::vector<usize> line_starts = compute_line_starts(normalized_source);

    m_files.push_back(
        {
            .path = std::move(path),
            .source = std::move(normalized_source),
            .line_starts = std::move(line_starts),
        });
    return id;
}

std::string_view SourceManager::get_path(const SourceId source_id) const
{
    HE_ASSERT(source_id <= m_files.size());
    return m_files[source_id].path;
}

std::string_view SourceManager::get_source(const SourceId source_id) const
{
    HE_ASSERT(source_id <= m_files.size());
    return m_files[source_id].source;
}

std::string_view SourceManager::get_line(const SourceId source_id, const u32 line) const
{
    HE_ASSERT(source_id <= m_files.size());

    const File &file = m_files[source_id];
    HE_ASSERT(line > 0);
    HE_ASSERT(line <= file.line_starts.size());

    const usize index = line - 1;
    const usize line_start = file.line_starts[index];

    const usize line_end = (index + 1 < file.line_starts.size()) ? file.line_starts[index + 1] - 1 : file.source.size();

    HE_ASSERT(line_start <= line_end);
    HE_ASSERT(line_end <= file.source.size());

    return std::string_view(file.source).substr(line_start, line_end - line_start);
}

SourcePosition SourceManager::get_position(const SourceId source_id, const usize offset) const
{
    HE_ASSERT(source_id <= m_files.size());

    const File &file = m_files[source_id];
    HE_ASSERT(offset <= file.source.size());

    const auto it = std::ranges::upper_bound(file.line_starts, offset);
    HE_ASSERT(it != file.line_starts.begin());

    const usize line_index = static_cast<usize>(std::distance(file.line_starts.begin(), it) - 1);
    const usize column_index = offset - file.line_starts[line_index];

    HE_ASSERT(line_index < std::numeric_limits<u32>::max());
    HE_ASSERT(column_index < std::numeric_limits<u32>::max());

    return SourcePosition {
        .line = static_cast<u32>(line_index + 1),
        .column = static_cast<u32>(column_index + 1),
    };
}

std::vector<usize> SourceManager::compute_line_starts(const std::string_view source)
{
    std::vector<usize> starts;
    starts.push_back(0);

    for (usize i = 0; i < source.size(); ++i) {
        if (source[i] == '\n') {
            starts.push_back(i + 1);
        }
    }

    return starts;
}

} // namespace he::script
