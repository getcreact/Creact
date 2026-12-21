#ifndef CREACT_HOST_FILE_WATCH_H
#define CREACT_HOST_FILE_WATCH_H

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact {
    class FileWatch {
    public:
        void watch(const std::string &path);

        void setThrottle(std::chrono::milliseconds gap) { throttle_ = gap; }

        void resetThrottle() { firstPoll_ = true; }

        std::optional<std::string> poll();

        size_t size() const { return entries_.size(); }

        std::optional<int64_t> cachedMTime(const std::string &path) const;

    private:
        struct Entry {
            std::string path;
            std::optional<int64_t> mtime;
        };

        bool throttled(std::chrono::steady_clock::time_point now) const;

        const Entry *find(const std::string &path) const;

        std::vector<Entry> entries_;
        std::chrono::steady_clock::time_point lastPoll_{};
        std::chrono::milliseconds throttle_{250};
        bool firstPoll_ = true;
    };
}

#endif
