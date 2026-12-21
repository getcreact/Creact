#include <doctest/doctest.h>

#include "render/corner_radii.h"
#include "render/style/clip_path.h"
#include "render/style/clip_path_geometry.h"

#include <optional>

namespace creact::test {
    TEST_CASE("corner radii: radii that fit every side are kept") {
        float radii[4] = {40.0f, 40.0f, 0.0f, 0.0f};
        scaleCornerRadii(radii, 300.0f, 50.0f);
        CHECK(radii[0] == 40.0f);
        CHECK(radii[1] == 40.0f);
    }

    TEST_CASE("corner radii: the most overlapping side shrinks all four radii by its factor") {
        float radii[4] = {100.0f, 10.0f, 10.0f, 10.0f};
        scaleCornerRadii(radii, 300.0f, 50.0f);
        const float factor = 50.0f / 110.0f;
        CHECK(radii[0] == doctest::Approx(100.0f * factor));
        CHECK(radii[1] == doctest::Approx(10.0f * factor));
        CHECK(radii[2] == doctest::Approx(10.0f * factor));
        CHECK(radii[3] == doctest::Approx(10.0f * factor));
    }

    TEST_CASE("corner radii: a pill keeps half its height on every corner") {
        float radii[4] = {9999.0f, 9999.0f, 9999.0f, 9999.0f};
        scaleCornerRadii(radii, 300.0f, 50.0f);
        for (float r: radii) CHECK(r == doctest::Approx(25.0f));
    }

    TEST_CASE("corner radii: negative radii count as zero, an empty box has no radii") {
        float radii[4] = {-5.0f, 10.0f, 10.0f, 10.0f};
        scaleCornerRadii(radii, 100.0f, 100.0f);
        CHECK(radii[0] == 0.0f);
        CHECK(radii[1] == 10.0f);

        float empty[4] = {10.0f, 10.0f, 10.0f, 10.0f};
        scaleCornerRadii(empty, 0.0f, 40.0f);
        for (float r: empty) CHECK(r == 0.0f);
    }

    TEST_CASE("corner radii: containment follows the corner whose arc covers the point") {
        const float radii[4] = {40.0f, 0.0f, 0.0f, 0.0f};
        CHECK_FALSE(cornerRadiiContain(radii, 300.0f, 50.0f, 1.0f, 20.0f));
        CHECK(cornerRadiiContain(radii, 300.0f, 50.0f, 5.0f, 30.0f));
        CHECK(cornerRadiiContain(radii, 300.0f, 50.0f, 150.0f, 1.0f));
    }

    TEST_CASE("corner radii: clip-path inset round scales its radii like border-radius") {
        const std::optional<ClipPathSpec> spec = parseClipPath("inset(0 round 100px 10px 10px 10px)");
        REQUIRE(spec);
        const ResolvedClipPath c = resolveClipPath(*spec, 300.0f, 50.0f);
        CHECK(c.radii[0] == doctest::Approx(100.0f * 50.0f / 110.0f));
        CHECK(c.radii[1] == doctest::Approx(10.0f * 50.0f / 110.0f));
        CHECK_FALSE(clipPathContains(c, 1.0f, 20.0f));
    }
}
