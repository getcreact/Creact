#include "layout_fixture.h"

#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <climits>

namespace creact::test {
    TEST_CASE("paint value props: numeric fontWeight strings keep their weight") {
        LayoutTree t;
        CHECK(t.add(t.root, R"({"fontWeight":"600"})")->paint.fontWeight == 600);
        CHECK(t.add(t.root, R"({"fontWeight":"bold"})")->paint.fontWeight == 700);
        CHECK(t.add(t.root, R"({"fontWeight":"normal"})")->paint.fontWeight == 400);
        CHECK(t.add(t.root, R"({"fontWeight":"300"})")->paint.fontWeight == 300);
    }

    TEST_CASE("paint value props: an unparseable fontWeight string leaves the weight alone") {
        LayoutTree t;
        auto *n = t.add(t.root, R"({"fontWeight":500})");
        t.props(n, R"({"fontWeight":"heavy-ish"})");

        CHECK(n->paint.fontWeight == 500);
    }

    TEST_CASE("paint value props: lineHeight honours percent and em units") {
        LayoutTree t;
        auto *percent = t.add(t.root, R"({"lineHeight":"150%"})");
        auto *em = t.add(t.root, R"({"lineHeight":"1.25em"})");
        auto *px = t.add(t.root, R"({"lineHeight":"24px"})");
        auto *bare = t.add(t.root, R"({"lineHeight":"2"})");

        CHECK(percent->paint.lineHeightUnit == creact::LineHeightUnit::Multiplier);
        CHECK(percent->paint.lineHeightValue == doctest::Approx(1.5f));
        CHECK(em->paint.lineHeightUnit == creact::LineHeightUnit::Multiplier);
        CHECK(em->paint.lineHeightValue == doctest::Approx(1.25f));
        CHECK(px->paint.lineHeightUnit == creact::LineHeightUnit::Px);
        CHECK(px->paint.lineHeightValue == doctest::Approx(24.0f));
        CHECK(bare->paint.lineHeightUnit == creact::LineHeightUnit::Multiplier);
        CHECK(bare->paint.lineHeightValue == doctest::Approx(2.0f));
    }

    TEST_CASE("paint value props: a percent borderRadius resolves against the laid-out size") {
        LayoutTree t;
        auto *pill = t.add(t.root, R"({"width":40,"height":20,"borderRadius":"50%"})");
        t.settle();

        CHECK(pill->paint.borderRadiusTL == doctest::Approx(10.0f));
        CHECK(pill->paint.borderRadiusBR == doctest::Approx(10.0f));
        CHECK(pill->paint.borderRadius == doctest::Approx(10.0f));

        t.props(pill, R"({"width":80,"height":60})");
        t.settle();
        CHECK(pill->paint.borderRadiusTL == doctest::Approx(30.0f));
    }

    TEST_CASE("paint value props: a per-corner percent radius is not dropped") {
        LayoutTree t;
        auto *box = t.add(t.root,
                          R"({"width":40,"height":40,"borderTopLeftRadius":"25%","borderBottomRightRadius":"6px"})");
        t.settle();

        CHECK(box->paint.borderRadiusTL == doctest::Approx(10.0f));
        CHECK(box->paint.borderRadiusBR == doctest::Approx(6.0f));
        CHECK(box->paint.borderRadiusTR == doctest::Approx(0.0f));
    }

    TEST_CASE("paint value props: a px radius replaces an earlier percent radius") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"width":40,"height":40,"borderRadius":"50%"})");
        t.settle();
        t.props(box, R"({"borderRadius":4})");
        t.settle();

        CHECK(box->paint.borderRadiusTL == doctest::Approx(4.0f));
        CHECK(box->paint.borderRadius == doctest::Approx(4.0f));
    }

    TEST_CASE("paint value props: background none clears the colour and backgroundImage none the gradient") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"background":"#ff0000"})");
        REQUIRE(box->paint.background.a == doctest::Approx(1.0f));

        t.props(box, R"({"background":"none"})");
        CHECK(box->paint.background.a == doctest::Approx(0.0f));

        t.props(box, R"J({"background":"linear-gradient(red, blue)"})J");
        REQUIRE(box->paint.decor().backgroundGradient.valid());
        t.props(box, R"({"backgroundImage":"none"})");
        CHECK_FALSE(box->paint.decor().backgroundGradient.valid());
    }

    TEST_CASE("paint value props: backgroundImage none keeps the background colour") {
        LayoutTree t;
        auto *n = t.add(t.root, R"({"backgroundColor":"#00ff00"})");
        t.props(n, R"({"backgroundImage":"none"})");

        CHECK(n->paint.background.g == doctest::Approx(1.0f));
        CHECK(n->paint.background.a == doctest::Approx(1.0f));
    }

    TEST_CASE("paint value props: huge numbers clamp instead of overflowing int") {
        LayoutTree t;
        auto *n = t.add(t.root, R"({"fontWeight":1e30,"zIndex":1e30,"text":"abc","caretPos":1e30})",
                        PrimitiveType::TextInput);
        auto *negative = t.add(t.root, R"({"zIndex":-1e30,"caretPos":-1e30})");

        CHECK(n->paint.fontWeight == 1000);
        CHECK(n->paint.zIndex == INT_MAX);
        CHECK(n->editInput().caretPos == INT_MAX);
        CHECK(negative->paint.zIndex == INT_MIN);
        CHECK(negative->editInput().caretPos == INT_MIN);
    }

    TEST_CASE("paint value props: none resets shadows, transform and filter") {
        LayoutTree t;
        auto *n = t.add(t.root, R"J({"boxShadow":"1px 2px 3px red","textShadow":"1px 1px red",)J"
                                R"J("transform":"translateX(5px)","filter":"drop-shadow(1px 1px 2px red)"})J");
        REQUIRE(n->paint.decor().boxShadow[0].present);
        REQUIRE(n->paint.textShadow()[0].present);
        REQUIRE_FALSE(n->paint.transform.isIdentity());
        REQUIRE(n->paint.decor().filterDropShadow.present);

        t.props(n, R"({"boxShadow":"none","textShadow":"none","transform":"none","filter":"none"})");

        CHECK_FALSE(n->paint.decor().boxShadow[0].present);
        CHECK_FALSE(n->paint.textShadow()[0].present);
        CHECK(n->paint.transform.isIdentity());
        CHECK_FALSE(n->paint.decor().filterDropShadow.present);
    }
}
