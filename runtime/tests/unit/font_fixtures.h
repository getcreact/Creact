#ifndef CREACT_TESTS_UNIT_FONT_FIXTURES_H
#define CREACT_TESTS_UNIT_FONT_FIXTURES_H

#include "font_test_support.h"

#include "assets/asset_sources.h"
#include "render/backend/text/system_fonts.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    inline bool wideFontBytes(std::vector<uint8_t> &out) {
        creact::FilesystemAssetSource fs;
        for (const char *path: creact::systemFallbackFontPaths()) {
            if (fs.read(path, out) && !out.empty()) return true;
        }
        out.clear();

        return false;
    }

    inline std::vector<std::vector<uint8_t>> otherFontCandidates() {
        static const char *kPaths[] = {
            "C:/Windows/Fonts/verdana.ttf",
            "C:/Windows/Fonts/tahoma.ttf",
            "C:/Windows/Fonts/consola.ttf",
            "C:/Windows/Fonts/times.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
            "/usr/share/fonts/dejavu/DejaVuSansMono.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
            "/usr/share/fonts/liberation/LiberationMono-Regular.ttf",
            "/System/Library/Fonts/Supplemental/Courier New.ttf",
            "/Library/Fonts/Courier New.ttf",
            "/System/Library/Fonts/Supplemental/Times New Roman.ttf",
            "/Library/Fonts/Times New Roman.ttf",
        };
        std::vector<std::vector<uint8_t>> out;
        creact::FilesystemAssetSource fs;
        for (const char *path: kPaths) {
            std::vector<uint8_t> bytes;
            if (fs.read(path, bytes) && !bytes.empty()) out.push_back(std::move(bytes));
        }

        return out;
    }

}

#endif
