#include <doctest/doctest.h>

#include "skipped_cases.h"

#include "modules/svg_raster/thorvg_rasterizer.h"
#include "render/svg/svg_current_color.h"
#include "render/svg/svg_markup.h"
#include "render/svg/svg_rasterizer.h"

#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        constexpr uint32_t kDefaultSnapshotWidth = 1024;
        constexpr creact::Color kSnapshotInk{0.1f, 0.1f, 0.12f, 1.0f};

        uint32_t snapshotWidth() {
            const char *text = std::getenv("CREACT_SVG_RASTER_WIDTH");
            const long parsed = text ? std::strtol(text, nullptr, 10) : 0;
            if (parsed <= 0 || parsed > long(creact::kMaxSvgRasterSide)) return kDefaultSnapshotWidth;

            return uint32_t(parsed);
        }

        std::string readText(const std::filesystem::path &path) {
            std::ifstream in(path, std::ios::binary);

            return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }

        bool snapshot(const std::filesystem::path &svgPath, uint32_t width) {
            const std::string markup = readText(svgPath);
            const creact::SvgIntrinsicSize intrinsic = creact::svgIntrinsicSize(markup);
            if (!intrinsic.known()) return false;

            const auto height = uint32_t(std::lround(width * intrinsic.height / intrinsic.width));
            const std::string themed = creact::withCurrentColor(markup, kSnapshotInk);
            const std::optional<std::vector<uint32_t>> rgba = creact::rasterizeSvg(themed, width, height);
            if (!rgba) return false;

            std::filesystem::path pngPath = svgPath;
            pngPath.replace_extension(".png");

            return stbi_write_png(pngPath.string().c_str(), int(width), int(height), 4, rgba->data(), int(width * 4)) !=
                   0;
        }
    }

    TEST_CASE("svg snapshots: every .svg in CREACT_SVG_RASTER_DIR is rasterized to a .png beside it") {
        const char *dir = std::getenv("CREACT_SVG_RASTER_DIR");
        if (!dir || !*dir) {
            MESSAGE("set CREACT_SVG_RASTER_DIR to rasterize a folder of .svg files; skipping");

            return;
        }

        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");

        const uint32_t width = snapshotWidth();
        size_t written = 0;
        for (const auto &entry: std::filesystem::directory_iterator(dir)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".svg") continue;

            INFO(entry.path().string());
            CHECK(snapshot(entry.path(), width));
            ++written;
        }

        CHECK(written > 0);
    }
}
