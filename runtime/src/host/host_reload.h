#ifndef CREACT_HOST_HOST_RELOAD_H
#define CREACT_HOST_HOST_RELOAD_H

#include "host/file_watch.h"

#include <cstdint>
#include <functional>
#include <string>
#include <utility>

namespace creact {
    class HostReload {
    public:
        void wireWatcher(const std::string &assetsRoot);

        void request() { pending_ = true; }

        bool pending() const { return pending_; }

        void pollWatcher();

        bool takePending() { return std::exchange(pending_, false); }

        bool perform(const std::function<bool()> &rebuild);

        uint32_t count() const { return count_; }

    private:
        FileWatch watcher_;
        bool pending_ = false;
        uint32_t count_ = 0;
        std::string pendingChangedPath_;
    };
}

#endif
