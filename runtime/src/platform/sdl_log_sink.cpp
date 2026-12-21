#include "creact/creact_sdl.h"

#include "diagnostics/log.h"

#include <SDL3/SDL_log.h>

namespace {
    SDL_LogPriority priorityFor(creact::diag::LogLevel level) {
        switch (level) {
            case creact::diag::LogLevel::Debug: return SDL_LOG_PRIORITY_DEBUG;
            case creact::diag::LogLevel::Info: return SDL_LOG_PRIORITY_INFO;
            case creact::diag::LogLevel::Warn: return SDL_LOG_PRIORITY_WARN;
            case creact::diag::LogLevel::Error: return SDL_LOG_PRIORITY_ERROR;
        }

        return SDL_LOG_PRIORITY_INFO;
    }
}

extern "C" void creact_log_use_sdl_sink(void) {
    try {
        creact::diag::setLogSink([](creact::diag::LogLevel level, const char *message) {
            SDL_LogMessage(SDL_LOG_CATEGORY_APPLICATION, priorityFor(level), "%s", message);
        });
    } catch (...) {
        CREACT_LOG_ERROR("creact: could not route the log to SDL, it stays on the previous sink");
    }
}
