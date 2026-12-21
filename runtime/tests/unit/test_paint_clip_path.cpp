#include "paint_draw_fixture.h"

#include "input/hit_test.h"
#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_types.h"
#include "render/primitive_node.h"
#include "render/style/clip_path.h"
#include "render/style/clip_path_geometry.h"

#include <doctest/doctest.h>

#include <optional>

namespace creact::test {
    TEST_CASE("paint clip path: inset resolves against the box with rounded corners") {
        const std::optional<ClipPathSpec> spec = parseClipPath("inset(10px 20% 10px 20px round 5px)");
        REQUIRE(spec);
        const ResolvedClipPath c = resolveClipPath(*spec, 100.0f, 50.0f);
        CHECK(c.x == doctest::Approx(20.0f));
        CHECK(c.w == doctest::Approx(60.0f));
        CHECK(clipPathContains(c, 50.0f, 25.0f));
        CHECK_FALSE(clipPathContains(c, 10.0f, 25.0f));
        CHECK_FALSE(clipPathContains(c, 20.5f, 10.5f));
    }

    TEST_CASE("paint clip path: circle and ellipse resolve their radii against the box") {
        const std::optional<ClipPathSpec> circle = parseClipPath("circle(50% at 50% 50%)");
        REQUIRE(circle);
        const ResolvedClipPath round = resolveClipPath(*circle, 100.0f, 100.0f);
        CHECK(round.rx == doctest::Approx(50.0f));
        CHECK_FALSE(clipPathContains(round, 5.0f, 5.0f));

        const std::optional<ClipPathSpec> ellipse = parseClipPath("ellipse(closest-side farthest-side at left center)");
        REQUIRE(ellipse);
        const ResolvedClipPath oval = resolveClipPath(*ellipse, 100.0f, 50.0f);
        CHECK(oval.rx == doctest::Approx(0.0f));
        CHECK(oval.ry == doctest::Approx(25.0f));
    }

    TEST_CASE("paint clip path: a polygon keeps its fill rule and path() is not supported") {
        const std::optional<ClipPathSpec> spec = parseClipPath("polygon(evenodd, 0% 0%, 100% 0%, 0% 100%)");
        REQUIRE(spec);
        const ResolvedClipPath c = resolveClipPath(*spec, 100.0f, 100.0f);
        CHECK(c.evenOdd);
        CHECK(clipPathContains(c, 10.0f, 10.0f));
        CHECK_FALSE(clipPathContains(c, 90.0f, 90.0f));
        CHECK_FALSE(parseClipPath("path('M0 0')"));
    }

    TEST_CASE("paint clip path: masks the layer composite and clips hit testing") {
        PaintDrawFixture f;
        PrimitiveNode *n = f.box(R"J({"position":"absolute","left":0,"top":0,"width":100,"height":100,)J"
                                 R"J("backgroundColor":"#ff0000","clipPath":"polygon(0% 0%, 100% 0%, 0% 100%)"})J");
        f.settle();
        const DrawList list = f.draw();
        REQUIRE(list.effects().size() == 1);
        const EffectMask &m = list.effects()[0].mask;
        CHECK(m.kind == MaskKind::PolygonNonZero);
        CHECK(m.pointCount == 3);
        CHECK(m.points[1][0] == doctest::Approx(100.0f));
        CHECK(hitTest(f.root, 10.0f, 10.0f) == n);
        CHECK(hitTest(f.root, 90.0f, 90.0f) != n);
    }
}
