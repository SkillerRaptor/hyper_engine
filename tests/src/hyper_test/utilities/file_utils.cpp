/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_test/utilities/file_utils.hpp"

#include <sstream>

namespace he::test {

std::string sanitize(const std::string_view string)
{
    std::string output = std::string(string);

    std::erase(output, '\0');
    std::erase(output, '\r');
    while (!output.empty() && (output.back() == '\n' || output.back() == ' ' || output.back() == '\t')) {
        output.pop_back();
    }

    return output;
}

std::vector<std::string> split_lines(const std::string_view string)
{
    const std::string input = std::string(string);

    std::vector<std::string> lines;

    std::string line;
    std::stringstream string_stream(input);
    while (std::getline(string_stream, line)) {
        lines.push_back(line);
    }

    return lines;
}

} // namespace he::test
