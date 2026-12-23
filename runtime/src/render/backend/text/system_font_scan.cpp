#include "render/backend/text/system_font_scan.h"

#include "core/ascii.h"
#include "core/utf8_path.h"
#include "diagnostics/log.h"

#include <chrono>
#include <filesystem>
#include <optional>
#include <unordered_set>
#include <utility>

namespace creact {
    namespace {
        constexpr size_t kMaxIndexedFiles = 20000;

        using DirectoryIterator = std::filesystem::recursive_directory_iterator;

        struct ScanProgress {
            std::unordered_set<std::string> seen;
            size_t files = 0;
        };

        void indexNames(SystemFaceNames &index, const std::string &a, const std::string &b, const SystemFaceRef *face) {
            const std::string first = asciiLowered(a);
            const std::string second = asciiLowered(b);
            if (!first.empty()) index[first].push_back(face);
            if (!second.empty() && second != first) index[second].push_back(face);
        }

        void addToScan(SystemFontScan &scan, const SystemFaceRef &ref) {
            ++scan.faceCount;
            indexNames(scan.byFamily, ref.info.family, ref.info.legacyFamily, &ref);
            indexNames(scan.byFullName, ref.info.fullName, ref.info.postScriptName, &ref);
        }

        bool isFontFile(const std::filesystem::directory_entry &entry) {
            std::error_code ec;

            return entry.is_regular_file(ec) && isFontFileExtension(utf8FromPath(entry.path().extension()));
        }

        void scanFontFile(SystemFontScan &scan, const std::filesystem::directory_entry &entry, ScanProgress &progress) {
            if (!isFontFile(entry)) return;

            const std::string path = utf8FromPath(entry.path());
            if (!progress.seen.insert(asciiLowered(path)).second) return;

            ++progress.files;
            const auto &faces = scan.files.emplace(path, readSystemFaces(path)).first->second;
            for (const SystemFaceRef &ref: faces) addToScan(scan, ref);
        }

        bool advancePastEntry(DirectoryIterator &it, const std::string &dir) {
            std::error_code ec;
            it.increment(ec);
            if (!ec) return true;

            CREACT_LOG_WARN("creact: skipping an entry of font directory %s: %s", dir.c_str(), ec.message().c_str());
            if (it == DirectoryIterator()) return false;

            it.disable_recursion_pending();
            it.increment(ec);
            if (!ec) return true;

            CREACT_LOG_WARN("creact: stopped scanning font directory %s: %s", dir.c_str(), ec.message().c_str());

            return false;
        }

        void scanFontDirectory(SystemFontScan &scan, const std::string &dir, ScanProgress &progress,
                               const std::atomic<bool> &stop) {
            std::error_code ec;
            const std::filesystem::path root = pathFromUtf8(dir);
            if (!std::filesystem::is_directory(root, ec)) return;

            DirectoryIterator it(root, std::filesystem::directory_options::skip_permission_denied, ec);
            if (ec) return;

            while (it != DirectoryIterator() && progress.files < kMaxIndexedFiles &&
                   !stop.load(std::memory_order_relaxed)) {
                scanFontFile(scan, *it, progress);
                if (!advancePastEntry(it, dir)) return;
            }
        }

        long long millisecondsSince(std::chrono::steady_clock::time_point start) {
            const auto elapsed = std::chrono::steady_clock::now() - start;

            return std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
        }
    }

    std::vector<SystemFaceRef> readSystemFaces(const std::string &path) {
        std::vector<SystemFaceRef> faces;
        const int count = fontFileFaceCount(path);
        for (int i = 0; i < count; ++i) {
            if (std::optional<FontTableInfo> info = readFontFileTables(path, i)) {
                faces.push_back(SystemFaceRef{path, i, std::move(*info)});
            }
        }

        return faces;
    }

    std::unique_ptr<const SystemFontScan> scanFontDirectories(const std::vector<std::string> &directories,
                                                              const std::atomic<bool> &stop) {
        const auto started = std::chrono::steady_clock::now();
        auto scan = std::make_unique<SystemFontScan>();
        ScanProgress progress;
        for (const std::string &dir: directories) scanFontDirectory(*scan, dir, progress, stop);

        CREACT_LOG_INFO("creact: indexed %zu system font faces from %zu files in %lld ms", scan->faceCount,
                        progress.files, millisecondsSince(started));

        return scan;
    }
}
