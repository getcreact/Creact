#include "render/backend/text/system_font_index.h"

#include "core/ascii.h"
#include "render/backend/text/system_font_scan.h"
#include "render/backend/text/system_fonts.h"

#include <utility>

namespace creact {
    namespace {
        using FaceList = std::vector<const SystemFaceRef *>;

        bool looksLikePath(const std::string &name) {
            return name.find_first_of("/\\") != std::string::npos;
        }

        bool namedAs(const std::string &a, const std::string &b, const std::string &lower) {
            return asciiLowered(a) == lower || asciiLowered(b) == lower;
        }

        bool familyMatches(const FontTableInfo &info, const std::string &lower) {
            return namedAs(info.family, info.legacyFamily, lower);
        }

        bool fullNameMatches(const FontTableInfo &info, const std::string &lower) {
            return namedAs(info.fullName, info.postScriptName, lower);
        }

        std::vector<SystemFaceRef> copyFaces(const FaceList &faces) {
            std::vector<SystemFaceRef> out;
            out.reserve(faces.size());
            for (const SystemFaceRef *face: faces) out.push_back(*face);

            return out;
        }

        std::vector<SystemFaceRef> facesNamed(const SystemFaceNames &index, const std::string &lower) {
            const auto hit = index.find(lower);

            return hit == index.end() ? std::vector<SystemFaceRef>() : copyFaces(hit->second);
        }
    }

    SystemFontIndex::SystemFontIndex(DirectoryList directories) : directories_(std::move(directories)) {
    }

    SystemFontIndex::~SystemFontIndex() {
        stopScan_.store(true, std::memory_order_relaxed);
        const std::lock_guard lock(joinMu_);
        if (scanner_.joinable()) scanner_.join();
    }

    void SystemFontIndex::warm() {
        const std::lock_guard lock(mu_);
        startScanLocked();
    }

    void SystemFontIndex::finishScan() {
        warm();
        const std::lock_guard lock(joinMu_);
        if (scanner_.joinable()) scanner_.join();
    }

    bool SystemFontIndex::scanStarted() const {
        const std::lock_guard lock(mu_);

        return scanStarted_;
    }

    void SystemFontIndex::startScanLocked() {
        if (scanStarted_) return;

        scanStarted_ = true;
        scanner_ = std::thread([this] { publish(scanFontDirectories(directories_(), stopScan_)); });
    }

    void SystemFontIndex::publish(std::unique_ptr<const SystemFontScan> scan) {
        {
            const std::lock_guard lock(mu_);
            scan_ = std::move(scan);
        }
        scanned_.notify_all();
    }

    const SystemFontScan &SystemFontIndex::scannedLocked(std::unique_lock<std::mutex> &lock) {
        startScanLocked();
        scanned_.wait(lock, [this] { return scan_ != nullptr; });

        return *scan_;
    }

    const std::vector<SystemFaceRef> &SystemFontIndex::facesInFileLocked(const std::string &path) {
        if (const auto hit = files_.find(path); hit != files_.end()) return hit->second;

        return files_.emplace(path, readSystemFaces(path)).first->second;
    }

    std::vector<SystemFaceRef> SystemFontIndex::wellKnownFacesLocked(const std::string &lowerFamily) {
        FaceList byFamily, byFullName, everyFace;
        for (const std::string &file: wellKnownFontFiles(lowerFamily)) {
            for (const SystemFaceRef &ref: facesInFileLocked(file)) {
                if (familyMatches(ref.info, lowerFamily)) byFamily.push_back(&ref);
                else if (fullNameMatches(ref.info, lowerFamily)) byFullName.push_back(&ref);

                everyFace.push_back(&ref);
            }
        }

        if (!byFamily.empty()) return copyFaces(byFamily);

        return copyFaces(byFullName.empty() ? everyFace : byFullName);
    }

    std::vector<SystemFaceRef> SystemFontIndex::wellKnownByFullNameLocked(const std::string &lower) {
        FaceList matches;
        for (const std::string_view family: wellKnownFontFamilies()) {
            if (!lower.starts_with(family)) continue;

            for (const std::string &file: wellKnownFontFiles(family)) {
                for (const SystemFaceRef &ref: facesInFileLocked(file)) {
                    if (fullNameMatches(ref.info, lower)) matches.push_back(&ref);
                }
            }

            if (!matches.empty()) break;
        }

        return copyFaces(matches);
    }

    std::vector<SystemFaceRef> SystemFontIndex::find(const std::string &name) {
        if (name.empty()) return {};

        std::unique_lock lock(mu_);
        if (looksLikePath(name)) return facesInFileLocked(name);

        const std::string lower = asciiLowered(name);
        if (auto out = wellKnownFacesLocked(lower); !out.empty()) return out;

        if (auto out = wellKnownByFullNameLocked(lower); !out.empty()) return out;

        const SystemFontScan &scan = scannedLocked(lock);
        if (auto out = facesNamed(scan.byFamily, lower); !out.empty()) return out;

        return facesNamed(scan.byFullName, lower);
    }

    std::vector<SystemFaceRef> SystemFontIndex::findByFullName(const std::string &name) {
        if (name.empty()) return {};

        const std::string lower = asciiLowered(name);
        std::unique_lock lock(mu_);
        if (auto out = wellKnownByFullNameLocked(lower); !out.empty()) return out;

        return facesNamed(scannedLocked(lock).byFullName, lower);
    }

    SystemFontIndex &systemFontIndex() {
        static SystemFontIndex index(systemFontDirectories);

        return index;
    }
}
