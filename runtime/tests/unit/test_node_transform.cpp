#include "render/affine.h"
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
    }

    TEST_CASE("node transform: a node without a transform gives the identity") {
        const PrimitiveNode n = boxAt(10.0f, 20.0f, 100.0f, 100.0f);
        CHECK(ownLayoutTransform(n) == Affine2D::identity());
    }

    TEST_CASE("node transform: rotation turns about the centre of the box") {
        PrimitiveNode n = boxAt(10.0f, 20.0f, 100.0f, 100.0f);
        n.paint.transform.a = 0.0f;
        n.paint.transform.b = 1.0f;
        n.paint.transform.c = -1.0f;
        n.paint.transform.d = 0.0f;
        const Affine2D m = ownLayoutTransform(n);
        const Point2D topLeft = m.apply(10.0f, 20.0f);
        CHECK(topLeft.x == doctest::Approx(110.0f));
        CHECK(topLeft.y == doctest::Approx(20.0f));
        const Point2D centre = m.apply(60.0f, 70.0f);
        CHECK(centre.x == doctest::Approx(60.0f));
        CHECK(centre.y == doctest::Approx(70.0f));
    }

    TEST_CASE("node transform: a percent translate resolves against the node size") {
        PrimitiveNode n = boxAt(0.0f, 0.0f, 200.0f, 80.0f);
        n.paint.transform.txPerWidth = 0.5f;
        n.paint.transform.tyPerHeight = -0.25f;
        const Affine2D m = ownTransform(n, 0.0f, 0.0f);
        CHECK(m.tx == doctest::Approx(100.0f));
        CHECK(m.ty == doctest::Approx(-20.0f));
    }

    TEST_CASE("node transform: every overflow mode but visible clips the children") {
        PrimitiveNode n;
        CHECK_FALSE(clipsChildren(n));
        for (const OverflowMode mode: {OverflowMode::Hidden, OverflowMode::Scroll, OverflowMode::Clip}) {
            n.overflow = mode;
            CHECK(clipsChildren(n));
        }
    }
}
