/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <expected>
#include <string>
#include <vector>

#include <fmt/format.h>

namespace he::core {

struct Error {
    std::string message;
    std::vector<std::string> contexts;

    void print() const;
};

template <typename T>
using Result = std::expected<T, Error>;

#define HE_ERR(message, ...) ::std::unexpected(::he::core::Error { ::fmt::format(message __VA_OPT__(, ) __VA_ARGS__) })

#define HE_TRY(expression)                                          \
    do {                                                            \
        auto &&_result = (expression);                              \
        if (!_result.has_value()) [[unlikely]] {                    \
            return ::std::unexpected(::std::move(_result.error())); \
        }                                                           \
    } while (false)

#define HE_TRY_WITH_CTX(expression, context)                        \
    do {                                                            \
        auto &&_result = (expression);                              \
        if (!_result.has_value()) [[unlikely]] {                    \
            _result.error().contexts.push_back(context);            \
            return ::std::unexpected(::std::move(_result.error())); \
        }                                                           \
    } while (false)

} // namespace he::core
