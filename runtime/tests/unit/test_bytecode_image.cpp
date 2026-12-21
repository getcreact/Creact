#include <doctest/doctest.h>

#include "engine_test_support.h"
#include "file_fixtures.h"

#include <filesystem>
#include <string>

namespace creact::test {
    namespace {
        constexpr const char *kBundle = "globalThis.__probe = 41 + 1;";

        void compileImage(const std::string &image) {
            EngineFixture fx;
            std::string err;
            REQUIRE_MESSAGE(fx.rt.compileToBytecodeFile(kBundle, "<test-bundle>", image, &err), err);
        }

        bool imageLoads(const std::string &image, std::string *error = nullptr) {
            EngineFixture fx;
            std::string err;
            const bool loaded = fx.rt.evalBytecodeFile(image, &err);
            if (error) *error = err;

            return loaded;
        }

        std::string withByte(std::string bytes, size_t at, char value) {
            bytes[at] = value;

            return bytes;
        }

        std::string withTailFlipped(std::string bytes) {
            for (size_t i = bytes.size() - 16; i < bytes.size(); ++i) bytes[i] ^= 0xFF;

            return bytes;
        }
    }

    TEST_CASE("bytecode image: a compiled image runs without its source") {
        TempDir dir("precompiled");
        const std::string image = dir.file("app.bundle.qbc");
        compileImage(image);
        REQUIRE(std::filesystem::exists(image));

        EngineFixture fx;
        std::string err;
        REQUIRE_MESSAGE(fx.rt.evalBytecodeFile(image, &err), err);
        CHECK(fx.holds("globalThis.__probe === 42"));
    }

    TEST_CASE("bytecode image: a damaged or missing image is refused") {
        TempDir dir("precompiled_bad");
        const std::string image = dir.file("app.bundle.qbc");
        compileImage(image);
        const std::string good = readFile(image);

        SUBCASE("missing file") {
            std::string err;
            CHECK_FALSE(imageLoads(dir.file("nope.qbc"), &err));
            CHECK_FALSE(err.empty());
        }

        SUBCASE("payload corrupted") {
            writeFile(image, withTailFlipped(good));
            CHECK_FALSE(imageLoads(image));
        }

        SUBCASE("wrong pointer size recorded") {
            writeFile(image, withByte(good, 20, char(4)));
            CHECK_FALSE(imageLoads(image));
        }

        SUBCASE("wrong endianness recorded") {
            writeFile(image, withByte(good, 24, char(2)));
            CHECK_FALSE(imageLoads(image));
        }

        writeFile(image, good);
        std::string err;
        CHECK_MESSAGE(imageLoads(image, &err), err);
    }
}
