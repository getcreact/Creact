#include "log.h"

#include "console_streams.h"

#include <creact/creact.hpp>

#include <SDL3/SDL.h>

#include <cstdarg>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace creact::smoke {
    namespace {
        constexpr size_t kLineCapacity = 1280;

        std::FILE *logFile = nullptr;
        bool teeToStderr = true;

        void writeRaw(const char *text) {
            if (!logFile) {
                writeStream(stderr, text);

                return;
            }

            std::fputs(text, logFile);
            std::fflush(logFile);
            if (teeToStderr) writeStream(stderr, text);
        }

        void writeLine(const char *tag, const char *msg) {
            char buf[kLineCapacity];
            std::snprintf(buf, sizeof(buf), "[%s] %s\n", tag, msg);
            writeRaw(buf);
        }

        const char *creactTag(creact_log_level level) {
            switch (level) {
                case CREACT_LOG_LEVEL_DEBUG: return "creact:debug";
                case CREACT_LOG_LEVEL_WARN: return "creact:warn";
                case CREACT_LOG_LEVEL_ERROR: return "creact:error";
                default: return "creact:info";
            }
        }

        void creactLogSink(creact_log_level level, const char *msg) {
            writeLine(creactTag(level), msg);
        }

        void SDLCALL sdlLogSink(void *, int, SDL_LogPriority priority, const char *message) {
            const char *tag = "sdl";
            if (priority >= SDL_LOG_PRIORITY_ERROR) tag = "sdl:error";
            else if (priority == SDL_LOG_PRIORITY_WARN) tag = "sdl:warn";

            writeLine(tag, message ? message : "");
        }

        bool writableLogPath(const std::filesystem::path &dir, std::string &out) {
            if (dir.empty()) return false;

            const std::filesystem::path candidate = dir / "creact_smoke.log";
            std::FILE *probe = std::fopen(candidate.string().c_str(), "a");
            if (!probe) return false;

            std::fclose(probe);
            out = candidate.string();

            return true;
        }

        std::string logFilePath(const char *argv0) {
            std::string path;

            const char *base = SDL_GetBasePath();
            if (base && *base && writableLogPath(std::filesystem::path(base), path)) return path;

            if (argv0 && *argv0 && writableLogPath(std::filesystem::path(argv0).parent_path(), path)) {
                return path;
            }

            const char *local = std::getenv("LOCALAPPDATA");
            if (local && *local && writableLogPath(std::filesystem::path(local), path)) return path;

            if (writableLogPath(std::filesystem::current_path(), path)) return path;

            return std::string();
        }
    }

    void emitTo(std::FILE *out, const char *fmt, ...) {
        char buf[kLineCapacity];
        va_list args;
        va_start(args, fmt);
        std::vsnprintf(buf, sizeof(buf), fmt, args);
        va_end(args);
        writeStream(out, buf);
        if (logFile && logFile != out) std::fputs(buf, logFile);
    }

    void flushLog() {
        if (logFile) std::fflush(logFile);
    }

    void initLogging([[maybe_unused]] const char *argv0, [[maybe_unused]] bool forceConsole) {
#if defined(_WIN32)
        teeToStderr = bindConsoleStreams(forceConsole);

        const std::string path = logFilePath(argv0);
        logFile = path.empty() ? nullptr : std::fopen(path.c_str(), "w");
        if (logFile) std::setvbuf(logFile, nullptr, _IONBF, 0);

        if (!logFile && !teeToStderr) teeToStderr = bindNewConsole();

        creact::setLogSink(&creactLogSink);
        SDL_SetLogOutputFunction(&sdlLogSink, nullptr);
        SDL_SetLogPriorities(SDL_LOG_PRIORITY_INFO);
#endif
    }

    void logf(const char *fmt, ...) {
        char buf[kLineCapacity];
        va_list args;
        va_start(args, fmt);
        std::vsnprintf(buf, sizeof(buf), fmt, args);
        va_end(args);
        writeRaw(buf);
    }

    void shutdownLogging() {
        creact::setLogSink({});
        if (logFile) {
            std::fflush(logFile);
            std::fclose(logFile);
            logFile = nullptr;
        }
    }
}
