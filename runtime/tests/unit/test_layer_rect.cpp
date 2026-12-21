#include "render/backend/draw/draw_types.h"
#include "render/backend/draw/layer_rect.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("layer rect: a target extent rounds up to the step but never past the framebuffer") {
        CHECK(layerTargetExtent(0, 300) == 0);
        CHECK(layerTargetExtent(1, 300) == kLayerTargetStep);
        CHECK(layerTargetExtent(64, 300) == 64);
        CHECK(layerTargetExtent(65, 300) == 128);
        CHECK(layerTargetExtent(290, 300) == 300);
        CHECK(layerTargetExtent(300, 300) == 300);
    }

    TEST_CASE("layer rect: logical bounds round outward into device pixels and clamp to the framebuffer") {
        const LayerSpace space = layerSpaceFor(200.0f, 100.0f, 1.5f, 1.5f);
        CHECK(space.width == 300);
        CHECK(space.height == 150);

        const LayerRect r = layerRectFor(ClipRect{19, 19, 62, 42}, space);
        CHECK(r.x == 28);
        CHECK(r.y == 28);
        CHECK(r.w == 94);
        CHECK(r.h == 64);
        CHECK(r.targetW == 128);
        CHECK(r.targetH == 64);

        const LayerRect edge = layerRectFor(ClipRect{-10, 90, 50, 50}, space);
        CHECK(edge.x == 0);
        CHECK(edge.w == 60);
        CHECK(edge.y == 134);
        CHECK(edge.h == 16);

        const LayerRect full = fullLayerRect(space);
        CHECK(full.w == 300);
        CHECK(full.targetW == 300);
        CHECK(full.targetH == 150);
    }

    TEST_CASE("layer rect: origins land on even pixels so 2x2 derivative quads match the framebuffer") {
        const LayerRect r = layerRectFor(ClipRect{19, 33, 10, 10}, LayerSpace{1.0f, 1.0f, 200, 100});
        CHECK(r.x == 18);
        CHECK(r.y == 32);
        CHECK(r.w == 11);
        CHECK(r.h == 11);

        const LayerRect flipped = layerRectFor(ClipRect{0, 10, 50, 20}, LayerSpace{1.0f, 1.0f, 200, 101, true});
        CHECK(flipped.y == 10);
        CHECK(flipped.targetH == 65);
        CHECK((flipped.y + flipped.targetH - 101) % 2 == 0);

        const LayerRect tall = layerRectFor(ClipRect{0, 0, 50, 101}, LayerSpace{1.0f, 1.0f, 200, 101, true});
        CHECK(tall.targetH == 101);
    }
}
