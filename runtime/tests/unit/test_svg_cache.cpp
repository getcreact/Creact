#include <doctest/doctest.h>

#include "module_fixture.h"
#include "skipped_cases.h"

#include "diagnostics/log.h"
#include "modules/svg_raster/thorvg_rasterizer.h"
#include "render/generated_images.h"
#include "render/svg/svg_raster_cache.h"
#include "render/svg/svg_rasterizer.h"

#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    namespace {
        constexpr const char *kHalfRed = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 4 4'>"
                                         "<rect x='0' y='0' width='2' height='4' fill='#ff0000'/></svg>";

        constexpr const char *kThemedSquare = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 4 4'>"
                                              "<rect width='4' height='4' fill='currentColor'/></svg>";

        struct SvgCacheScene {
            PrimitiveNode node;
            std::vector<std::string> invalidated;
            SvgRasterCache cache;

            explicit SvgCacheScene(std::string markup) {
                node.type = PrimitiveType::Svg;
                node.layout.w = 4;
                node.layout.h = 4;
                setMarkup(std::move(markup));
                cache.track(&node);
            }

            void setMarkup(std::string markup) {
                node.editMedia().svg.markup = std::move(markup);
                ++node.editMedia().svg.revision;
            }

            void update(float scale = 1.0f) {
                cache.update(scale, scale, [this](const std::string &asset) { invalidated.push_back(asset); });
            }

            std::string asset() const { return node.media().svg.asset; }
        };
    }

    TEST_CASE("svg cache: pixel size follows the device scale and is clamped to the maximum side") {
        const creact::SvgPixelSize scaled = creact::svgPixelSize(24.0f, 12.0f, 2.0f, 2.0f);
        CHECK(scaled.width == 48u);
        CHECK(scaled.height == 24u);

        const creact::SvgPixelSize clamped = creact::svgPixelSize(10000.0f, 5000.0f, 1.0f, 1.0f);
        CHECK(clamped.width == creact::kMaxSvgRasterSide);
        CHECK(clamped.height == creact::kMaxSvgRasterSide / 2);
        CHECK(creact::svgPixelSize(0.2f, 10.0f, 1.0f, 1.0f).empty());
    }

    TEST_CASE("svg cache: the first update rasterizes into a generated image at the node's pixel size") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");
        const size_t imagesBefore = creact::generatedImageCount();
        SvgCacheScene scene(kHalfRed);
        installSvgRaster(scene.cache);
        scene.update();

        CHECK(scene.cache.rasterizations() == 1);
        REQUIRE_FALSE(scene.asset().empty());
        CHECK(creact::isGeneratedImage(scene.asset()));
        CHECK(creact::generatedImageCount() == imagesBefore + 1);
        CHECK(scene.invalidated.empty());

        const creact::DecodedImage copy = creact::copyGeneratedImage(scene.asset());
        REQUIRE(copy);
        CHECK(copy.width == 4u);
        CHECK(copy.height == 4u);
    }

    TEST_CASE("svg cache: moving a node or recolouring markup without currentColor does not rasterize again") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");
        SvgCacheScene scene(kHalfRed);
        installSvgRaster(scene.cache);
        scene.update();
        scene.update();

        scene.node.layout.x = 50;
        scene.node.paint.textColor = Color{0.0f, 1.0f, 0.0f, 1.0f};
        scene.update();

        CHECK(scene.cache.rasterizations() == 1);
    }

    TEST_CASE("svg cache: a new device scale rasterizes again into the same asset and invalidates its texture") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");
        SvgCacheScene scene(kHalfRed);
        installSvgRaster(scene.cache);
        scene.update();
        const std::string asset = scene.asset();

        scene.update(2.0f);

        CHECK(scene.cache.rasterizations() == 2);
        CHECK(scene.asset() == asset);
        REQUIRE(scene.invalidated.size() == 1);
        CHECK(scene.invalidated.back() == asset);
        CHECK(creact::copyGeneratedImage(asset).width == 8u);
    }

    TEST_CASE("svg cache: markup using currentColor rasterizes again in the node's new colour") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");
        SvgCacheScene scene(kThemedSquare);
        installSvgRaster(scene.cache);
        scene.update();
        CHECK(scene.cache.rasterizations() == 1);

        scene.node.paint.textColor = Color{0.0f, 0.0f, 1.0f, 1.0f};
        scene.update();
        CHECK(scene.cache.rasterizations() == 2);

        const creact::DecodedImage blue = creact::copyGeneratedImage(scene.asset());
        REQUIRE(blue);
        CHECK(blue.pixels.get()[2] == 255);
        CHECK(blue.pixels.get()[0] == 0);
    }

    TEST_CASE("svg cache: a node laid out at zero size keeps its last raster") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");
        SvgCacheScene scene(kHalfRed);
        installSvgRaster(scene.cache);
        scene.update();
        const std::string asset = scene.asset();

        scene.node.layout.w = 0;
        scene.update();

        CHECK(scene.cache.rasterizations() == 1);
        CHECK(scene.asset() == asset);
    }

    TEST_CASE("svg cache: forgetting a node releases its image and invalidates the texture on the next update") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");
        const size_t imagesBefore = creact::generatedImageCount();
        SvgCacheScene scene(kHalfRed);
        installSvgRaster(scene.cache);
        scene.update();
        const std::string asset = scene.asset();

        scene.cache.forget(&scene.node);
        CHECK(scene.asset().empty());
        CHECK(scene.cache.trackedCount() == 0);
        CHECK(creact::generatedImageCount() == imagesBefore);
        CHECK(scene.invalidated.empty());

        scene.update();
        REQUIRE(scene.invalidated.size() == 1);
        CHECK(scene.invalidated.front() == asset);
    }

    TEST_CASE("svg cache: without the svg-raster module an svg draws nothing and says so once") {
        creact::diag::resetWarnOnce("svg-raster-missing");
        SvgCacheScene scene(kHalfRed);
        scene.update();
        CHECK(scene.asset().empty());
        CHECK(scene.cache.rasterizations() == 1);
        CHECK(creact::diag::warnOnceCount("svg-raster-missing") == 1);

        scene.setMarkup(kHalfRed);
        scene.update();
        CHECK(scene.asset().empty());
        CHECK(creact::diag::warnOnceCount("svg-raster-missing") == 1);
    }

    TEST_CASE("svg cache: an emptied or unparsable markup drops the texture") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");
        SvgCacheScene scene(kHalfRed);
        installSvgRaster(scene.cache);
        scene.update();
        const std::string asset = scene.asset();
        REQUIRE_FALSE(asset.empty());

        scene.setMarkup("not an svg document");
        scene.update();
        CHECK(scene.asset().empty());
        CHECK_FALSE(creact::copyGeneratedImage(asset));
        REQUIRE(scene.invalidated.size() == 1);
        CHECK(scene.invalidated.front() == asset);

        const size_t attempts = scene.cache.rasterizations();
        scene.update();
        CHECK(scene.cache.rasterizations() == attempts);

        scene.setMarkup(kHalfRed);
        scene.update();
        REQUIRE_FALSE(scene.asset().empty());
        scene.setMarkup("");
        scene.update();
        CHECK(scene.asset().empty());
        CHECK(scene.cache.rasterizations() == attempts + 1);
    }
}
