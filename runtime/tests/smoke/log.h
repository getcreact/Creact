#ifndef CREACT_SMOKE_LOG_H
#define CREACT_SMOKE_LOG_H

#include <cstdio>

namespace creact::smoke {
    void initLogging(const char *argv0, bool forceConsole);

    void shutdownLogging();

    void logf(const char *fmt, ...);

    void emitTo(std::FILE *out, const char *fmt, ...);

    void flushLog();
}

#endif
