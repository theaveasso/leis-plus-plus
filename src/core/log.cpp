#include "leis/core/log.hpp"

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

namespace leis::log {
    void init()
    {
        if (spdlog::get("LEIS"))
        {
            return;
        }

        spdlog::set_default_logger(spdlog::stderr_color_mt("LEIS"));
        spdlog::set_level(spdlog::level::debug);
        spdlog::set_pattern("[%H:%M:%S] [%^%-8l%$] [%s:%#] %v");
    }

    void shutdown()
    {
        spdlog::default_logger_raw()->flush();
    }
} // namespace leis::log
