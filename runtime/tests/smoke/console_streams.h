#ifndef CREACT_SMOKE_CONSOLE_STREAMS_H
#define CREACT_SMOKE_CONSOLE_STREAMS_H

#include <cstdio>

namespace creact::smoke {
    void writeStream(std::FILE *stream, const char *text);

#if defined(_WIN32)
    bool bindConsoleStreams(bool forceConsole);

    bool bindNewConsole();
#endif
}

#endif
