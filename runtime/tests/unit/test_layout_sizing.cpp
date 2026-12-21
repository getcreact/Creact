#include "layout_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("layout sizing: aspectRatio respects min and max sizes on the derived side") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"width":100,"aspectRatio":2})");
        auto *tall = f.add(f.root, R"({"width":100,"aspectRatio":2,"minHeight":80})");
        auto *capped = f.add(f.root, R"({"width":100,"aspectRatio":0.5,"maxHeight":120})");
        auto *wide = f.add(f.root, R"({"height":50,"aspectRatio":2})");
        f.settle();

        CHECK(box->layout.w == doctest::Approx(100));
        CHECK(box->layout.h == doctest::Approx(50));
        CHECK(tall->layout.h == doctest::Approx(80));
        CHECK(capped->layout.h == doctest::Approx(120));
        CHECK(wide->layout.w == doctest::Approx(100));
        CHECK(wide->layout.h == doctest::Approx(50));
    }

    TEST_CASE("layout sizing: aspectRatio with a definite width keeps the width when maxHeight clamps the height") {
        LayoutTree f;
        auto *square = f.add(f.root, R"({"width":100,"aspectRatio":1,"maxHeight":50})");
        auto *wide = f.add(f.root, R"({"height":50,"aspectRatio":4,"maxWidth":100})");
        f.settle();

        CHECK(square->layout.w == doctest::Approx(100));
        CHECK(square->layout.h == doctest::Approx(50));
        CHECK(wide->layout.w == doctest::Approx(100));
        CHECK(wide->layout.h == doctest::Approx(50));

        f.props(square, R"({"width":60})");
        f.settle();
        CHECK(square->layout.h == doctest::Approx(50));

        f.props(square, R"({"maxHeight":null})");
        f.settle();
        CHECK(square->layout.h == doctest::Approx(60));
    }

    TEST_CASE("layout sizing: a percentage height resolves against a parent with a height") {
        LayoutTree f;
        auto *parent = f.add(f.root, R"({"width":100,"height":200})");
        auto *child = f.add(parent, R"({"height":"50%"})");
        f.add(child, R"({"height":40})");
        f.settle();

        CHECK(child->layout.h == doctest::Approx(100));
        CHECK(parent->layout.h == doctest::Approx(200));
    }

    TEST_CASE("layout sizing: a percentage height behaves as auto when the parent's height depends on its content") {
        LayoutTree f;
        auto *parent = f.add(f.root, R"({"width":100})");
        auto *child = f.add(parent, R"({"height":"50%"})");
        f.add(child, R"({"height":40})");
        f.settle();

        CHECK(child->layout.h == doctest::Approx(40));
        CHECK(parent->layout.h == doctest::Approx(40));

        SUBCASE("a height on the parent makes it resolve") {
            f.props(parent, R"({"height":200})");
            f.settle();
            CHECK(child->layout.h == doctest::Approx(100));
        }

        SUBCASE("a stretched item of a row with a height resolves it") {
            f.props(parent, R"({"display":"flex","height":120})");
            f.settle();
            CHECK(child->layout.h == doctest::Approx(60));
        }
    }

    TEST_CASE("layout sizing: auto margins on a block without a width fill the line and centre it once maxWidth binds") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"width":300})");
        auto *filled = f.add(box, R"({"height":10,"marginLeft":"auto","marginRight":"auto"})");
        auto *capped = f.add(box, R"({"height":10,"maxWidth":100,"marginLeft":"auto","marginRight":"auto"})");
        auto *pushed = f.add(box, R"({"height":10,"maxWidth":100,"marginLeft":"auto"})");
        f.settle();

        CHECK(filled->layout.x == doctest::Approx(0));
        CHECK(filled->layout.w == doctest::Approx(300));
        CHECK(capped->layout.x == doctest::Approx(100));
        CHECK(capped->layout.w == doctest::Approx(100));
        CHECK(pushed->layout.x == doctest::Approx(200));

        SUBCASE("once the parent is a flex row the margin pushes the item to the end again") {
            f.layout.removeChild(box, filled);
            f.layout.removeChild(box, capped);
            f.props(box, R"({"display":"flex"})");
            f.settle();
            CHECK(pushed->layout.w == doctest::Approx(0));
            CHECK(pushed->layout.x == doctest::Approx(300));
        }
    }

    TEST_CASE("layout sizing: auto margins centre a block child with a width") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"width":300})");
        auto *c = f.add(box, R"({"width":100,"height":10,"marginLeft":"auto","marginRight":"auto"})");
        f.settle();

        CHECK(c->layout.x == doctest::Approx(100));
    }

    TEST_CASE("layout sizing: text and images start their content inside the border") {
        LayoutTree t;
        auto *text = t.add(t.root, R"({"width":100,"borderWidth":4,"padding":2})", PrimitiveType::Text);
        auto *image = t.add(t.root, R"({"width":50,"height":50,"borderLeftWidth":3})", PrimitiveType::Image);
        t.settle();

        CHECK(text->layout.padL == doctest::Approx(6.0f));
        CHECK(text->layout.padT == doctest::Approx(6.0f));
        CHECK(text->layout.padR == doctest::Approx(6.0f));
        CHECK(image->layout.padL == doctest::Approx(3.0f));
        CHECK(image->layout.padR == doctest::Approx(0.0f));
    }

    TEST_CASE("layout sizing: the content inset follows padding and borders as they come and go") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"width":100,"height":50})");
        t.settle();
        CHECK(box->layout.padL == doctest::Approx(0.0f));

        t.props(box, R"({"paddingLeft":5,"borderTopWidth":2})");
        t.settle();
        CHECK(box->layout.padL == doctest::Approx(5.0f));
        CHECK(box->layout.padT == doctest::Approx(2.0f));

        t.props(box, R"({"paddingLeft":"10%","borderTopWidth":null})");
        t.settle();
        CHECK(box->layout.padL == doctest::Approx(40.0f));
        CHECK(box->layout.padT == doctest::Approx(0.0f));

        t.props(box, R"({"paddingLeft":null})");
        t.settle();
        CHECK(box->layout.padL == doctest::Approx(0.0f));
    }
}
