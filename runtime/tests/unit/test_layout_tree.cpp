#include "layout_fixture.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <vector>

namespace creact::test {
    namespace {
        std::vector<PrimitiveNode *> yogaOrder(const PrimitiveNode *parent) {
            std::vector<PrimitiveNode *> out;
            const size_t n = YGNodeGetChildCount(parent->yoga);
            for (size_t i = 0; i < n; ++i) {
                out.push_back(static_cast<PrimitiveNode *>(YGNodeGetContext(YGNodeGetChild(parent->yoga, i))));
            }

            return out;
        }

        double secondsToAppend(int count) {
            LayoutTree t;
            std::vector<PrimitiveNode *> nodes;
            nodes.reserve(size_t(count));
            for (int i = 0; i < count; ++i) nodes.push_back(t.add(nullptr));

            const auto start = std::chrono::steady_clock::now();
            for (PrimitiveNode *n: nodes) t.layout.appendChild(t.root, n);

            return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        }

        double fastestSecondsToAppend(int count) {
            double best = secondsToAppend(count);
            for (int run = 0; run < 2; ++run) best = std::min(best, secondsToAppend(count));

            return best;
        }
    }

    TEST_CASE("layout tree: inserting an attached child before a sibling moves it") {
        LayoutTree t;
        auto *list = t.add(t.root, R"({"width":100})");
        auto *a = t.add(list, R"({"height":10})");
        auto *b = t.add(list, R"({"height":10})");
        auto *c = t.add(list, R"({"height":10})");

        t.layout.insertBefore(list, c, a);
        t.settle();

        const std::vector<PrimitiveNode *> expected{c, a, b};
        CHECK(list->children == expected);
        CHECK(yogaOrder(list) == expected);
        CHECK(c->layout.y == doctest::Approx(0.0f));
        CHECK(a->layout.y == doctest::Approx(10.0f));
        CHECK(b->layout.y == doctest::Approx(20.0f));
    }

    TEST_CASE("layout tree: nodes inserted next to a hoisted fixed node keep tree order") {
        LayoutTree t;
        auto *list = t.add(t.root, R"({"width":100})");
        auto *a = t.add(list, R"({"height":10})");
        auto *b = t.add(list, R"({"height":10})");
        auto *fixed = t.add(b, R"({"position":"fixed","top":0,"height":5,"width":5})");
        t.settle();
        REQUIRE(YGNodeGetParent(fixed->yoga) == t.root->yoga);

        auto *c = t.add(nullptr, R"({"height":10})");
        t.layout.insertBefore(list, c, b);
        auto *d = t.add(t.root, R"({"height":10})");
        auto *e = t.add(nullptr, R"({"height":10})");
        t.layout.insertBefore(t.root, e, d);
        t.settle();

        CHECK(yogaOrder(list) == std::vector<PrimitiveNode *>{a, c, b});
        CHECK(yogaOrder(t.root) == std::vector<PrimitiveNode *>{list, e, fixed, d});
        CHECK(c->layout.y == doctest::Approx(10.0f));
        CHECK(b->layout.y == doctest::Approx(20.0f));
        CHECK(e->layout.y == doctest::Approx(30.0f));
        CHECK(d->layout.y == doctest::Approx(40.0f));
    }

    TEST_CASE("layout tree: appending an attached child moves it to the end") {
        LayoutTree t;
        auto *list = t.add(t.root, R"({"width":100})");
        auto *a = t.add(list, R"({"height":10})");
        auto *b = t.add(list, R"({"height":10})");

        t.layout.appendChild(list, a);
        t.settle();

        const std::vector<PrimitiveNode *> expected{b, a};
        CHECK(list->children == expected);
        CHECK(yogaOrder(list) == expected);
        CHECK(a->layout.y == doctest::Approx(10.0f));
    }

    TEST_CASE("layout tree: moving a child to another parent detaches it from the first") {
        LayoutTree t;
        auto *left = t.add(t.root, R"({"width":100})");
        auto *right = t.add(t.root, R"({"width":100})");
        auto *a = t.add(left, R"({"height":10})");

        t.layout.appendChild(right, a);
        t.settle();

        CHECK(left->children.empty());
        CHECK(YGNodeGetChildCount(left->yoga) == 0);
        CHECK(right->children == std::vector<PrimitiveNode *>{a});
        CHECK(a->parent == right);
    }

    TEST_CASE("layout tree: a text node refuses a child instead of tripping the yoga measure assert") {
        LayoutTree t;
        auto *outer = t.add(t.root, R"({"text":"Hi "})", PrimitiveType::Text);
        auto *inner = t.add(nullptr, R"({"text":"42"})", PrimitiveType::Text);

        t.layout.appendChild(outer, inner);
        auto *other = t.add(nullptr, R"({"text":"x"})", PrimitiveType::Text);
        t.layout.insertBefore(outer, other, inner);
        t.settle();

        CHECK(YGNodeGetChildCount(outer->yoga) == 0);
        CHECK(outer->layout.w > 0.0f);
    }

    TEST_CASE("layout tree: an inherited font size change re-measures the text below it") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"fontSize":10,"display":"flex","alignItems":"flex-start"})");
        auto *label = t.add(box, R"({"text":"Hello"})", PrimitiveType::Text);
        t.settle();
        const float before = label->layout.w;
        REQUIRE(before > 0.0f);

        t.props(box, R"({"fontSize":40})");
        t.settle();

        CHECK(label->paint.fontSize == doctest::Approx(40.0f));
        CHECK(label->layout.w > before * 2.0f);
    }

    TEST_CASE("layout tree: a parent font size change re-measures text sized relative to it") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"fontSize":10,"display":"flex","alignItems":"flex-start"})");
        auto *label = t.add(box, R"({"text":"Hello","fontSize":"200%"})", PrimitiveType::Text);
        t.settle();
        const float before = label->layout.w;
        REQUIRE(label->paint.fontSize == doctest::Approx(20.0f));
        REQUIRE(before > 0.0f);

        t.props(box, R"({"fontSize":40})");
        t.settle();

        CHECK(label->paint.fontSize == doctest::Approx(80.0f));
        CHECK(label->layout.w > before * 2.0f);
    }

    TEST_CASE("layout tree: appending children costs time linear in their number") {
        const double small = fastestSecondsToAppend(2000);
        const double large = fastestSecondsToAppend(16000);

        CHECK(large < std::max(small, 2e-3) * 24.0);
    }
}
