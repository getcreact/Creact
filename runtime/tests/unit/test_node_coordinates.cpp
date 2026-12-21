#include "router_harness.h"

#include "input/node_coordinates.h"

#include <vector>

namespace creact::test {
    TEST_CASE("node coordinates: the scroll offset counts only on a scroll container") {
        RouterTree tree;
        PrimitiveNode *scroller = tree.add(tree.root, R"({"width":100,"height":50,"overflow":"scroll"})");
        PrimitiveNode *plain = tree.add(tree.root, R"({"width":100,"height":50})");
        tree.settle();
        scroller->layout.scrollY = 12.0f;
        plain->layout.scrollY = 12.0f;

        CHECK(scrollOffsetOf(scroller).y == doctest::Approx(12.0f));
        CHECK(scrollOffsetOf(plain).y == 0.0f);
        CHECK(scrollOffsetOf(nullptr).y == 0.0f);
    }

    TEST_CASE("node coordinates: a point mapped to the screen and back is unchanged on a rotated, scrolled node") {
        RouterTree tree;
        PrimitiveNode *scroller = tree.add(tree.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        tree.add(scroller, R"({"width":200,"height":150,"flexShrink":0})");
        PrimitiveNode *box = tree.add(scroller,
                                      R"J({"width":60,"height":30,"flexShrink":0,"transform":"rotate(30deg)"})J");
        tree.settle();
        scroller->layout.scrollY = 90.0f;

        const Point2D screen = localToScreen(box, Point2D{12.0f, 7.0f});
        const Point2D local = localPoint(box, screen);

        CHECK(local.x == doctest::Approx(12.0f).epsilon(1e-4));
        CHECK(local.y == doctest::Approx(7.0f).epsilon(1e-4));
    }

    TEST_CASE("node coordinates: a fixed node maps screen points into its transformed containing block") {
        RouterTree tree;
        PrimitiveNode *frame = tree.add(tree.root,
                                        R"J({"width":100,"height":100,"transform":"translate(10px, 20px)"})J");
        PrimitiveNode *fixed = tree.add(frame, R"({"position":"fixed","top":0,"left":0,"width":20,"height":20})");
        tree.settle();

        const Point2D inFrame = fixedLayoutPoint(fixed, Point2D{15.0f, 25.0f});

        CHECK(inFrame.x == doctest::Approx(5.0f));
        CHECK(inFrame.y == doctest::Approx(5.0f));
    }

    TEST_CASE("node coordinates: mapping a whole path matches mapping each node of it on its own") {
        RouterTree tree;
        PrimitiveNode *scroller = tree.add(
            tree.root, R"J({"width":200,"height":100,"overflow":"scroll","transform":"rotate(10deg)"})J");
        PrimitiveNode *section = tree.add(scroller, R"({"width":200,"height":300,"flexShrink":0})");
        PrimitiveNode *header = tree.add(section, R"({"position":"sticky","top":0,"height":20})");
        PrimitiveNode *scaled = tree.add(header, R"J({"width":40,"height":20,"transform":"scale(2, 1)"})J");
        PrimitiveNode *fixed = tree.add(scaled, R"({"position":"fixed","top":5,"left":5,"width":20,"height":20})");
        PrimitiveNode *dialog = tree.add(fixed, R"J({"width":30,"height":30,"transform":"translate(4px, 6px)"})J");
        PrimitiveNode *leaf = tree.add(dialog, R"({"width":10,"height":10})");
        tree.settle();
        scroller->layout.scrollY = 60.0f;
        dialog->topLayer = 1;

        const std::vector<PrimitiveNode *> path{leaf, dialog, fixed, scaled, header, section, scroller, tree.root};
        const std::vector<Point2D> points = localPointsAlong(path, Point2D{37.0f, 23.0f});

        REQUIRE(points.size() == path.size());
        for (size_t i = 0; i < path.size(); ++i) {
            const Point2D local = localPoint(path[i], Point2D{37.0f, 23.0f});
            CHECK(points[i].x == doctest::Approx(local.x).epsilon(1e-4));
            CHECK(points[i].y == doctest::Approx(local.y).epsilon(1e-4));
        }
    }
}
