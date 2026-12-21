#include <doctest/doctest.h>

#include "render/style/clip_path.h"
#include "render/style/clip_path_geometry.h"

namespace creact::test {
    TEST_CASE("clip path: at without a position is rejected") {
        CHECK_FALSE(parseClipPath("circle(50% at)"));
        CHECK_FALSE(parseClipPath("ellipse(10px 20px at)"));
        CHECK(parseClipPath("circle(50% at left top)"));
    }

    TEST_CASE("clip path: round without radii is rejected") {
        CHECK_FALSE(parseClipPath("inset(10px round)"));
        CHECK_FALSE(parseClipPath("inset(10px round 4px round 2px)"));
        CHECK(parseClipPath("inset(10px round 4px)"));
    }

    TEST_CASE("clip path: a closest-side circle reaches the nearest edge") {
        const creact::ClipPathSpec spec = parseClipPath("circle(closest-side at 20px 50%)").value();
        const creact::ResolvedClipPath clip = creact::resolveClipPath(spec, 100.0f, 100.0f);
        CHECK(clip.rx == doctest::Approx(20.0f));
        CHECK(creact::clipPathContains(clip, 5.0f, 50.0f));
        CHECK_FALSE(creact::clipPathContains(clip, 45.0f, 50.0f));
    }
}
