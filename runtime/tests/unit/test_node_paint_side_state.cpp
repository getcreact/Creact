#include "layout_fixture.h"

#include "render/primitive_node.h"
#include "render/text_params.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("node paint side state: a plain box and a coloured box carry no decor or text shadow") {
        LayoutTree t;
        auto *plain = t.add(t.root, R"({"width":10,"height":10})");
        auto *colored = t.add(t.root, R"J({"backgroundColor":"#ff0000","filter":"blur(2px)"})J");
        t.settle();

        for (const PrimitiveNode *n: {plain, colored}) {
            CHECK_FALSE(n->paint.hasDecor());
            CHECK_FALSE(n->paint.hasTextShadow());
        }
        CHECK(plain->footprintBytes() == sizeof(PrimitiveNode));
    }

    TEST_CASE("node paint side state: reads of absent decor see the defaults") {
        PrimitiveNode n;
        CHECK_FALSE(n.paint.decor().backgroundGradient.valid());
        CHECK_FALSE(n.paint.decor().filterDropShadow.present);
        for (const ShadowSpec &s: n.paint.decor().boxShadow) CHECK_FALSE(s.present);
        for (const ShadowSpec &s: n.paint.textShadow()) CHECK_FALSE(s.present);
        CHECK_FALSE(n.paint.hasDecor());
    }

    TEST_CASE("node paint side state: the first box shadow creates the decor and counts its bytes") {
        LayoutTree t;
        auto *n = t.add(t.root, R"({"boxShadow":"0px 2px 4px #000000"})");

        REQUIRE(n->paint.hasDecor());
        CHECK(n->paint.decor().boxShadow[0].present);
        CHECK(n->footprintBytes() == sizeof(PrimitiveNode) + sizeof(DecorPaint));
    }

    TEST_CASE("node paint side state: clearing a box shadow keeps the decor but resets it") {
        LayoutTree t;
        auto *n = t.add(t.root, R"({"boxShadow":"0px 2px 4px #000000"})");
        t.props(n, R"({"boxShadow":"none"})");

        CHECK(n->paint.hasDecor());
        CHECK_FALSE(n->paint.decor().boxShadow[0].present);
    }

    TEST_CASE("node paint side state: a gradient and a drop shadow live in the decor") {
        LayoutTree t;
        auto *gradient = t.add(t.root, R"J({"background":"linear-gradient(red, blue)"})J");
        auto *dropShadow = t.add(t.root, R"J({"filter":"drop-shadow(1px 1px 2px #000000)"})J");

        CHECK(gradient->paint.decor().backgroundGradient.valid());
        CHECK(dropShadow->paint.decor().filterDropShadow.present);
        CHECK_FALSE(dropShadow->paint.decor().backgroundGradient.valid());

        t.props(gradient, R"({"background":"#00ff00"})");
        CHECK_FALSE(gradient->paint.decor().backgroundGradient.valid());
    }

    TEST_CASE("node paint side state: text shadow is inherited only where an ancestor has one") {
        LayoutTree t;
        auto *parent = t.add(t.root, R"({"textShadow":"1px 1px 2px #000000"})");
        auto *child = t.add(parent, R"({"text":"hi"})", PrimitiveType::Text);
        auto *cousin = t.add(t.root, R"({"text":"hi"})", PrimitiveType::Text);
        t.settle();

        REQUIRE(child->paint.hasTextShadow());
        CHECK(child->paint.textShadow()[0].present);
        CHECK_FALSE(cousin->paint.hasTextShadow());
        CHECK_FALSE(t.root->paint.hasTextShadow());

        t.props(parent, R"({"textShadow":null})");
        t.settle();
        CHECK_FALSE(parent->paint.textShadow()[0].present);
        CHECK_FALSE(child->paint.textShadow()[0].present);
    }

    TEST_CASE("node paint side state: filters and transform parts stay absent on a plain box") {
        LayoutTree t;
        auto *n = t.add(t.root, R"({"opacity":0.5,"borderStyle":"dashed","isolation":"isolate"})");
        t.props(n, R"({"transform":null,"filter":null,"clipPath":null,"blur":0})");

        CHECK_FALSE(n->paint.hasFilters());
        CHECK_FALSE(n->paint.hasTransformParts());
        CHECK(n->paint.transform.isIdentity());
        CHECK_FALSE(n->paint.filters().effectiveFilter().active());
    }

    TEST_CASE("node paint side state: a filter creates the filter effects and a reset clears them") {
        LayoutTree t;
        auto *n = t.add(t.root, R"J({"filter":"blur(2px)","clipPath":"circle(50%)"})J");

        REQUIRE(n->paint.hasFilters());
        CHECK(n->paint.filters().filter.active());
        CHECK(n->paint.filters().clipPath.kind != ClipPathKind::None);

        t.props(n, R"({"filter":null,"clipPath":null})");
        CHECK(n->paint.hasFilters());
        CHECK_FALSE(n->paint.filters().filter.active());
        CHECK(n->paint.filters().clipPath.kind == ClipPathKind::None);
    }

    TEST_CASE("node paint side state: a translate creates transform parts and resetting it restores identity") {
        LayoutTree t;
        auto *n = t.add(t.root, R"({"translate":"5px 6px"})");

        REQUIRE(n->paint.hasTransformParts());
        CHECK(n->paint.transformParts().hasTranslate);
        CHECK(n->paint.transform.tx == doctest::Approx(5.0f));

        t.props(n, R"({"translate":null})");
        CHECK_FALSE(n->paint.transformParts().hasTranslate);
        CHECK(n->paint.transform.isIdentity());
    }

    TEST_CASE("node paint side state: applied text decorations are stored only under a decorated ancestor") {
        LayoutTree t;
        auto *decorated = t.add(t.root, R"({"textDecorationLine":"underline"})");
        auto *child = t.add(decorated, R"({"width":10})");
        auto *cousin = t.add(t.root, R"({"width":10})");
        t.settle();

        CHECK(child->paint.text.appliedCount == 1);
        CHECK(child->paint.text.applied()[0].lines == DecorationLines::Underline);
        CHECK(child->paint.text.sideBytes() == sizeof(AppliedDecorations));
        CHECK(cousin->paint.text.appliedCount == 0);
        CHECK(cousin->footprintBytes() == sizeof(PrimitiveNode));
        CHECK(t.root->footprintBytes() == sizeof(PrimitiveNode));
    }
}
