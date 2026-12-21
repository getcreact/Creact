#ifndef CREACT_ENGINE_BINDINGS_STORAGE_WRITER_H
#define CREACT_ENGINE_BINDINGS_STORAGE_WRITER_H

#include <condition_variable>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

namespace creact {
    std::string storageFilePath(std::string_view dir);

    class StorageWriter {
    public:
        StorageWriter() = default;

        ~StorageWriter();

        StorageWriter(const StorageWriter &) = delete;

        StorageWriter &operator=(const StorageWriter &) = delete;

        void submit(std::string dir, std::string snapshot);

    private:
        struct PendingWrite {
            std::string dir;
            std::string snapshot;
        };

        void run();

        std::optional<PendingWrite> nextWrite();

        std::mutex mu_;
        std::condition_variable changed_;
        std::optional<PendingWrite> pending_;
        bool stopping_ = false;
        std::thread thread_;
    };
}

#endif
