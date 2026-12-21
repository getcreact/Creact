#include "console_streams.h"

#include <cstring>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace creact::smoke {
#if defined(_WIN32)
    namespace {
        std::FILE *outStream = stdout;
        std::FILE *errStream = stderr;
        HANDLE outHandle = nullptr;
        HANDLE errHandle = nullptr;

        HANDLE redirectedStdHandle(DWORD which) {
            const HANDLE h = GetStdHandle(which);
            if (!h || h == INVALID_HANDLE_VALUE) return nullptr;

            const DWORD type = GetFileType(h) & ~FILE_TYPE_REMOTE;
            if (type == FILE_TYPE_DISK || type == FILE_TYPE_PIPE) return h;

            return nullptr;
        }

        void bindStdStream(HANDLE redirected, const char *device, std::FILE *stream, bool console,
                           std::FILE **boundStream, HANDLE *boundHandle) {
            *boundStream = nullptr;
            *boundHandle = nullptr;

            if (redirected) {
                *boundHandle = redirected;

                return;
            }

            if (!console) return;

            std::FILE *reopened = nullptr;
            freopen_s(&reopened, device, "w", stream);
            if (reopened) {
                std::setvbuf(stream, nullptr, _IONBF, 0);
                *boundStream = stream;
            }
        }

        bool errorsReachSomewhere() {
            return errStream != nullptr || errHandle != nullptr;
        }

        void writeHandle(HANDLE handle, const char *text) {
            if (!handle) return;

            DWORD written = 0;
            WriteFile(handle, text, static_cast<DWORD>(std::strlen(text)), &written, nullptr);
        }
    }

    void writeStream(std::FILE *stream, const char *text) {
        if (!stream) return;

        std::FILE *target = stream;
        HANDLE raw = nullptr;
        if (stream == stdout) {
            target = outStream;
            raw = outHandle;
        } else if (stream == stderr) {
            target = errStream;
            raw = errHandle;
        }

        if (!target) {
            writeHandle(raw, text);

            return;
        }

        std::fputs(text, target);
        std::fflush(target);
    }

    bool bindConsoleStreams(bool forceConsole) {
        const HANDLE inheritedOut = redirectedStdHandle(STD_OUTPUT_HANDLE);
        const HANDLE inheritedErr = redirectedStdHandle(STD_ERROR_HANDLE);

        bool hasConsole = GetConsoleWindow() != nullptr;
        if (!hasConsole) hasConsole = AttachConsole(ATTACH_PARENT_PROCESS) != 0;

        if (!hasConsole && forceConsole) hasConsole = AllocConsole() != 0;

        bindStdStream(inheritedOut, "CONOUT$", stdout, hasConsole, &outStream, &outHandle);
        bindStdStream(inheritedErr, "CONOUT$", stderr, hasConsole, &errStream, &errHandle);

        return errorsReachSomewhere();
    }

    bool bindNewConsole() {
        if (!AllocConsole()) return false;

        bindStdStream(nullptr, "CONOUT$", stdout, true, &outStream, &outHandle);
        bindStdStream(nullptr, "CONOUT$", stderr, true, &errStream, &errHandle);

        return errorsReachSomewhere();
    }
#else
    void writeStream(std::FILE *stream, const char *text) {
        if (!stream) return;

        std::fputs(text, stream);
        std::fflush(stream);
    }
#endif
}
