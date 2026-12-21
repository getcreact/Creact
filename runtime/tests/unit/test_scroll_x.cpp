#include "router_harness.h"
#include "scroller_builders.h"
#include "text_draw_fixtures.h"

#include "input/hit_test.h"
#include "input/node_coordinates.h"
#include "render/backend/draw/draw_list.h"

#include <vector>

namespace creact::test {
    namespace {
        constexpr const char *kRowOnlyX =
            R"({"width":200,"height":100,"display":"flex","flexDirection":"row","overflow":"scroll","overflowX":"auto","overflowY":"hidden"})";

        struct SidewaysRow {
            PrimitiveNode *row = nullptr;
            std::vector<PrimitiveNode *> columns;
        };

        SidewaysRow addSidewaysRow(LayoutTree &tree, PrimitiveNode *parent) {
            SidewaysRow r;
            r.row = tree.add(parent, kRowOnlyX);
            r.columns = addChildren(tree, r.row, kColumn, 3);
            tree.settle();

            return r;
        }
    }

    TEST_CASE("horizontal scroll: hit testing and local coordinates follow the x offset") {
        RouterTree tree;
        const SidewaysRow s = addSidewaysRow(tree, tree.root);
        s.row->layout.scrollX = 130.0f;

        const HitResult hit = hitTestWithLocalPoint(tree.root, 30.0f, 10.0f);
        REQUIRE(hit.node == s.columns[1]);
        CHECK(hit.localX == doctest::Approx(10.0f));

        const Point2D local = localPoint(s.columns[1], Point2D{30.0f, 10.0f});
        CHECK(local.x == doctest::Approx(10.0f));
        CHECK(local.y == doctest::Approx(10.0f));

        const Point2D scroll = ancestorScroll(s.columns[2]);
        CHECK(scroll.x == doctest::Approx(130.0f));
        CHECK(scroll.y == 0.0f);
    }

    TEST_CASE("horizontal scroll: a column scrolled out to the left is clipped away from hit testing") {
        RouterTree tree;
        PrimitiveNode *wrap = tree.add(tree.root, R"({"display":"flex","flexDirection":"row","paddingLeft":100})");
        const SidewaysRow s = addSidewaysRow(tree, wrap);
        s.row->layout.scrollX = 160.0f;

        CHECK(hitTest(tree.root, 50.0f, 10.0f) == wrap);
        CHECK(hitTest(tree.root, 105.0f, 10.0f) == s.columns[1]);
    }

    TEST_CASE("horizontal scroll: the text input area follows an ancestor's x offset") {
        RouterHarness h;
        PrimitiveNode *row = h.tree.add(h.tree.root, kRowOnlyX);
        h.tree.add(row, kColumn);
        PrimitiveNode *field = h.tree.add(row, R"({"width":150,"height":30,"flexShrink":0})", PrimitiveType::TextInput);
        h.tree.settle();
        row->layout.scrollX = 120.0f;

        std::vector<TextInputArea> seen;
        h.router->setTextInputSink([&seen](const TextInputArea &a) { seen.push_back(a); });
        h.router->setFocus(field);

        REQUIRE_FALSE(seen.empty());
        CHECK(seen.back().x == doctest::Approx(field->layout.x - 120.0f));
    }

    TEST_CASE("horizontal scroll: children of a sideways scrolled container paint shifted left and cull offscreen") {
        LayoutTree t;
        PrimitiveNode *row = t.add(t.root, kRowOnlyX);
        const std::vector<PrimitiveNode *> columns = addChildren(
            t, row, R"({"width":150,"height":50,"flexShrink":0,"backgroundColor":"#ff0000"})", 3);
        t.settle();
        row->layout.scrollX = 160.0f;

        DrawList list;
        list.build(t.root, nullResolver, nullptr, 1.0f);

        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[0].x == doctest::Approx(columns[1]->layout.x - 160.0f));
        CHECK(list.boxes()[1].x == doctest::Approx(columns[2]->layout.x - 160.0f));
    }
}
