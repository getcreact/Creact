#include "render/node_transform.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        PrimitiveNode boxAt(float x, float y, float w, float h) {
            PrimitiveNode n;
            n.layout.x = x;
            n.layout.y = y;
            n.layout.w = w;
            n.layout.h = h;

            return n;
        }

        void setRadii(PrimitiveNode &n, float tl, float tr, float br, float bl) {
            n.paint.borderRadiusTL = tl;
            n.paint.borderRadiusTR = tr;
            n.paint.borderRadiusBR = br;
            n.paint.borderRadiusBL = bl;
        }

        void setOverflow(PrimitiveNode &n, OverflowMode combined, OverflowMode x, OverflowMode y) {
            n.overflow = combined;
            n.overflowX = x;
            n.overflowY = y;
        }
    }

    TEST_CASE("node box shapes: a side border width wins over the shorthand, the shorthand fills unset sides") {
        PrimitiveNode n;
        n.paint.borderWidth = 3.0f;
        n.paint.borderLeftW = 7.0f;
        const BorderInsets b = borderInsets(n.paint);
        CHECK(b.top == 3.0f);
        CHECK(b.right == 3.0f);
        CHECK(b.bottom == 3.0f);
        CHECK(b.left == 7.0f);
    }

    TEST_CASE("node box shapes: a negative border shorthand gives 0") {
        PrimitiveNode n;
        n.paint.borderWidth = -2.0f;
        CHECK(borderInsets(n.paint).top == 0.0f);
    }

    TEST_CASE("node box shapes: border-style none or hidden makes that side 0 wide") {
        PrimitiveNode n;
        n.paint.borderWidth = 1.0f;
        n.paint.fx.borderStyle[2] = BorderStyle::None;
        n.paint.fx.borderStyle[3] = BorderStyle::Hidden;
        const BorderInsets b = borderInsets(n.paint);
        CHECK(b.top == 1.0f);
        CHECK(b.right == 1.0f);
        CHECK(b.bottom == 0.0f);
        CHECK(b.left == 0.0f);
    }

    TEST_CASE("node box shapes: border box radii that overlap on a side all shrink by the same factor") {
        PrimitiveNode n = boxAt(0.0f, 0.0f, 100.0f, 40.0f);
        setRadii(n, 50.0f, 10.0f, -5.0f, 0.0f);
        const RoundedRect r = borderBoxShape(n, 5.0f, 6.0f);
        CHECK(r.x == 5.0f);
        CHECK(r.y == 6.0f);
        CHECK(r.w == 100.0f);
        CHECK(r.h == 40.0f);
        CHECK(r.radii[0] == doctest::Approx(40.0f));
        CHECK(r.radii[1] == doctest::Approx(8.0f));
        CHECK(r.radii[2] == 0.0f);
        CHECK(r.radii[3] == 0.0f);
    }

    TEST_CASE("node box shapes: border box radii that fit along every side keep their size past half the shorter side") {
        PrimitiveNode n = boxAt(0.0f, 0.0f, 300.0f, 50.0f);
        setRadii(n, 40.0f, 40.0f, 0.0f, 0.0f);
        const RoundedRect r = borderBoxShape(n, 0.0f, 0.0f);
        CHECK(r.radii[0] == 40.0f);
        CHECK(r.radii[1] == 40.0f);
    }

    TEST_CASE("node box shapes: the padding box shrinks by the borders and each radius by its larger adjacent border") {
        PrimitiveNode n = boxAt(0.0f, 0.0f, 100.0f, 80.0f);
        n.paint.borderTopW = 2.0f;
        n.paint.borderRightW = 4.0f;
        n.paint.borderBottomW = 6.0f;
        n.paint.borderLeftW = 8.0f;
        setRadii(n, 20.0f, 20.0f, 20.0f, 5.0f);
        const RoundedRect r = paddingBoxShape(n, 10.0f, 10.0f);
        CHECK(r.x == 18.0f);
        CHECK(r.y == 12.0f);
        CHECK(r.w == 88.0f);
        CHECK(r.h == 72.0f);
        CHECK(r.radii[0] == 12.0f);
        CHECK(r.radii[1] == 16.0f);
        CHECK(r.radii[2] == 14.0f);
        CHECK(r.radii[3] == 0.0f);
    }

    TEST_CASE("node box shapes: borders wider than the box give a zero size padding box") {
        PrimitiveNode n = boxAt(0.0f, 0.0f, 10.0f, 10.0f);
        n.paint.borderWidth = 8.0f;
        const RoundedRect r = paddingBoxShape(n, 0.0f, 0.0f);
        CHECK(r.w == 0.0f);
        CHECK(r.h == 0.0f);
        CHECK_FALSE(r.rounded());
    }

    TEST_CASE("node box shapes: hidden and visible overflow both give the padding box as the clip shape") {
        PrimitiveNode n = boxAt(0.0f, 0.0f, 100.0f, 50.0f);
        n.paint.borderWidth = 2.0f;
        setRadii(n, 10.0f, 10.0f, 10.0f, 10.0f);
        setOverflow(n, OverflowMode::Hidden, OverflowMode::Hidden, OverflowMode::Hidden);
        const RoundedRect r = overflowClipShape(n, 0.0f, 0.0f);
        CHECK(r.x == 2.0f);
        CHECK(r.w == 96.0f);
        CHECK(r.radii[0] == 8.0f);

        setOverflow(n, OverflowMode::Visible, OverflowMode::Visible, OverflowMode::Visible);
        CHECK(overflowClipShape(n, 0.0f, 0.0f).w == 96.0f);
    }

    TEST_CASE("node box shapes: overflow clip on both axes keeps the rounded padding box") {
        PrimitiveNode n = boxAt(0.0f, 0.0f, 100.0f, 50.0f);
        setRadii(n, 10.0f, 10.0f, 10.0f, 10.0f);
        setOverflow(n, OverflowMode::Clip, OverflowMode::Clip, OverflowMode::Clip);
        const RoundedRect r = overflowClipShape(n, 0.0f, 0.0f);
        CHECK(r.w == 100.0f);
        CHECK(r.h == 50.0f);
        CHECK(r.radii[2] == 10.0f);
    }

    TEST_CASE("node box shapes: overflow clip on one axis leaves the other unbounded with square corners") {
        PrimitiveNode n = boxAt(0.0f, 0.0f, 100.0f, 50.0f);
        setRadii(n, 10.0f, 10.0f, 10.0f, 10.0f);

        setOverflow(n, OverflowMode::Clip, OverflowMode::Clip, OverflowMode::Visible);
        const RoundedRect clipX = overflowClipShape(n, 0.0f, 0.0f);
        CHECK(clipX.x == 0.0f);
        CHECK(clipX.w == 100.0f);
        CHECK(clipX.y < -1000.0f);
        CHECK(clipX.y + clipX.h > 1000.0f);
        CHECK_FALSE(clipX.rounded());

        setOverflow(n, OverflowMode::Clip, OverflowMode::Visible, OverflowMode::Clip);
        const RoundedRect clipY = overflowClipShape(n, 0.0f, 0.0f);
        CHECK(clipY.y == 0.0f);
        CHECK(clipY.h == 50.0f);
        CHECK(clipY.x < -1000.0f);
        CHECK(clipY.x + clipY.w > 1000.0f);
        CHECK_FALSE(clipY.rounded());
    }
}
