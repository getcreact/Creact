#ifndef CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONT_SCAN_H
#define CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONT_SCAN_H

#include "render/backend/text/font_tables.h"

#include <atomic>
#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace creact {
    struct SystemFaceRef {
        std::string path;
        int index = 0;
        FontTableInfo info;
    };

    using SystemFaceNames = std::unordered_map<std::string, std::vector<const SystemFaceRef *>>;

    struct SystemFontScan {
        std::unordered_map<std::string, std::vector<SystemFaceRef>> files;
        size_t faceCount = 0;
        SystemFaceNames byFamily;
        SystemFaceNames byFullName;
    };

    std::vector<SystemFaceRef> readSystemFaces(const std::string &path);

    std::unique_ptr<const SystemFontScan> scanFontDirectories(const std::vector<std::string> &directories,
                                                              const std::atomic<bool> &stop);
}

#endif
