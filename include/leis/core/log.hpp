#pragma once

#ifndef SPDLOG_ACTIVE_LEVEL
#ifdef NDEBUG
#define SPDLOG_ACTIVE_LEVEL 2
#else
#define SPDLOG_ACTIVE_LEVEL 0
#endif
#endif

#include <spdlog/spdlog.h>

namespace leis::log {
    void init();
    void shutdown();
} // namespace leis::log

#define LEIS_DEBUG(...) SPDLOG_DEBUG(__VA_ARGS__)
#define LEIS_INFO(...) SPDLOG_INFO(__VA_ARGS__)
#define LEIS_WARN(...) SPDLOG_WARN(__VA_ARGS__)
#define LEIS_ERROR(...) SPDLOG_ERROR(__VA_ARGS__)
#define LEIS_FATAL(...) SPDLOG_CRITICAL(__VA_ARGS__)
