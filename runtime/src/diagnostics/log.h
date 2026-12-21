#ifndef CREACT_DIAGNOSTICS_LOG_H
#define CREACT_DIAGNOSTICS_LOG_H

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>

namespace creact::diag {
    enum class LogLevel { Debug = 0, Info = 1, Warn = 2, Error = 3 };

    using LogSink = std::function<void(LogLevel, const char *msg)>;

    void setLogSink(LogSink sink);

    void setMinLogLevel(LogLevel level);

    void log(LogLevel level, const char *fmt, ...);

    bool warnOnce(std::string_view key, const char *fmt, ...);

    size_t warnOnceCount(const char *prefix = "");

    void resetWarnOnce(const char *prefix = "");

#define CREACT_LOG_INFO(...) ::creact::diag::log(::creact::diag::LogLevel::Info, __VA_ARGS__)
#define CREACT_LOG_WARN(...) ::creact::diag::log(::creact::diag::LogLevel::Warn, __VA_ARGS__)
#define CREACT_LOG_ERROR(...) ::creact::diag::log(::creact::diag::LogLevel::Error, __VA_ARGS__)
}

#endif
