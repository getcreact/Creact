#include "input/hit_test.h"
#include "input/node_coordinates.h"
#include "router_harness.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        struct ScaledBox {
            RouterTree tree;
            PrimitiveNode *box = nullptr;

            ScaledBox() {
                box = tree.add(tree.root);
                tree.props(box, R"J({"width":100,"height":100,"transform":"scale(2, 2)"})J");
                tree.settle();
            }
        };
    }

    TEST_CASE("hit test: the local point is in the hit node's untransformed box") {
        const ScaledBox scaled;
        REQUIRE(scaled.box->paint.transform.a == doctest::Approx(2.0f));

        const HitResult hit = hitTestWithLocalPoint(scaled.tree.root, 140.0f, 50.0f);

        REQUIRE(hit.node == scaled.box);
        CHECK(hit.localX == doctest::Approx(95.0f));
        CHECK(hit.localY == doctest::Approx(50.0f));
    }

    TEST_CASE("hit test: a screen point maps into a scaled node's untransformed box") {
        const ScaledBox scaled;

        const Point2D local = localPoint(scaled.box, Point2D{140.0f, 50.0f});

        CHECK(local.x == doctest::Approx(95.0f));
        CHECK(local.y == doctest::Approx(50.0f));
    }

    TEST_CASE("hit test: the local point accounts for ancestor scroll") {
        RouterTree tree;
        PrimitiveNode *scroller = tree.add(tree.root);
        tree.props(scroller, R"({"width":200,"height":100,"overflow":"scroll"})");
        PrimitiveNode *spacer = tree.add(scroller);
        tree.props(spacer, R"({"width":200,"height":150})");
        PrimitiveNode *item = tree.add(scroller);
        tree.props(item, R"({"width":200,"height":30})");
        tree.settle();
        scroller->layout.scrollY = 80.0f;

        const HitResult hit = hitTestWithLocalPoint(tree.root, 10.0f, 75.0f);
        const Point2D local = localPoint(item, Point2D{10.0f, 75.0f});

        REQUIRE(hit.node == item);
        CHECK(hit.localY == doctest::Approx(5.0f));
        CHECK(local.y == doctest::Approx(5.0f));
    }

    TEST_CASE("hit test: an overflow hidden box's scroll offset moves its children's hit areas") {
        RouterTree tree;
        PrimitiveNode *clip = tree.add(tree.root);
        tree.props(clip, R"({"width":200,"height":100,"overflow":"hidden"})");
        PrimitiveNode *spacer = tree.add(clip);
        tree.props(spacer, R"({"width":200,"height":150,"flexShrink":0})");
        PrimitiveNode *item = tree.add(clip);
        tree.props(item, R"({"width":200,"height":30,"flexShrink":0})");
        tree.settle();
        clip->layout.scrollY = 80.0f;

        const HitResult hit = hitTestWithLocalPoint(tree.root, 10.0f, 75.0f);

        REQUIRE(hit.node == item);
        CHECK(hit.localY == doctest::Approx(5.0f));
    }

    TEST_CASE("hit test: a percentage translation moves the hit area by a share of the node's size") {
        RouterTree tree;
        PrimitiveNode *box = tree.add(tree.root);
        tree.props(box, R"J({"width":100,"height":40,"transform":"translateX(50%)"})J");
        tree.settle();

        CHECK(hitTestWithLocalPoint(tree.root, 20.0f, 20.0f).node != box);

        const HitResult hit = hitTestWithLocalPoint(tree.root, 120.0f, 20.0f);
        REQUIRE(hit.node == box);
        CHECK(hit.localX == doctest::Approx(70.0f));
    }

    TEST_CASE("hit test: overflow-x clip clips hits on the x axis only") {
        RouterTree tree;
        PrimitiveNode *clipper = tree.add(tree.root);
        tree.props(clipper, R"({"width":100,"height":50,"overflowX":"clip","overflowY":"visible"})");
        PrimitiveNode *wide = tree.add(clipper);
        tree.props(wide, R"({"width":300,"height":200,"flexShrink":0})");
        tree.settle();

        CHECK(hitTestWithLocalPoint(tree.root, 50.0f, 150.0f).node == wide);
        CHECK(hitTestWithLocalPoint(tree.root, 150.0f, 20.0f).node != wide);
    }

    TEST_CASE("hit test: children of a display contents box stack by z-index with their grandparent's children") {
        RouterTree tree;
        PrimitiveNode *stage = tree.add(tree.root);
        tree.props(stage, R"({"width":100,"height":100,"position":"relative"})");
        PrimitiveNode *contents = tree.add(stage);
        tree.props(contents, R"({"display":"contents"})");
        PrimitiveNode *raised = tree.add(contents);
        tree.props(raised, R"({"position":"absolute","left":0,"top":0,"width":100,"height":100,"zIndex":1})");
        PrimitiveNode *later = tree.add(stage);
        tree.props(later, R"({"position":"absolute","left":0,"top":0,"width":100,"height":100})");
        tree.settle();

        CHECK(hitTestWithLocalPoint(tree.root, 50.0f, 50.0f).node == raised);

        tree.props(raised, R"({"zIndex":0})");
        tree.settle();
        CHECK(hitTestWithLocalPoint(tree.root, 50.0f, 50.0f).node == later);
    }
}
