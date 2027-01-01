/*
 * Copyright (c) 2024-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <fmt/format.h>

#include "hyper_core/types.hpp"

namespace he::core::logger {

enum class Level : u8 {
    Trace = 0,
    Debug,
    Info,
    Warning,
    Error,
    Fatal,
};

void initialize(Level level);
void flush();

void log(Level level, std::string_view message);

void info(std::string_view message);
void warn(std::string_view message);
void error(std::string_view message);
void fatal(std::string_view message);
void debug(std::string_view message);
void trace(std::string_view message);

} // namespace he::core::logger

#define HE_INFO(message, ...) ::he::core::logger::info(fmt::format(message __VA_OPT__(, ) __VA_ARGS__))
#define HE_WARN(message, ...) ::he::core::logger::warn(fmt::format(message __VA_OPT__(, ) __VA_ARGS__))
#define HE_ERROR(message, ...) ::he::core::logger::error(fmt::format(message __VA_OPT__(, ) __VA_ARGS__))
#define HE_FATAL(message, ...) ::he::core::logger::fatal(fmt::format(message __VA_OPT__(, ) __VA_ARGS__))
#define HE_DEBUG(message, ...) ::he::core::logger::debug(fmt::format(message __VA_OPT__(, ) __VA_ARGS__))
#define HE_TRACE(message, ...) ::he::core::logger::trace(fmt::format(message __VA_OPT__(, ) __VA_ARGS__))
