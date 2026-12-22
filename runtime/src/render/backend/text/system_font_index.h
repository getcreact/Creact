#ifndef CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONT_INDEX_H
#define CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONT_INDEX_H

#include "render/backend/text/system_font_scan.h"

#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace creact {
    class SystemFontIndex {
    public:
        using DirectoryList = std::function<std::vector<std::string>()>;

        explicit SystemFontIndex(DirectoryList directories);

        SystemFontIndex(const SystemFontIndex &) = delete;

        SystemFontIndex &operator=(const SystemFontIndex &) = delete;

        ~SystemFontIndex();

        void warm();

        void finishScan();

        std::vector<SystemFaceRef> find(const std::string &name);

        std::vector<SystemFaceRef> findByFullName(const std::string &name);

        bool scanStarted() const;

    private:
        using FileFaces = std::unordered_map<std::string, std::vector<SystemFaceRef>>;

        const std::vector<SystemFaceRef> &facesInFileLocked(const std::string &path);

        std::vector<SystemFaceRef> wellKnownFacesLocked(const std::string &lowerFamily);

        std::vector<SystemFaceRef> wellKnownByFullNameLocked(const std::string &lower);

        void startScanLocked();

        const SystemFontScan &scannedLocked(std::unique_lock<std::mutex> &lock);

        void publish(std::unique_ptr<const SystemFontScan> scan);

        DirectoryList directories_;
        mutable std::mutex mu_;
        std::mutex joinMu_;
        std::condition_variable scanned_;
        FileFaces files_;
        std::unique_ptr<const SystemFontScan> scan_;
        bool scanStarted_ = false;
        std::atomic<bool> stopScan_ = false;
        std::thread scanner_;
    };

    SystemFontIndex &systemFontIndex();
}

#endif
