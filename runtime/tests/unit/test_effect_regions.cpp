#include <doctest/doctest.h>

#include "effect_uniforms_fixture.h"

#include "render/backend/effect_geometry.h"

#include <limits>

namespace creact::test {
    TEST_CASE("effect regions: effectRegion rounds outward into device pixels") {
        CHECK(effectRegion(ClipRect{1, 1, 2, 2}, scaled(1.5f, 1.5f)) == ScissorRect{1, 1, 4, 4});
    }

    TEST_CASE("effect regions: effectRegion clamps to the frame, also from a negative origin") {
        CHECK(effectRegion(ClipRect{-10, -10, 1000, 1000}, kFrame) == ScissorRect{0, 0, 100, 50});
        CHECK(effectRegion(ClipRect{-2, 3, 10, 4}, kFrame) == ScissorRect{0, 3, 8, 4});
        CHECK(effectRegion(ClipRect{0, 0, 1e30f, 1e30f}, kFrame) == ScissorRect{0, 0, 100, 50});
    }

    TEST_CASE("effect regions: effectRegion of a zero or non-finite rect is empty") {
        constexpr float nan = std::numeric_limits<float>::quiet_NaN();
        constexpr float inf = std::numeric_limits<float>::infinity();
        CHECK(effectRegion(ClipRect{5, 5, 0, 0}, kFrame).empty());
        CHECK(effectRegion(ClipRect{nan, 0, 10, 10}, kFrame) == ScissorRect{});
        CHECK(effectRegion(ClipRect{0, 0, inf, 10}, kFrame) == ScissorRect{});
    }

    TEST_CASE("effect regions: intersect of disjoint regions is 0x0") {
        const ScissorRect r = intersect(ScissorRect{0, 0, 10, 10}, ScissorRect{20, 20, 5, 5});
        CHECK(r.w == 0);
        CHECK(r.h == 0);
        CHECK(intersect(ScissorRect{0, 0, 10, 10}, ScissorRect{5, 2, 10, 4}) == ScissorRect{5, 2, 5, 4});
    }

    TEST_CASE("effect regions: downsampledRegion rounds outward") {
        CHECK(downsampledRegion(ScissorRect{3, 5, 10, 6}, 1) == ScissorRect{1, 2, 6, 4});
        CHECK(downsampledRegion(ScissorRect{3, 5, 10, 6}, 0) == ScissorRect{3, 5, 10, 6});
        CHECK(downsampledRegion(ScissorRect{8, 8, 8, 8}, 2) == ScissorRect{2, 2, 2, 2});
    }

    TEST_CASE("effect regions: the downsampled frame is the half-size target with its scale divided per level") {
        const EffectFrame reduced = downsampledFrame(EffectFrame{101, 51, 2.0f, 1.0f, true}, 3);
        CHECK(reduced.width == 51);
        CHECK(reduced.height == 26);
        CHECK(reduced.scaleX == 0.25f);
        CHECK(reduced.scaleY == 0.125f);
        CHECK(reduced.bottomUp);
    }

    TEST_CASE("effect regions: every downsample level of a full-frame region fits the half-size target") {
        const EffectFrame frame{101, 51, 1.0f, 1.0f, false};
        for (int levels = 1; levels <= 6; ++levels) {
            CAPTURE(levels);
            const EffectFrame reduced = downsampledFrame(frame, levels);
            const ScissorRect level = downsampledRegion(ScissorRect{0, 0, frame.width, frame.height}, levels);
            CHECK(intersect(level, ScissorRect{0, 0, reduced.width, reduced.height}) == level);
        }
    }

    TEST_CASE("effect regions: localRegion and localFrame move a device rect into a target's own pixels") {
        const EffectTarget space{30, 12, 64, 32};
        CHECK(localRegion(ScissorRect{40, 20, 10, 5}, space) == ScissorRect{10, 8, 10, 5});
        const EffectFrame local = localFrame(EffectFrame{640, 480, 1.5f, 2.0f, true}, space);
        CHECK(local.width == 64);
        CHECK(local.height == 32);
        CHECK(local.scaleX == 1.5f);
        CHECK(local.bottomUp);
    }

    TEST_CASE("effect regions: a backdrop copy starts at the region and rounds its size up within the frame") {
        const EffectTarget space = backdropSpace(ScissorRect{30, 12, 70, 20}, kFrame);
        CHECK(space.x == 30);
        CHECK(space.y == 12);
        CHECK(space.width == 100);
        CHECK(space.height == 50);
    }
}
