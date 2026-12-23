/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_test/utilities/golden_file.hpp"

#include <catch2/catch_test_macros.hpp>
#include <fmt/format.h>

#include <hyper_core/filesystem.hpp>

#include "hyper_test/utilities/file_utils.hpp"

namespace he::test {

void assert_golden_file(const std::filesystem::path &path, const std::string_view actual, const std::string_view stage)
{
    if (!std::filesystem::exists(path)) {
        return;
    }

    const std::string expected = core::fs::read_to_string(path.string()).value();

    const std::string normalized_actual = sanitize(actual);
    const std::string normalized_expected = sanitize(expected);
    if (normalized_actual == normalized_expected) {
        return;
    }

    const std::vector<std::string> actual_lines = split_lines(normalized_actual);
    const std::vector<std::string> expected_lines = split_lines(normalized_expected);

    const size_t max_lines = std::max(actual_lines.size(), expected_lines.size());
    for (size_t i = 0; i < max_lines; ++i) {
        const std::string actual_line = (i < actual_lines.size()) ? actual_lines[i] : "<EOF>";
        const std::string expected_line = (i < expected_lines.size()) ? expected_lines[i] : "<EOF>";

        if (actual_line != expected_line) {
            std::string diff_summary = fmt::format(
                "Difference in {} at line {}:\n"
                "  Expected: \"{}\"\n"
                "  Actual:   \"{}\"\n",
                stage,
                i + 1,
                expected_line,
                actual_line);

            FAIL_CHECK(diff_summary);

            return;
        }
    }
}

} // namespace he::test
