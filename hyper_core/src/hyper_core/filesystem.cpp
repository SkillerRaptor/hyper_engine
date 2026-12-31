/*
 * Copyright (c) 2025-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_core/filesystem.hpp"

#include <filesystem>
#include <fstream>

#include <fmt/format.h>

#include "hyper_core/assertion.hpp"

namespace he::core::fs {

Result<std::vector<u8>> read_to_bytes(const std::string_view path)
{
    if (path.empty()) {
        return HE_ERR("Failed to read file with no path given");
    }

    const std::filesystem::path file_path(path);
    if (!std::filesystem::exists(file_path)) {
        return HE_ERR("Failed to find file '{}'", path);
    }

    std::ifstream file(file_path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return HE_ERR("Failed to open file: '{}'", path);
    }

    const std::streampos size = file.tellg();

    std::vector<u8> buffer(static_cast<usize>(size));
    file.seekg(0, std::ios::beg);

    if (!file.read(reinterpret_cast<char *>(buffer.data()), size)) {
        return HE_ERR("Failed to read file: '{}'", path);
    }

    return buffer;
}

Result<std::string> read_to_string(std::string_view path)
{
    if (path.empty()) {
        return HE_ERR("Failed to read file with no path given");
    }

    const std::filesystem::path file_path(path);
    if (!std::filesystem::exists(file_path)) {
        return HE_ERR("Failed to find file: '{}'", path);
    }

    std::ifstream file(file_path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return HE_ERR("Failed to open file: '{}'", path);
    }

    const std::streampos size = file.tellg();

    std::string buffer(static_cast<usize>(size), '\0');
    file.seekg(0, std::ios::beg);

    if (!file.read(buffer.data(), size)) {
        return HE_ERR("Failed to read file: '{}'", path);
    }

    return buffer;
}

} // namespace he::core::fs
