#include <doctest/doctest.h>

#include "draw_opacity_fixture.h"

#include "render/backend/draw/draw_list.h"

namespace creact::test {
    TEST_CASE("draw opacity: an opaque box at 0.35 carries opacity once, premultiplied") {
        OpacityTree t;
        const DrawList list = drawnWithOpacity(t.box(0.35f, kGreen));

        REQUIRE(list.boxes().size() == 1);
        checkFill(list.boxes()[0], kGreen, 0.35f);
    }

    TEST_CASE("draw opacity: a translucent fill and border are premultiplied by alpha times opacity") {
        OpacityTree t;
        const Color fill{0.2f, 0.8f, 0.4f, 0.5f};
        const Color border{1.0f, 0.5f, 0.25f, 0.8f};
        PrimitiveNode *n = t.box(0.35f, fill);
        n->paint.borderWidth = 2.0f;
        n->paint.borderColor = border;
        const DrawList list = drawnWithOpacity(n);

        REQUIRE(list.boxes().size() == 1);
        checkFill(list.boxes()[0], fill, 0.5f * 0.35f);
        checkBorder(list.boxes()[0], border, 0.8f * 0.35f);
    }

    TEST_CASE("draw opacity: a per-side border edge is premultiplied") {
        OpacityTree t;
        const Color side{1.0f, 0.5f, 0.25f, 0.5f};
        PrimitiveNode *n = t.box(0.5f, kGreen);
        n->paint.borderTopW = 3.0f;
        n->paint.borderTopC = side;
        n->paint.borderSideColorSet = PrimitiveNode::Paint::BorderSideColor::Top;
        const DrawList list = drawnWithOpacity(n);

        REQUIRE(list.boxes().size() == 2);
        checkFill(list.boxes()[1], side, 0.25f);
    }

    TEST_CASE("draw opacity: a child inherits its parent's opacity") {
        OpacityTree t;
        PrimitiveNode *parent = t.box(0.35f, kGreen);
        t.box(1.0f, kGreen, parent);
        const DrawList list = drawnWithOpacity(parent);

        REQUIRE(list.boxes().size() == 2);
        checkFill(list.boxes()[1], kGreen, 0.35f);
    }

    TEST_CASE("draw opacity: nested 0.5 inside 0.5 draws at 0.25") {
        OpacityTree t;
        PrimitiveNode *outer = t.box(0.5f, kGreen);
        PrimitiveNode *inner = t.box(0.5f, kGreen, outer);
        t.box(1.0f, kGreen, inner);
        const DrawList list = drawnWithOpacity(outer);

        REQUIRE(list.boxes().size() == 3);
        checkFill(list.boxes()[0], kGreen, 0.5f);
        checkFill(list.boxes()[1], kGreen, 0.25f);
        checkFill(list.boxes()[2], kGreen, 0.25f);
    }

    TEST_CASE("draw opacity: a sibling after a faded subtree is back at full opacity") {
        OpacityTree t;
        PrimitiveNode *root = t.box(1.0f, kGreen);
        PrimitiveNode *faded = t.box(0.5f, kGreen, root);
        t.box(1.0f, kGreen, faded);
        t.box(1.0f, kGreen, root);
        const DrawList list = drawnWithOpacity(root);

        REQUIRE(list.boxes().size() == 4);
        checkFill(list.boxes()[3], kGreen, 1.0f);
    }

    TEST_CASE("draw opacity: a box shadow scales its premultiplied color by the effective opacity") {
        OpacityTree t;
        PrimitiveNode *parent = t.box(0.5f, kGreen);
        PrimitiveNode *child = t.box(0.5f, kGreen, parent);
        ShadowSpec &sh = child->paint.editDecor().boxShadow[0];
        sh.present = true;
        sh.r = 0.3f;
        sh.g = 0.15f;
        sh.b = 0.0f;
        sh.a = 0.6f;
        const DrawList list = drawnWithOpacity(parent);

        REQUIRE(list.boxes().size() == 3);
        const BoxInstance &shadow = list.boxes()[1];
        CHECK(shadow.fillR == doctest::Approx(0.3f * 0.25f));
        CHECK(shadow.fillG == doctest::Approx(0.15f * 0.25f));
        CHECK(shadow.fillA == doctest::Approx(0.6f * 0.25f));
    }
}
