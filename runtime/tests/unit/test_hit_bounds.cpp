#include "input/hit_bounds.h"
#include "input/hit_test.h"
#include "router_harness.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        constexpr float kGridStep = 6.0f;

        int disagreementsWithFullWalk(PrimitiveNode *root, HitBoundsCache &bounds) {
            int disagreements = 0;
            for (float y = -12.0f; y <= 312.0f; y += kGridStep) {
                for (float x = -12.0f; x <= 412.0f; x += kGridStep) {
                    if (hitTest(root, x, y, &bounds) != hitTest(root, x, y)) ++disagreements;
                }
            }

            return disagreements;
        }

        struct Scene {
            RouterTree tree;
            HitBoundsCache bounds;

            PrimitiveNode *add(PrimitiveNode *parent, const char *props) { return tree.add(parent, props); }

            int disagreements() { return disagreementsWithFullWalk(tree.root, bounds); }
        };
    }

    TEST_CASE("hit bounds: transformed children that leave their parent are still hit") {
        Scene s;
        PrimitiveNode *small = s.add(s.tree.root, R"({"width":40,"height":40})");
        s.add(small, R"J({"width":30,"height":30,"transform":"translate(200px, 120px) scale(2, 2)"})J");
        PrimitiveNode *turned = s.add(s.tree.root, R"J({"width":60,"height":20,"transform":"rotate(60deg)"})J");
        s.add(turned, R"J({"width":10,"height":10,"transform":"translate(150px, 0px)"})J");
        s.tree.settle();

        CHECK(s.disagreements() == 0);
    }

    TEST_CASE("hit bounds: overflow-visible descendants far outside their ancestors are still hit") {
        Scene s;
        PrimitiveNode *outer = s.add(s.tree.root, R"({"width":30,"height":30})");
        PrimitiveNode *inner = s.add(outer, R"({"width":20,"height":20})");
        s.add(inner, R"({"position":"absolute","left":250,"top":180,"width":50,"height":40})");
        s.add(inner, R"({"position":"absolute","left":-10,"top":-8,"width":15,"height":15})");
        s.tree.settle();

        CHECK(s.disagreements() == 0);
    }

    TEST_CASE("hit bounds: scrolling keeps the cached bounds valid, even with sticky headers inside") {
        Scene s;
        PrimitiveNode *scroller = s.add(s.tree.root, R"({"width":200,"height":120,"overflow":"scroll"})");
        for (int i = 0; i < 3; ++i) {
            PrimitiveNode *section = s.add(scroller, R"({"height":160,"flexShrink":0})");
            s.add(section, R"({"position":"sticky","top":0,"height":20})");
            for (int row = 0; row < 4; ++row) s.add(section, R"({"height":30,"flexShrink":0})");
        }
        s.add(s.tree.root, R"({"width":200,"height":60})");
        s.tree.settle();

        for (const float offset: {0.0f, 35.0f, 170.0f, 360.0f}) {
            scroller->layout.scrollY = offset;
            CHECK(s.disagreements() == 0);
        }
    }

    TEST_CASE("hit bounds: fixed descendants of small or transformed ancestors are still hit") {
        Scene s;
        PrimitiveNode *corner = s.add(s.tree.root,
                                      R"({"position":"absolute","left":350,"top":250,"width":10,"height":10})");
        s.add(corner, R"({"position":"fixed","top":10,"left":20,"width":60,"height":30})");
        PrimitiveNode *moved = s.add(s.tree.root, R"J({"width":20,"height":20,"transform":"translate(100px, 50px)"})J");
        s.add(moved, R"({"position":"fixed","top":30,"left":40,"width":30,"height":30})");
        s.tree.settle();

        CHECK(s.disagreements() == 0);
    }

    TEST_CASE("hit bounds: top-layer nodes deep in a culled subtree are still hit") {
        Scene s;
        PrimitiveNode *tiny = s.add(s.tree.root, R"({"width":10,"height":10})");
        PrimitiveNode *dialog = s.add(
            tiny, R"({"position":"absolute","left":120,"top":90,"width":100,"height":80,"__crTopLayer":1})");
        s.add(dialog, R"({"width":40,"height":40})");
        s.add(s.tree.root, R"({"width":300,"height":200})");
        s.tree.settle();

        CHECK(s.disagreements() == 0);

        s.tree.props(dialog, R"({"__crTopLayer":null})");
        s.tree.settle();
        s.bounds.clear();

        CHECK(s.disagreements() == 0);
    }

    TEST_CASE("hit bounds: clip-path and overflow clips cut hits exactly as the full walk does") {
        Scene s;
        PrimitiveNode *round = s.add(s.tree.root, R"J({"width":120,"height":120,"clipPath":"circle(50%)"})J");
        s.add(round, R"({"position":"absolute","left":80,"top":80,"width":100,"height":100})");
        PrimitiveNode *band = s.add(s.tree.root, R"({"width":100,"height":40,"overflowX":"clip"})");
        s.add(band, R"({"position":"absolute","left":60,"top":-30,"width":200,"height":120})");
        s.tree.settle();

        CHECK(s.disagreements() == 0);
    }

    TEST_CASE("hit bounds: a culled hit test skips subtrees whose cached bounds miss the point") {
        Scene s;
        PrimitiveNode *distant = s.add(s.tree.root,
                                       R"({"position":"absolute","left":300,"top":200,"width":40,"height":40})");
        PrimitiveNode *leaf = s.add(distant, R"({"width":20,"height":20})");
        s.tree.settle();
        PrimitiveNode *before = hitTest(s.tree.root, 10.0f, 10.0f, &s.bounds);
        REQUIRE(before != leaf);

        leaf->layout.x = 0.0f;
        leaf->layout.y = 0.0f;

        CHECK(hitTest(s.tree.root, 10.0f, 10.0f) == leaf);
        CHECK(hitTest(s.tree.root, 10.0f, 10.0f, &s.bounds) == before);
        s.bounds.clear();
        CHECK(hitTest(s.tree.root, 10.0f, 10.0f, &s.bounds) == leaf);
    }

    TEST_CASE("hit bounds: an open dialog keeps culling on and its layer list is collected once per cache generation") {
        Scene s;
        PrimitiveNode *dialog = s.add(
            s.tree.root, R"({"position":"absolute","left":50,"top":50,"width":100,"height":100,"__crTopLayer":1})");
        PrimitiveNode *page = s.add(s.tree.root,
                                    R"({"position":"absolute","left":0,"top":0,"width":200,"height":200})");
        PrimitiveNode *holder = s.add(page, R"({"position":"absolute","left":300,"top":250,"width":20,"height":20})");
        PrimitiveNode *distant = s.add(holder, R"({"width":10,"height":10})");
        s.tree.settle();
        REQUIRE(hitTest(s.tree.root, 60.0f, 60.0f, &s.bounds) == dialog);
        REQUIRE(hitTest(s.tree.root, 10.0f, 10.0f, &s.bounds) == page);

        s.tree.props(dialog, R"({"__crTopLayer":null})");
        distant->layout.x = 0.0f;
        distant->layout.y = 0.0f;

        CHECK(hitTest(s.tree.root, 60.0f, 60.0f) == page);
        CHECK(hitTest(s.tree.root, 60.0f, 60.0f, &s.bounds) == dialog);
        CHECK(hitTest(s.tree.root, 10.0f, 10.0f, &s.bounds) == page);
        s.bounds.clear();
        CHECK(hitTest(s.tree.root, 60.0f, 60.0f, &s.bounds) == page);
        CHECK(hitTest(s.tree.root, 5.0f, 5.0f, &s.bounds) == distant);
        CHECK(s.disagreements() == 0);
    }
}
