#include "engine/bindings/storage_writer.h"

#include "core/utf8_path.h"
#include "diagnostics/log.h"

#include <cstdio>
#include <filesystem>
#include <system_error>
#include <utility>

namespace creact {
    namespace {
        constexpr const char *kStorageFile = "localStorage.json";
        constexpr const char *kStorageTemp = "localStorage.json.tmp";

        std::string storagePath(std::string_view dir, const char *name) {
            return utf8FromPath(pathFromUtf8(dir) / name);
        }

        bool writeFile(const std::string &path, std::string_view text) {
            UniqueFile f = openUtf8File(path, "wb");
            if (!f) return false;

            const bool wrote = std::fwrite(text.data(), 1, text.size(), f.get()) == text.size();
            const bool flushed = std::fflush(f.get()) == 0;

            return (std::fclose(f.release()) == 0) && wrote && flushed;
        }

        bool writeAtomically(const std::string &dir, std::string_view text, std::string *error) {
            namespace fs = std::filesystem;
            std::error_code ec;
            fs::create_directories(pathFromUtf8(dir), ec);
            if (ec) {
                if (error) *error = "can't create " + dir + ": " + ec.message();

                return false;
            }

            const std::string temp = storagePath(dir, kStorageTemp);
            if (!writeFile(temp, text)) {
                if (error) *error = "can't write " + temp;
                fs::remove(pathFromUtf8(temp), ec);

                return false;
            }

            fs::rename(pathFromUtf8(temp), pathFromUtf8(storageFilePath(dir)), ec);
            if (!ec) return true;

            if (error) *error = "can't replace " + storageFilePath(dir) + ": " + ec.message();
            fs::remove(pathFromUtf8(temp), ec);

            return false;
        }

        void persist(const std::string &dir, std::string_view snapshot) {
            std::string error;
            if (!writeAtomically(dir, snapshot, &error)) {
                diag::warnOnce("localStorage:write:" + dir, "localStorage not saved: %s", error.c_str());
            }
        }
    }

    std::string storageFilePath(std::string_view dir) {
        return storagePath(dir, kStorageFile);
    }

    StorageWriter::~StorageWriter() {
        {
            std::lock_guard<std::mutex> lock(mu_);
            stopping_ = true;
        }

        changed_.notify_one();
        if (thread_.joinable()) thread_.join();
    }

    void StorageWriter::submit(std::string dir, std::string snapshot) {
        {
            std::lock_guard<std::mutex> lock(mu_);
            pending_ = PendingWrite{std::move(dir), std::move(snapshot)};
            if (!thread_.joinable()) thread_ = std::thread([this] { run(); });
        }

        changed_.notify_one();
    }

    std::optional<StorageWriter::PendingWrite> StorageWriter::nextWrite() {
        std::unique_lock<std::mutex> lock(mu_);
        changed_.wait(lock, [this] { return pending_ || stopping_; });

        return std::exchange(pending_, std::nullopt);
    }

    void StorageWriter::run() {
        while (const std::optional<PendingWrite> write = nextWrite()) persist(write->dir, write->snapshot);
    }
}
