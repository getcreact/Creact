#include "layout_fixture.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

namespace creact::test {
    TEST_CASE("mixed lengths: width and height add pixels to a share of the parent") {
        LayoutTree t;
        auto *box = t.add(t.root, R"J({"width":"calc(50% - 10px)","height":"calc(100% - 20px)"})J");
        t.settle(400.0f, 300.0f);

        CHECK(box->layout.w == doctest::Approx(190.0f));
        CHECK(box->layout.h == doctest::Approx(280.0f));
    }

    TEST_CASE("mixed lengths: a resized parent re-resolves the length") {
        LayoutTree t;
        auto *box = t.add(t.root, R"J({"width":"calc(50% - 10px)","height":10})J");
        t.settle(400.0f, 300.0f);
        REQUIRE(box->layout.w == doctest::Approx(190.0f));

        t.settle(200.0f, 300.0f);

        CHECK(box->layout.w == doctest::Approx(90.0f));
    }

    TEST_CASE("mixed lengths: a length inside a calc-sized parent follows the parent") {
        LayoutTree t;
        auto *outer = t.add(t.root, R"J({"width":"calc(50% + 10px)","height":50})J");
        auto *inner = t.add(outer, R"J({"width":"calc(50% + 10px)","height":10})J");
        t.settle(400.0f, 300.0f);

        CHECK(outer->layout.w == doctest::Approx(210.0f));
        CHECK(inner->layout.w == doctest::Approx(115.0f));
    }

    TEST_CASE("mixed lengths: min and max sizes resolve against the parent") {
        LayoutTree t;
        auto *capped = t.add(t.root, R"J({"width":"100%","maxWidth":"calc(50% + 10px)","height":10})J");
        auto *floored = t.add(t.root, R"J({"width":0,"minWidth":"calc(25% - 5px)","height":10})J");
        t.settle(400.0f, 300.0f);

        CHECK(capped->layout.w == doctest::Approx(210.0f));
        CHECK(floored->layout.w == doctest::Approx(95.0f));
    }

    TEST_CASE("mixed lengths: padding and margin resolve against the parent's width") {
        LayoutTree t;
        auto *parent = t.add(t.root, R"({"width":200,"height":100,"alignItems":"flex-start"})");
        auto *box = t.add(parent, R"J({"padding":"calc(10% + 2px)","marginLeft":"calc(25% + 5px)"})J");
        t.settle(400.0f, 300.0f);

        CHECK(box->layout.padL == doctest::Approx(22.0f));
        CHECK(box->layout.padT == doctest::Approx(22.0f));
        CHECK(box->layout.x == doctest::Approx(55.0f));
    }

    TEST_CASE("mixed lengths: offsets of an absolute node resolve against its containing block") {
        LayoutTree t;
        auto *parent = t.add(
            t.root, R"({"width":200,"height":100,"padding":10,"position":"relative","boxSizing":"border-box"})");
        auto *box = t.add(parent, R"({"position":"absolute","width":10,"height":10,)"
                                  R"J("left":"calc(50% - 10px)","top":"calc(50% + 1px)"})J");
        t.settle(400.0f, 300.0f);

        CHECK(box->layout.x == doctest::Approx(90.0f));
        CHECK(box->layout.y == doctest::Approx(51.0f));
    }

    TEST_CASE("mixed lengths: a transformed static ancestor is the containing block of an absolute node") {
        LayoutTree t;
        auto *parent = t.add(t.root, R"J({"width":200,"height":100,"transform":"scale(1)"})J");
        auto *box = t.add(parent, R"({"position":"absolute","width":10,"height":10,)"
                                  R"J("left":"calc(50% - 10px)","top":"calc(50% + 1px)"})J");
        t.settle(400.0f, 300.0f);

        CHECK(box->layout.x == doctest::Approx(90.0f));
        CHECK(box->layout.y == doctest::Approx(51.0f));
    }

    TEST_CASE("mixed lengths: inset sets every edge of an absolute node") {
        LayoutTree t;
        auto *parent = t.add(t.root, R"({"width":200,"height":100,"position":"relative"})");
        auto *box = t.add(parent, R"J({"position":"absolute","inset":"calc(10% + 1px)"})J");
        t.settle(400.0f, 300.0f);

        CHECK(box->layout.x == doctest::Approx(21.0f));
        CHECK(box->layout.w == doctest::Approx(158.0f));
        CHECK(box->layout.y == doctest::Approx(11.0f));
        CHECK(box->layout.h == doctest::Approx(78.0f));
    }

