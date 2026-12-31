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
class Result : public std::expected<T, Error> {
private:
    using Base = std::expected<T, Error>;

public:
    using Base::Base;

    Result context(std::string text)
    {
        if (!this->has_value()) {
            this->error().contexts.push_back(std::move(text));
        }

        return std::move(*this);
    }

    template <typename F>
    Result with_context(F &&make_context)
    {
        if (!this->has_value()) {
            this->error().contexts.push_back(std::forward<F>(make_context)());
        }

        return std::move(*this);
    }
};

#define HE_ERR(message, ...) ::std::unexpected(::he::core::Error { ::fmt::format(message __VA_OPT__(, ) __VA_ARGS__) })

#define HE_TRY(expression)                                          \
    do {                                                            \
        auto &&_result = (expression);                              \
        if (!_result.has_value()) [[unlikely]] {                    \
            return ::std::unexpected(::std::move(_result.error())); \
        }                                                           \
    } while (false)

} // namespace he::core
