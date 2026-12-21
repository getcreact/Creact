#include <doctest/doctest.h>

#include "compositing_fixtures.h"

#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/draw_target.h"
#include "render/backend/draw/layer_groups.h"

#include <optional>
#include <span>

namespace creact::test {
    namespace {
        BoxInstance boxAt(float x, float y, float w, float h) {
            BoxInstance b{};
            b.x = x;
            b.y = y;
            b.w = w;
            b.h = h;
            b.fillR = 1.0f;
            b.fillA = 1.0f;

            return b;
        }

        DrawSurface surfaceOf(float w, float h) {
            DrawSurface s;
            s.width = w;
            s.height = h;

            return s;
        }
    }

    TEST_CASE("layer groups: a group holding one box folds its opacity into the box instead of a layer") {
        DrawBuffers buffers;
        const DrawSurface s = surfaceOf(100.0f, 100.0f);
        LayerGroups groups;
        groups.beginFrame();
        const LayerGroups::Group group = groups.begin(buffers);
        buffers.addBox(boxAt(10.0f, 10.0f, 20.0f, 20.0f));
        groups.end(DrawTarget{buffers, s}, group, 0.5f);

        CHECK(countKind(buffers.commands(), DrawKind::BeginLayer) == 0);
        CHECK(groups.count() == 0);
        REQUIRE(buffers.boxes().size() == 1);
        CHECK(buffers.boxes()[0].fillA == doctest::Approx(0.5f));
        CHECK(buffers.boxes()[0].fillR == doctest::Approx(0.5f));
    }

    TEST_CASE("layer groups: overlapping boxes close as one layer bounded by their pixels plus a one pixel margin") {
        DrawBuffers buffers;
        const DrawSurface s = surfaceOf(100.0f, 100.0f);
        LayerGroups groups;
        groups.beginFrame();
        const LayerGroups::Group group = groups.begin(buffers);
        buffers.addBox(boxAt(10.5f, 10.0f, 20.0f, 20.0f));
        buffers.addBox(boxAt(20.0f, 20.0f, 20.0f, 20.0f));
        groups.end(DrawTarget{buffers, s}, group, 0.5f);

        CHECK(groups.count() == 1);
        REQUIRE(countKind(buffers.commands(), DrawKind::BeginLayer) == 1);
        const ClipRect &bounds = buffers.commands()[group.cmd].clip;
        CHECK(bounds.x == doctest::Approx(9.0f));
        CHECK(bounds.y == doctest::Approx(9.0f));
        CHECK(bounds.w == doctest::Approx(32.0f));
        CHECK(bounds.h == doctest::Approx(32.0f));
        CHECK(buffers.boxes()[0].fillA == doctest::Approx(1.0f));
    }

    TEST_CASE("layer groups: a group drawn entirely off the surface is dropped with its instances") {
        DrawBuffers buffers;
        const DrawSurface s = surfaceOf(100.0f, 100.0f);
        LayerGroups groups;
        groups.beginFrame();
        buffers.addBox(boxAt(0.0f, 0.0f, 10.0f, 10.0f));
        const size_t commandsBefore = buffers.commands().size();
        const LayerGroups::Group group = groups.begin(buffers);
        buffers.addBox(boxAt(200.0f, 200.0f, 10.0f, 10.0f));
        buffers.addBox(boxAt(220.0f, 200.0f, 10.0f, 10.0f));
        groups.end(DrawTarget{buffers, s}, group, 0.5f);

        CHECK(groups.count() == 0);
        CHECK(buffers.commands().size() == commandsBefore);
        CHECK(buffers.boxes().size() == 1);
    }

    TEST_CASE("layer groups: nesting stops granting layers at the maximum depth until one closes") {
        DrawBuffers buffers;
        LayerGroups groups;
        groups.beginFrame();
        CHECK_FALSE(groups.overLayer());
        for (size_t i = 0; i < LayerGroups::kMaxNestedLayers; ++i) {
            CHECK(groups.depthLeft());
            groups.begin(buffers);
        }

        CHECK(groups.overLayer());
        CHECK_FALSE(groups.depthLeft());

        groups.beginFrame();
        CHECK(groups.depthLeft());
        CHECK_FALSE(groups.overLayer());
    }

    TEST_CASE("layer groups: pixelRect rounds outward and stays inside the surface and the open clip") {
        DrawBuffers buffers;
        const DrawSurface s = surfaceOf(50.0f, 40.0f);
        const std::optional<ClipRect> rounded = pixelRect(DrawTarget{buffers, s},
                                                          AffineBounds{1.5f, 2.25f, 60.0f, 9.5f});
        REQUIRE(rounded);
        CHECK(rounded->x == doctest::Approx(1.0f));
        CHECK(rounded->y == doctest::Approx(2.0f));
        CHECK(rounded->w == doctest::Approx(49.0f));
        CHECK(rounded->h == doctest::Approx(8.0f));

        buffers.beginClip(ClipRect{0.0f, 0.0f, 5.0f, 5.0f});
        const std::optional<ClipRect> clipped = pixelRect(DrawTarget{buffers, s},
                                                          AffineBounds{3.0f, 3.0f, 20.0f, 20.0f});
        REQUIRE(clipped);
        CHECK(clipped->w == doctest::Approx(2.0f));
        CHECK(clipped->h == doctest::Approx(2.0f));

        CHECK_FALSE(pixelRect(DrawTarget{buffers, s}, AffineBounds{10.0f, 10.0f, 20.0f, 20.0f}));
    }

    TEST_CASE("layer groups: the root layer wraps the frame only when something reads the backdrop") {
        DrawBuffers buffers;
        const DrawSurface s = surfaceOf(100.0f, 100.0f);
        LayerGroups groups;
        groups.beginFrame();
        groups.reserveRootLayer(DrawTarget{buffers, s});
        buffers.addBox(boxAt(0.0f, 0.0f, 10.0f, 10.0f));
        groups.wrapInRootLayer(DrawTarget{buffers, s});
        const std::span<const DrawCmd> plain =
            std::span<const DrawCmd>(buffers.commands()).subspan(groups.firstCommand());
        CHECK(countKind(plain, DrawKind::BeginLayer) == 0);
        CHECK(groups.count() == 0);

        buffers.clear();
        groups.beginFrame();
        groups.reserveRootLayer(DrawTarget{buffers, s});
        buffers.addBox(boxAt(0.0f, 0.0f, 10.0f, 10.0f));
        LayerEffect blur;
        blur.blur = 2.0f;
        buffers.addBackdrop(ClipRect{0.0f, 0.0f, 10.0f, 10.0f}, buffers.addEffect(blur));
        groups.wrapInRootLayer(DrawTarget{buffers, s});
        CHECK(groups.firstCommand() == 0);
        CHECK(buffers.commands().front().kind == DrawKind::BeginLayer);
        CHECK(buffers.commands().back().kind == DrawKind::EndLayer);
        CHECK(buffers.commands().back().layer == buffers.commands().front().layer);
        CHECK(groups.count() == 1);
    }
}
