#include "layout/yoga/layout_warn.h"
#include "layout_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        PrimitiveNode *addContainer(LayoutTree &f) {
            return f.add(f.root, R"({"width":300})");
        }
    }

    TEST_CASE("layout display: none takes no space until it is cleared") {
        LayoutTree f;
        PrimitiveNode *box = addContainer(f);
        auto *a = f.add(box, R"({"height":20,"display":"none"})");
        auto *b = f.add(box, R"({"height":20})");
        f.settle();
        CHECK(a->layout.w == doctest::Approx(0));
        CHECK(a->layout.h == doctest::Approx(0));
        CHECK(b->layout.y == doctest::Approx(0));

        f.props(a, R"({"display":null})");
        f.settle();
        CHECK(a->layout.h == doctest::Approx(20));
        CHECK(b->layout.y == doctest::Approx(20));
    }

    TEST_CASE("layout display: contents lifts the children into the parent's flex row") {
        LayoutTree f;
        PrimitiveNode *box = addContainer(f);
        f.props(box, R"({"display":"flex"})");
        auto *wrapper = f.add(box, R"({"display":"contents"})");
        auto *a = f.add(wrapper, R"({"width":50,"height":10})");
        auto *b = f.add(wrapper, R"({"width":60,"height":10})");
        f.settle();

        CHECK(a->layout.x == doctest::Approx(0));
        CHECK(b->layout.x == doctest::Approx(50));
        CHECK(b->layout.y == doctest::Approx(0));
    }

    TEST_CASE("layout display: an inline-block among blocks keeps its shrink-to-fit width") {
        LayoutTree f;
        PrimitiveNode *box = addContainer(f);
        auto *a = f.add(box, R"({"display":"inline-block"})");
        f.add(a, R"({"width":40,"height":10})");
        auto *b = f.add(box, R"({"height":10})");
        f.settle();

        CHECK(a->layout.w == doctest::Approx(40));
        CHECK(b->layout.w == doctest::Approx(300));
        CHECK(b->layout.y == doctest::Approx(10));
    }

    TEST_CASE("layout display: an inline-flex among blocks shrinks to fit and lays its children out in a row") {
        LayoutTree f;
        PrimitiveNode *box = addContainer(f);
        auto *a = f.add(box, R"({"display":"inline-flex"})");
        auto *first = f.add(a, R"({"width":40,"height":10})");
        auto *second = f.add(a, R"({"width":30,"height":10})");
        auto *b = f.add(box, R"({"height":10})");
        f.settle();

        CHECK(a->layout.w == doctest::Approx(70));
        CHECK(first->layout.x == doctest::Approx(0));
        CHECK(second->layout.x == doctest::Approx(40));
        CHECK(second->layout.y == doctest::Approx(first->layout.y));
        CHECK(b->layout.w == doctest::Approx(300));
        CHECK(b->layout.y == doctest::Approx(10));
    }

    TEST_CASE("layout display: inline-level siblings flow in wrapping rows until a block joins them") {
        LayoutTree f;
        PrimitiveNode *box = addContainer(f);
        auto *a = f.add(box, R"({"display":"inline-block","width":200,"height":10})");
        auto *b = f.add(box, R"({"display":"inline-block","width":80,"height":10})");
        auto *c = f.add(box, R"({"display":"inline-block","width":80,"height":10})");
        f.settle();
        CHECK(a->layout.y == doctest::Approx(0));
        CHECK(b->layout.x == doctest::Approx(200));
        CHECK(b->layout.y == doctest::Approx(0));
        CHECK(c->layout.x == doctest::Approx(0));
        CHECK(c->layout.y == doctest::Approx(10));

        auto *d = f.add(box, R"({"height":10})");
        f.settle();
        CHECK(b->layout.y == doctest::Approx(10));
        CHECK(b->layout.x == doctest::Approx(0));
        CHECK(d->layout.w == doctest::Approx(300));
    }

    TEST_CASE("layout display: grid is a single-column stack aligned by justify-items, with a warning") {
        resetLayoutWarnings();
        LayoutTree f;
        PrimitiveNode *box = addContainer(f);
        f.props(box, R"({"display":"grid","justifyItems":"center","rowGap":5})");
        auto *a = f.add(box, R"({"width":100,"height":10})");
        auto *b = f.add(box, R"({"width":50,"height":10,"justifySelf":"end"})");
        f.settle();

        CHECK(a->layout.x == doctest::Approx(100));
        CHECK(b->layout.y == doctest::Approx(15));
        CHECK(b->layout.x == doctest::Approx(250));
        CHECK(layoutWarningCount() == 1);
        resetLayoutWarnings();
    }
}
