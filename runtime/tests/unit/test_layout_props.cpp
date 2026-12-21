#include "layout_fixture.h"
#include "scoped_numeric_locale.h"
#include "skipped_cases.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("layout props: numeric arrays survive a decimal-comma C locale") {
        LayoutTree t;
        ScopedNumericLocale commaDecimals;
        if (!commaDecimals.active()) {
            CREACT_SKIP_CASE(Locale, "no decimal-comma locale installed");
        }

        auto *img = t.add(t.root, R"({"uv":[0.5,0.25,0.75,1]})", PrimitiveType::Image);

        CHECK(img->media().uvX == doctest::Approx(0.5f));
        CHECK(img->media().uvY == doctest::Approx(0.25f));
        CHECK(img->media().uvW == doctest::Approx(0.25f));
    }

    TEST_CASE("layout props: borders take up layout space so children sit inside them") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"width":100,"height":100,"borderWidth":5,"boxSizing":"border-box"})");
        auto *child = t.add(box, R"({"height":10})");
        auto *sided = t.add(
            t.root, R"({"width":100,"height":100,"borderLeftWidth":7,"borderTopWidth":3,"boxSizing":"border-box"})");
        auto *sidedChild = t.add(sided, R"({"height":10})");
        t.settle();

        CHECK(child->layout.x - box->layout.x == doctest::Approx(5.0f));
        CHECK(child->layout.y - box->layout.y == doctest::Approx(5.0f));
        CHECK(child->layout.w == doctest::Approx(90.0f));
        CHECK(sidedChild->layout.x - sided->layout.x == doctest::Approx(7.0f));
        CHECK(sidedChild->layout.y - sided->layout.y == doctest::Approx(3.0f));

        t.props(box, R"({"borderWidth":null})");
        t.settle();
        CHECK(child->layout.x - box->layout.x == doctest::Approx(0.0f));
    }

    TEST_CASE("layout props: inset positions every edge") {
        LayoutTree t;
        auto *frame = t.add(t.root, R"({"width":200,"height":100,"position":"relative"})");
        auto *overlay = t.add(frame, R"({"position":"absolute","inset":10})");
        t.settle();

        CHECK(overlay->layout.x - frame->layout.x == doctest::Approx(10.0f));
        CHECK(overlay->layout.y - frame->layout.y == doctest::Approx(10.0f));
        CHECK(overlay->layout.w == doctest::Approx(180.0f));
        CHECK(overlay->layout.h == doctest::Approx(80.0f));
    }

    TEST_CASE("layout props: aspectRatio auto unsets the ratio") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"width":100,"aspectRatio":2,"alignSelf":"flex-start"})");
        t.settle();
        REQUIRE(box->layout.h == doctest::Approx(50.0f));

        t.props(box, R"({"aspectRatio":"auto"})");
        t.settle();

        CHECK(box->layout.h == doctest::Approx(0.0f));
    }

    TEST_CASE("layout props: clearing a side padding or margin falls back to its shorthand") {
        LayoutTree t;
        auto *box = t.add(t.root,
                          R"({"padding":8,"paddingTop":20,"margin":5,"marginLeft":9,"width":100,"height":100})");
        auto *child = t.add(box, R"({"width":10,"height":10})");
        t.settle(400.0f, 300.0f);
        REQUIRE(child->layout.y - box->layout.y == doctest::Approx(20.0f));
        REQUIRE(box->layout.x == doctest::Approx(9.0f));

        t.props(box, R"({"paddingTop":null,"marginLeft":null})");
        t.settle(400.0f, 300.0f);

        CHECK(child->layout.y - box->layout.y == doctest::Approx(8.0f));
        CHECK(box->layout.x == doctest::Approx(5.0f));
    }

    TEST_CASE("layout props: clearing a side border width falls back to its shorthand") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"borderWidth":4,"borderTopWidth":12,"width":100,"height":100})");
        auto *child = t.add(box, R"({"width":10,"height":10})");
        t.settle(400.0f, 300.0f);
        REQUIRE(child->layout.y - box->layout.y == doctest::Approx(12.0f));

        t.props(box, R"({"borderTopWidth":null})");
        t.settle(400.0f, 300.0f);

        CHECK(child->layout.y - box->layout.y == doctest::Approx(4.0f));
    }
}
