#include "diagnostics/log.h"

#include "core/string_hash.h"

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace creact::diag {
    namespace {
        std::mutex sinkMutex;
        LogSink activeSink;
        std::atomic<int> minLevel{static_cast<int>(LogLevel::Debug)};
        constexpr size_t kMaxOnceKeysPerFamily = 256;

        struct OnceKeys {
            std::mutex mutex;
            std::unordered_set<std::string, StringHash, std::equal_to<>> keys;
            std::unordered_map<std::string, size_t, StringHash, std::equal_to<>> familySizes;
        };

        OnceKeys &onceKeys() {
            static OnceKeys once;

            return once;
        }

        std::string_view familyOf(std::string_view key) {
            return key.substr(0, key.find(':'));
        }

        size_t &familySize(OnceKeys &once, std::string_view family) {
            auto it = once.familySizes.find(family);
            if (it == once.familySizes.end()) it = once.familySizes.emplace(std::string(family), 0).first;

            return it->second;
        }

        bool rememberFirstTime(std::string_view key) {
            OnceKeys &once = onceKeys();
            std::scoped_lock lock(once.mutex);
            if (once.keys.contains(key)) return false;

            size_t &size = familySize(once, familyOf(key));
            if (size >= kMaxOnceKeysPerFamily) return false;

            ++size;
            once.keys.emplace(key);

            return true;
        }

        void forget(OnceKeys &once, std::string_view key) {
            --familySize(once, familyOf(key));
        }

        const char *tagFor(LogLevel level) {
            switch (level) {
                case LogLevel::Debug: return "debug";
                case LogLevel::Info: return "info";
                case LogLevel::Warn: return "warn";
                case LogLevel::Error: return "error";
            }

            return "info";
        }

        void deliver(LogLevel level, const char *message) {
            std::lock_guard<std::mutex> lock(sinkMutex);
            if (activeSink) {
                activeSink(level, message);

                return;
            }

            std::fprintf(stderr, "[creact:%s] %s\n", tagFor(level), message);
        }

        std::string formatLong(const char *fmt, va_list args, size_t length) {
            std::string message(length, char{});
            std::vsnprintf(message.data(), length + 1, fmt, args);

            return message;
        }

        void vlog(LogLevel level, const char *fmt, va_list args) {
            if (static_cast<int>(level) < minLevel.load(std::memory_order_relaxed)) return;

            va_list retry;
            va_copy(retry, args);
            char buf[1024];
            const int length = std::vsnprintf(buf, sizeof(buf), fmt, args);
            if (length < 0) deliver(level, fmt);
            else if (size_t(length) < sizeof(buf)) deliver(level, buf);
            else deliver(level, formatLong(fmt, retry, size_t(length)).c_str());

            va_end(retry);
        }
    }

    void setLogSink(LogSink sink) {
        std::lock_guard<std::mutex> lock(sinkMutex);
        activeSink = std::move(sink);
    }

    void setMinLogLevel(LogLevel level) {
        minLevel.store(static_cast<int>(level), std::memory_order_relaxed);
    }

    void log(LogLevel level, const char *fmt, ...) {
        va_list args;
        va_start(args, fmt);
        vlog(level, fmt, args);
        va_end(args);
    }

    bool warnOnce(std::string_view key, const char *fmt, ...) {
        if (!rememberFirstTime(key)) return false;

        va_list args;
        va_start(args, fmt);
        vlog(LogLevel::Warn, fmt, args);
        va_end(args);

        return true;
    }

    size_t warnOnceCount(const char *prefix) {
        OnceKeys &once = onceKeys();
        std::scoped_lock lock(once.mutex);
        size_t n = 0;
        for (const std::string &key: once.keys) {
            if (key.starts_with(prefix)) ++n;
        }

        return n;
    }

    void resetWarnOnce(const char *prefix) {
        OnceKeys &once = onceKeys();
        std::scoped_lock lock(once.mutex);
        for (auto it = once.keys.begin(); it != once.keys.end();) {
            if (!it->starts_with(prefix)) {
                ++it;
                continue;
            }

            forget(once, *it);
            it = once.keys.erase(it);
        }
    }
}
