#include "host/file_watch.h"

#include "core/utf8_path.h"

#include <algorithm>
#include <filesystem>
#include <system_error>

namespace creact {
    namespace {
        std::optional<int64_t> modifiedTime(const std::string &path) {
            std::error_code ec;
            const auto time = std::filesystem::last_write_time(pathFromUtf8(path), ec);
            if (ec) return std::nullopt;

            return static_cast<int64_t>(time.time_since_epoch().count());
        }
    }

    void FileWatch::watch(const std::string &path) {
        if (find(path)) return;

        entries_.push_back({path, modifiedTime(path)});
    }

    std::optional<std::string> FileWatch::poll() {
        const auto now = std::chrono::steady_clock::now();
        if (throttled(now)) return std::nullopt;

        lastPoll_ = now;
        firstPoll_ = false;
        for (Entry &e: entries_) {
            const std::optional<int64_t> mtime = modifiedTime(e.path);
            if (mtime == e.mtime) continue;

            e.mtime = mtime;

            return e.path;
        }

        return std::nullopt;
    }

    std::optional<int64_t> FileWatch::cachedMTime(const std::string &path) const {
        const Entry *e = find(path);

        return e ? e->mtime : std::nullopt;
    }

    bool FileWatch::throttled(std::chrono::steady_clock::time_point now) const {
        return !firstPoll_ && now - lastPoll_ < throttle_;
    }

    const FileWatch::Entry *FileWatch::find(const std::string &path) const {
        const auto it = std::ranges::find(entries_, path, &Entry::path);

        return it == entries_.end() ? nullptr : &*it;
    }
}
