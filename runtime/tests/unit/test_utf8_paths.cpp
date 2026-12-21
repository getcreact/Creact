#include <doctest/doctest.h>

#include "file_fixtures.h"

#include "assets/asset_sources.h"
#include "engine/bytecode_cache.h"
#include "host/file_watch.h"

#include <filesystem>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        const char *kNonAsciiDir = "\xE6\xB5\x8B\xE8\xAF\x95";
        const char *kNonAsciiFont = "\xC3\xBC\xE5\xAD\x97.ttf";

        std::filesystem::path fromUtf8(const std::string &utf8) {
            return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
        }

        std::string toUtf8(const std::filesystem::path &path) {
            const std::u8string u8 = path.generic_u8string();

            return std::string(u8.begin(), u8.end());
        }

        struct NonAsciiRoot {
            TempDir dir{"utf8"};
            std::filesystem::path root = dir.path() / fromUtf8(kNonAsciiDir);
            std::string rootUtf8 = toUtf8(root);

            NonAsciiRoot() { std::filesystem::create_directories(root / "fonts"); }
        };
    }

    TEST_CASE("asset source: reads and finds files under a non-ASCII root") {
        NonAsciiRoot r;
        writeFile(r.root / "app.bundle.js", "globalThis.x = 1;");
        FilesystemAssetSource source(r.rootUtf8);

        std::vector<uint8_t> bytes;
        CHECK(source.read("app.bundle.js", bytes));
        CHECK(bytes.size() == 17);
        CHECK(source.exists("app.bundle.js"));
    }

    TEST_CASE("asset source: refuses paths that leave the assets root") {
        NonAsciiRoot r;
        writeFile(r.dir.path() / "secret.txt", "secret");
        writeFile(r.root / "fonts" / "inside.txt", "inside");
        FilesystemAssetSource source(r.rootUtf8);
        const std::string absolute = toUtf8(r.dir.path() / "secret.txt");

        std::vector<uint8_t> bytes;
        CHECK_FALSE(source.read("../secret.txt", bytes));
        CHECK_FALSE(source.read("fonts/../../secret.txt", bytes));
        CHECK_FALSE(source.read(absolute, bytes));
        CHECK_FALSE(source.exists("../secret.txt"));
        CHECK_FALSE(source.exists(absolute));

        std::vector<std::string> names;
        CHECK_FALSE(source.list("..", names));
        CHECK(names.empty());
        CHECK(source.read("fonts/inside.txt", bytes));
    }

    TEST_CASE("asset source: lists non-ASCII file names as UTF-8") {
        NonAsciiRoot r;
        writeFile(r.root / "fonts" / fromUtf8(kNonAsciiFont), "font");
        FilesystemAssetSource source(r.rootUtf8);

        std::vector<std::string> names;
        CHECK(source.list("fonts", names));
        CHECK(names == std::vector<std::string>{std::string("fonts/") + kNonAsciiFont});
    }

    TEST_CASE("file watch: stats a file under a non-ASCII path") {
        NonAsciiRoot r;
        writeFile(r.root / "app.bundle.js", "x");
        FileWatch watch;

        const std::string path = r.rootUtf8 + "/app.bundle.js";
        watch.watch(path);

        CHECK(watch.cachedMTime(path).has_value());
    }

    TEST_CASE("bytecode cache: round-trips an image under a non-ASCII path") {
        NonAsciiRoot r;
        const std::string path = r.rootUtf8 + "/app.bundle.qbc";
        const std::string source = "globalThis.x = 1;";
        const std::vector<uint8_t> blob{1, 2, 3, 4};
        const bytecode::CacheHeader header = bytecode::headerFor(source);

        REQUIRE(bytecode::writeImage(path, header, blob));

        CHECK(bytecode::readImage(path, &header) == blob);
        CHECK(std::filesystem::exists(r.root / "app.bundle.qbc"));
    }

    TEST_CASE("bytecode cache: an image of another source or a missing file reads as nothing") {
        NonAsciiRoot r;
        const std::string path = r.rootUtf8 + "/app.bundle.qbc";
        const std::vector<uint8_t> blob{1, 2, 3, 4};
        REQUIRE(bytecode::writeImage(path, bytecode::headerFor("globalThis.x = 1;"), blob));

        const bytecode::CacheHeader other = bytecode::headerFor("globalThis.y = 2;");
        CHECK_FALSE(bytecode::readImage(path, &other));
        CHECK(bytecode::readImage(path, nullptr) == blob);
        CHECK_FALSE(bytecode::readImage(r.rootUtf8 + "/missing.qbc", nullptr));
    }
}
