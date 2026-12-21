#include <doctest/doctest.h>

#include "layout_fixture.h"

#include <algorithm>
#include <vector>

namespace creact::test {
    namespace {
        constexpr const char *kRow = R"({"height":50,"flexShrink":0})";

        struct ScrolledList {
            LayoutTree tree;
            PrimitiveNode *scroller = nullptr;
            std::vector<PrimitiveNode *> rows;

            explicit ScrolledList(int rowCount) {
                scroller = tree.add(tree.root, R"({"width":200,"height":100,"overflow":"scroll"})");
                for (int i = 0; i < rowCount; ++i) rows.push_back(tree.add(scroller, kRow));
                tree.settle();
                if (rowCount > 0) scrollTo(120.0f);
            }

            void scrollTo(float y) {
                scroller->layout.scrollY = y;
                tree.settle();
            }

            std::vector<PrimitiveNode *> addGroup(const char *json, int rowCount) {
                auto *group = tree.add(scroller, json);
                std::vector<PrimitiveNode *> inner;
                for (int i = 0; i < rowCount; ++i) inner.push_back(tree.add(group, kRow));
                tree.settle();
                scrollTo(120.0f);

                return inner;
            }

            void destroy(PrimitiveNode *n) {
                const auto released = tree.release(n);
                tree.layout.detach(n);
            }

            void remove(PrimitiveNode *n) {
                tree.layout.removeChild(n->parent, n);
                destroy(n);
            }
        };
    }

    TEST_CASE("scroll anchor: the first row below the scroll top keeps its place when a row above grows") {
        ScrolledList list(10);
        CHECK(list.scroller->scroll.motion().anchor == list.rows[2]);

        list.tree.props(list.rows[0], R"({"height":80})");
        list.tree.settle();

        CHECK(list.scroller->layout.scrollY == doctest::Approx(150.0f));
    }

    TEST_CASE("scroll anchor: removing the anchor row forgets it, the next layout picks a new one") {
        ScrolledList list(10);
        list.remove(list.rows[2]);

        CHECK(list.scroller->scroll.motion().anchor == nullptr);

        list.tree.add(list.scroller, kRow);
        list.tree.settle();
        CHECK(list.scroller->layout.scrollY == doctest::Approx(120.0f));
        CHECK(list.scroller->scroll.motion().anchor == list.rows[3]);

        list.tree.props(list.rows[0], R"({"height":80})");
        list.tree.settle();
        CHECK(list.scroller->layout.scrollY == doctest::Approx(150.0f));
    }

    TEST_CASE("scroll anchor: destroying a node that holds the anchor forgets it") {
        ScrolledList list(0);
        const auto inner = list.addGroup(R"({"height":300,"flexShrink":0})", 6);
        REQUIRE(list.scroller->scroll.motion().anchor == inner[2]);

        auto &siblings = inner[2]->parent->children;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), inner[2]), siblings.end());
        list.destroy(inner[2]);

        CHECK(list.scroller->scroll.motion().anchor == nullptr);
    }

    TEST_CASE("scroll anchor: a partly visible tall child is descended into") {
        ScrolledList list(0);
        const auto inner = list.addGroup(R"({"height":300,"flexShrink":0})", 6);
        CHECK(list.scroller->scroll.motion().anchor == inner[2]);

        list.tree.props(inner[0]->parent, R"({"height":340})");
        list.tree.props(inner[0], R"({"height":90})");
        list.tree.settle();

        CHECK(list.scroller->layout.scrollY == doctest::Approx(160.0f));
    }

    TEST_CASE("scroll anchor: a nested scroll container is an anchor as a whole") {
        ScrolledList list(0);
        const auto inner = list.addGroup(R"({"height":300,"flexShrink":0,"overflow":"scroll"})", 12);

        CHECK(list.scroller->scroll.motion().anchor == inner[0]->parent);
    }

    TEST_CASE("scroll anchor: no adjustment while the scroller is held or animating") {
        ScrolledList held(10);
        held.scroller->scroll.editMotion().held = true;
        held.tree.props(held.rows[0], R"({"height":80})");
        held.tree.settle();
        CHECK(held.scroller->layout.scrollY == doctest::Approx(120.0f));

        ScrolledList animating(10);
        animating.scroller->scroll.editMotion().animY.active = true;
        animating.tree.props(animating.rows[0], R"({"height":80})");
        animating.tree.settle();
        CHECK(animating.scroller->layout.scrollY == doctest::Approx(120.0f));
    }

    TEST_CASE("scroll anchor: a hidden or out-of-flow anchor is not followed") {
        for (const char *change: {R"({"display":"none"})", R"({"position":"absolute"})"}) {
            ScrolledList list(10);
            REQUIRE(list.scroller->scroll.motion().anchor == list.rows[2]);

            list.tree.props(list.rows[2], change);
            list.tree.settle();

            CHECK(list.scroller->layout.scrollY == doctest::Approx(120.0f));
            CHECK(list.scroller->scroll.motion().anchor != list.rows[2]);
        }
    }

    TEST_CASE("scroll anchor: an anchor inside a group that becomes display none is not followed") {
        ScrolledList list(0);
        const auto inner = list.addGroup(R"({"height":300,"flexShrink":0})", 6);
        list.tree.add(list.scroller, R"({"height":300,"flexShrink":0})");
        list.tree.settle();
        REQUIRE(list.scroller->scroll.motion().anchor == inner[2]);

        list.tree.props(inner[0]->parent, R"({"display":"none"})");
        list.tree.settle();

        CHECK(list.scroller->layout.scrollY == doctest::Approx(120.0f));
    }

    TEST_CASE("scroll anchor: rows inside a display: contents group are picked and followed") {
        ScrolledList list(0);
        const std::vector<PrimitiveNode *> inner = list.addGroup(R"({"display":"contents"})", 10);
        CHECK(list.scroller->scroll.motion().anchor == inner[2]);

        list.tree.props(inner[0], R"({"height":80})");
        list.tree.settle();

        CHECK(list.scroller->layout.scrollY == doctest::Approx(150.0f));
    }

    TEST_CASE("scroll anchor: content growing above the visible rows keeps them in place") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        std::vector<PrimitiveNode *> rows;
        for (int i = 0; i < 10; ++i) rows.push_back(t.add(s, R"({"height":50,"flexShrink":0})"));
        t.settle();

        s->layout.scrollY = 200.0f;
        t.layout.tickScrollMomentum(1.0f / 60.0f);
        t.props(rows[1], R"({"height":80})");
        t.settle();
        CHECK(s->layout.scrollY == doctest::Approx(230.0f));
        CHECK(rows[4]->layout.y - s->layout.y - s->layout.scrollY == doctest::Approx(0.0f));

        t.props(rows[9], R"({"height":90})");
        t.settle();
        CHECK(s->layout.scrollY == doctest::Approx(230.0f));

        s->layout.scrollY = 0.0f;
        t.layout.tickScrollMomentum(1.0f / 60.0f);
        t.props(rows[0], R"({"height":70})");
        t.settle();
        CHECK(s->layout.scrollY == 0.0f);
    }
}
