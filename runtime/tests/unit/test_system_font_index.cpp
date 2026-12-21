#include <doctest/doctest.h>

#include "file_fixtures.h"
#include "font_test_support.h"
#include "skipped_cases.h"
#include "synthetic_font.h"

#include "core/ascii.h"
#include "render/backend/text/font_atlas.h"
#include "render/backend/text/font_tables.h"
#include "render/backend/text/system_font_index.h"
#include "render/backend/text/system_fonts.h"

#include <algorithm>
#include <atomic>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace creact::test {
    namespace {
        bool anyInstalled(const std::vector<std::string> &files) {
            return std::ranges::any_of(files, [](const std::string &file) { return fontFileFaceCount(file) > 0; });
        }

        std::string installedWellKnownFamily() {
            for (const std::string_view family: wellKnownFontFamilies()) {
                if (anyInstalled(wellKnownFontFiles(family))) return std::string(family);
            }

            return {};
        }

        bool anyFallbackFontInstalled() {
            return std::ranges::any_of(systemFallbackFontPaths(),
                                       [](const char *path) { return fontFileFaceCount(path) > 0; });
        }

        std::string shouted(std::string_view name) {
            std::string out(name);
            for (char &c: out) c = asciiUpper(c);

            return out;
        }

        struct ScanRecord {
            std::atomic<int> scans = 0;
            std::thread::id scannedOn;
        };

        SystemFontIndex::DirectoryList recordedDirectory(const TempDir &dir, ScanRecord &record) {
            return [path = dir.path().string(), &record] {
                ++record.scans;
                record.scannedOn = std::this_thread::get_id();

                return std::vector<std::string>{path};
            };
        }
    }

    TEST_CASE("system font index: an empty name finds nothing") {
        CHECK(systemFontIndex().find("").empty());
        CHECK(systemFontIndex().findByFullName("").empty());
    }

    TEST_CASE("system font index: a missing path finds nothing and does not build the index") {
        const bool builtBefore = systemFontIndex().scanStarted();
        CHECK(systemFontIndex().find("no/such/font.ttf").empty());
        CHECK(systemFontIndex().scanStarted() == builtBefore);
    }

    TEST_CASE("system font index: a path returns every face of that file") {
        const TempDir dir("system_font_index");
        const std::string single = dir.file("Single.ttf");
        const std::string collection = dir.file("Collection.ttc");
        writeFile(single, syntheticFont({.family = "Single Face"}));
        writeFile(collection, syntheticCollection({{.family = "First Face"}, {.family = "Second Face"}}));

        const std::vector<SystemFaceRef> one = systemFontIndex().find(single);
        REQUIRE(one.size() == 1);
        CHECK(one[0].index == 0);
        CHECK(one[0].info.family == "Single Face");

        const std::vector<SystemFaceRef> both = systemFontIndex().find(collection);
        REQUIRE(both.size() == 2);
        CHECK(both[0].index == 0);
        CHECK(both[0].info.family == "First Face");
        CHECK(both[1].index == 1);
        CHECK(both[1].info.family == "Second Face");
    }

    TEST_CASE("system font index: well known families and full names resolve without the full scan") {
        const std::string family = installedWellKnownFamily();
        if (family.empty()) CREACT_SKIP_CASE(SystemFont, "no well-known system font family is installed");

        const bool builtBefore = systemFontIndex().scanStarted();

        const std::vector<SystemFaceRef> faces = systemFontIndex().find(shouted(family));
        REQUIRE_FALSE(faces.empty());
        for (const SystemFaceRef &face: faces) {
            CHECK((asciiLowered(face.info.family) == family || asciiLowered(face.info.legacyFamily) == family));
        }

        const SystemFaceRef &first = faces.front();
        const std::vector<SystemFaceRef> byFullName = systemFontIndex().findByFullName(first.info.fullName);
        REQUIRE(byFullName.size() == 1);
        CHECK(byFullName[0].path == first.path);
        CHECK(byFullName[0].index == first.index);

        CHECK(systemFontIndex().scanStarted() == builtBefore);
    }

    TEST_CASE("system font index: an unknown family builds the index once and stays empty") {
        if (!anyFallbackFontInstalled()) CREACT_SKIP_CASE(SystemFont, "no system font is installed");

        CHECK(systemFontIndex().find("creact no such family").empty());
        CHECK(systemFontIndex().scanStarted());
        CHECK(systemFontIndex().find("creact no such family").empty());
    }

    TEST_CASE("system font index: warming scans the font directories on a worker thread") {
        const TempDir dir("font_index_worker");
        writeFile(dir.file("Probe.ttf"), syntheticFont({.family = "Creact Probe Sans"}));
        ScanRecord record;
        SystemFontIndex index(recordedDirectory(dir, record));
        CHECK_FALSE(index.scanStarted());

        index.warm();
        CHECK(index.scanStarted());

        const std::vector<SystemFaceRef> faces = index.find("creact probe sans");
        REQUIRE(faces.size() == 1);
        CHECK(faces[0].info.family == "Creact Probe Sans");
        CHECK(record.scannedOn != std::this_thread::get_id());
    }

    TEST_CASE("system font index: finishing the scan starts it and returns once the worker is gone") {
        const TempDir dir("font_index_finish");
        writeFile(dir.file("Probe.ttf"), syntheticFont({.family = "Creact Probe Slab"}));
        ScanRecord record;
        SystemFontIndex index(recordedDirectory(dir, record));

        index.finishScan();
        CHECK(index.scanStarted());
        CHECK(record.scans == 1);
        CHECK(record.scannedOn != std::this_thread::get_id());

        index.finishScan();
        CHECK(index.find("creact probe slab").size() == 1);
        CHECK(record.scans == 1);
    }

    TEST_CASE("system font index: lookups before and after warming share one scan") {
        const TempDir dir("font_index_once");
        writeFile(dir.file("Probe.ttf"), syntheticFont({.family = "Creact Probe Serif", .style = "Italic"}));
        ScanRecord record;
        SystemFontIndex index(recordedDirectory(dir, record));

        REQUIRE(index.findByFullName("Creact Probe Serif Italic").size() == 1);
        index.warm();
        CHECK(index.find("Creact Probe Serif").size() == 1);
        CHECK(index.find("creact no such family").empty());
        CHECK(record.scans == 1);
    }

    TEST_CASE("system font index: an index destroyed while scanning joins its worker") {
        const TempDir dir("font_index_stop");
        for (int i = 0; i < 64; ++i) {
            writeFile(dir.file("Probe" + std::to_string(i) + ".ttf"), syntheticFont({.family = "Creact Probe Mono"}));
        }

        ScanRecord record;
        {
            SystemFontIndex index(recordedDirectory(dir, record));
            index.warm();
        }

        CHECK(record.scans == 1);
    }

    TEST_CASE("system font index: loading fonts into an atlas starts the process wide scan") {
        FontMemoryAssets assets;
        FontAtlas atlas;
        atlas.loadFonts(assets);

        CHECK(systemFontIndex().scanStarted());
    }
}
