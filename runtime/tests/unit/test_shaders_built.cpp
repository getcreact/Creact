#include <doctest/doctest.h>

#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#ifndef CREACT_SHADERS_BUILD_DIR
#define CREACT_SHADERS_BUILD_DIR ""
#endif

#ifndef CREACT_SHADER_BLOB_EXTENSIONS
#define CREACT_SHADER_BLOB_EXTENSIONS ""
#endif

namespace creact::test {
    namespace {
        constexpr bool kShadersDirKnown = sizeof(CREACT_SHADERS_BUILD_DIR) > 1;

        constexpr const char *kShaderStems[] = {
            "box.vert",   "box.frag",  "text.vert", "text.frag", "image.vert",
            "image.frag", "blur.vert", "blur.frag", "blit.vert", "blit.frag",
        };

        bool existsAndNonEmpty(const std::filesystem::path &path) {
            std::error_code ec;
            if (!std::filesystem::exists(path, ec)) return false;

            const auto size = std::filesystem::file_size(path, ec);

            return !ec && size > 0;
        }

        std::vector<std::string> compiledExtensions() {
            std::vector<std::string> extensions;
            std::stringstream list(CREACT_SHADER_BLOB_EXTENSIONS);
            for (std::string ext; std::getline(list, ext, ',');) {
                if (!ext.empty()) extensions.push_back(ext);
            }

            return extensions;
        }
    }

    TEST_CASE("compiled shaders: every blob lands non-empty in the build dir" * doctest::skip(!kShadersDirKnown)) {
        const std::filesystem::path root(CREACT_SHADERS_BUILD_DIR);
        std::error_code ec;
        REQUIRE_MESSAGE(std::filesystem::exists(root, ec), "shader build dir does not exist: " << root.string());

        const std::vector<std::string> extensions = compiledExtensions();
        REQUIRE_FALSE(extensions.empty());

        for (const std::string &ext: extensions) {
            for (const char *stem: kShaderStems) {
                const std::filesystem::path blob = root / (std::string(stem) + "." + ext);
                CHECK_MESSAGE(existsAndNonEmpty(blob), "missing or empty: " << blob.string());
            }
        }
    }
}