    TEST_CASE("mixed lengths: flex-basis resolves against the parent's main axis") {
        LayoutTree t;
        auto *row = t.add(t.root, R"({"display":"flex","flexDirection":"row","width":200,"height":100})");
        auto *item = t.add(row, R"J({"flexBasis":"calc(50% - 10px)","flexShrink":0,"height":10})J");
        t.settle(400.0f, 300.0f);

        CHECK(item->layout.w == doctest::Approx(90.0f));
    }

    TEST_CASE("mixed lengths: a plain length replaces an earlier calc length") {
        LayoutTree t;
        auto *box = t.add(t.root, R"J({"width":"calc(50% - 10px)","height":10})J");
        t.settle(400.0f, 300.0f);

        t.props(box, R"({"width":30})");
        t.settle(200.0f, 300.0f);

        CHECK(box->layout.w == doctest::Approx(30.0f));
    }

    TEST_CASE("mixed lengths: a detached node leaves no stale registration behind") {
        LayoutTree t;
        auto *box = t.add(t.root, R"J({"width":"calc(50% - 10px)","height":10})J");
        t.settle(400.0f, 300.0f);
        t.layout.removeChild(t.root, box);
        t.layout.detach(box);

        t.settle(200.0f, 300.0f);

        CHECK(t.layout.features().mixedLengthSlots == 0);
        CHECK(t.root->layout.w == doctest::Approx(200.0f));
    }

    TEST_CASE("mixed lengths: a negative size or padding resolves to 0, a negative margin stays") {
        LayoutTree t;
        auto *parent = t.add(t.root, R"({"width":100,"height":100})");
        auto *narrow = t.add(parent, R"J({"width":"calc(50% - 100px)","height":10})J");
        auto *padded = t.add(
            parent, R"J({"width":10,"height":10,"paddingLeft":"calc(10% - 50px)","marginLeft":"calc(10% - 50px)"})J");
        t.settle(400.0f, 300.0f);

        CHECK(narrow->layout.w == doctest::Approx(0.0f));
        CHECK(YGNodeLayoutGetPadding(padded->yoga, YGEdgeLeft) == doctest::Approx(0.0f));
        CHECK(YGNodeLayoutGetMargin(padded->yoga, YGEdgeLeft) == doctest::Approx(-40.0f));
    }

    TEST_CASE("mixed lengths: a viewport length follows a resize while its parent keeps its size") {
        LayoutTree t;
        auto *parent = t.add(t.root, R"({"width":200,"height":100})");
        auto *box = t.add(parent, R"J({"width":"50vw","height":10})J");
        t.settle(400.0f, 300.0f);
        REQUIRE(box->layout.w == doctest::Approx(200.0f));

        t.settle(600.0f, 300.0f);

        CHECK(box->layout.w == doctest::Approx(300.0f));
    }

    TEST_CASE("mixed lengths: min() without viewport units follows its parent, not the viewport") {
        LayoutTree t;
        auto *parent = t.add(t.root, R"({"width":200,"height":100})");
        auto *box = t.add(parent, R"J({"width":"min(100%, 150px)","height":10})J");
        t.settle(400.0f, 300.0f);
        REQUIRE(box->layout.w == doctest::Approx(150.0f));

        t.settle(600.0f, 300.0f);
        CHECK(box->layout.w == doctest::Approx(150.0f));

        t.props(parent, R"({"width":100})");
        t.settle(600.0f, 300.0f);
        CHECK(box->layout.w == doctest::Approx(100.0f));
    }

    TEST_CASE("mixed lengths: a length set between passes resolves against the known viewport at once") {
        LayoutTree t;
        t.settle(400.0f, 300.0f);

        auto *box = t.add(t.root, R"J({"width":"50vw","height":10})J");

        CHECK(YGNodeStyleGetWidth(box->yoga).value == doctest::Approx(200.0f));
    }

    TEST_CASE("mixed lengths: a viewport length resolves against its own layout, not the last one laid out") {
        LayoutTree wide;
        LayoutTree narrow;
        wide.settle(400.0f, 300.0f);
        narrow.settle(100.0f, 50.0f);

        auto *box = wide.add(wide.root, R"J({"width":"50vw","height":10})J");

        CHECK(YGNodeStyleGetWidth(box->yoga).value == doctest::Approx(200.0f));
    }
}
