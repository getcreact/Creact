#include "compositing_fixtures.h"
#include "paint_key_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/focus_ring_emitter.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace {
        PrimitiveNode *focusVisibleBox(NodeTree &t) {
            PrimitiveNode *n = t.make(PrimitiveType::Box, 10, 10, 100, 50);
            n->paint.focusVisible = true;

            return n;
        }

        DrawList drawn(PrimitiveNode *n) {
            DrawList list;
            list.build(n, nullResolver, nullptr, 1.0f);

            return list;
        }

        void checkRing(const BoxInstance &ring, float grow, float width) {
            CHECK(ring.x == doctest::Approx(10.0f - grow));
            CHECK(ring.y == doctest::Approx(10.0f - grow));
            CHECK(ring.w == doctest::Approx(100.0f + grow * 2.0f));
            CHECK(ring.h == doctest::Approx(50.0f + grow * 2.0f));
            CHECK(ring.borderWidth == doctest::Approx(width));
            CHECK(ring.fillA == doctest::Approx(0.0f));
        }
    }

    TEST_CASE("focus ring: a keyboard-focused node without an authored outline style draws the standard double ring") {
        NodeTree t;
        PrimitiveNode *n = focusVisibleBox(t);

        const DrawList list = drawn(n);
        REQUIRE(list.boxes().size() == 2);
        const BoxInstance &outer = list.boxes()[0];
        checkRing(outer, 3.0f, 2.0f);
        CHECK(outer.bordR == doctest::Approx(0.0f));
        CHECK(outer.bordA == doctest::Approx(0.894f));
        const BoxInstance &inner = list.boxes()[1];
        checkRing(inner, 1.0f, 1.0f);
        CHECK(inner.bordA == doctest::Approx(0.702f));
        CHECK(inner.bordR == doctest::Approx(0.702f));
    }

    TEST_CASE("focus ring: the dark standard ring swaps the stroke colours") {
        NodeTree t;
        PrimitiveNode *n = focusVisibleBox(t);
        n->paint.fx.focusRing = FocusRing::StandardDark;

        const DrawList list = drawn(n);
        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[0].bordR == doctest::Approx(1.0f));
        CHECK(list.boxes()[0].bordA == doctest::Approx(1.0f));
        CHECK(list.boxes()[1].bordR == doctest::Approx(0.0f));
    }

    TEST_CASE("focus ring: the mac ring is one translucent accent halo following the corner radius") {
        NodeTree t;
        PrimitiveNode *n = focusVisibleBox(t);
        n->paint.fx.focusRing = FocusRing::Mac;
        n->paint.fx.accent = Color{1.0f, 0.0f, 0.0f, 1.0f};
        n->paint.borderRadiusTL = 4.0f;

        const DrawList list = drawn(n);
        REQUIRE(list.boxes().size() == 1);
        const BoxInstance &ring = list.boxes()[0];
        checkRing(ring, 3.0f, 3.0f);
        CHECK(ring.bordA == doctest::Approx(0.5f));
        CHECK(ring.bordR == doctest::Approx(0.5f));
        CHECK(ring.bordG == doctest::Approx(0.0f));
        CHECK(ring.radTL == doctest::Approx(7.0f));
    }

    TEST_CASE("focus ring: an authored outline style replaces the ring, an authored colour recolours it") {
        NodeTree t;
        PrimitiveNode *n = focusVisibleBox(t);
        n->paint.outlineStyleSet = true;
        CHECK_FALSE(showsFocusRing(n->paint));
        CHECK(drawn(n).boxes().empty());

        n->paint.outlineStyleSet = false;
        n->paint.outlineColorSet = true;
        n->paint.outlineColor = Color{0.0f, 0.0f, 1.0f, 1.0f};
        const DrawList list = drawn(n);
        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[0].bordB == doctest::Approx(1.0f));
    }

    TEST_CASE("focus ring: outline-style auto draws the platform ring without focus, the outline offset moves it") {
        NodeTree t;
        PrimitiveNode *n = t.make(PrimitiveType::Box, 10, 10, 100, 50);
        n->paint.outlineStyle = OutlineMode::Auto;
        n->paint.outlineStyleSet = true;
        n->paint.outlineOffset = 2.0f;
        CHECK(focusRingExtent(n->paint) == doctest::Approx(5.0f));

        const DrawList list = drawn(n);
        REQUIRE(list.boxes().size() == 2);
        checkRing(list.boxes()[0], 5.0f, 2.0f);
    }

    TEST_CASE("focus ring: outline style props mark the style authored, clearing them hands it back to the ring") {
        PaintKeyFixture f;
        PrimitiveNode *n = f.with(R"({"outlineStyle":"none"})");
        CHECK(n->paint.outlineStyleSet);

        const std::string cleared = R"({"outlineStyle":null})";
        f.layout.applyProps(n, cleared);
        CHECK_FALSE(n->paint.outlineStyleSet);

        PrimitiveNode *shorthand = f.with(R"({"outline":"2px solid #ff0000"})");
        CHECK(shorthand->paint.outlineStyleSet);
        PrimitiveNode *colourOnly = f.with(R"({"outlineColor":"#ff0000"})");
        CHECK_FALSE(colourOnly->paint.outlineStyleSet);
        PrimitiveNode *rejected = f.with(R"({"outlineStyle":"sparkly"})");
        CHECK_FALSE(rejected->paint.outlineStyleSet);
    }

    TEST_CASE("focus ring: inheritance resolves the ring from the conventions' focus ring and colour scheme") {
        PaintKeyFixture f;
        PlatformConventions conventions;
        conventions.focusRing = CREACT_FOCUS_RING_STANDARD;
        f.layout.setConventions(&conventions);
        PrimitiveNode *root = f.with(R"({})");
        PrimitiveNode *child = f.with(R"({})");
        f.layout.appendChild(root, child);

        f.layout.resolveInheritance(root);
        CHECK(child->paint.fx.focusRing == FocusRing::StandardLight);

        conventions.colorScheme = CREACT_COLOR_SCHEME_DARK;
        f.layout.resolveInheritance(root);
        CHECK(child->paint.fx.focusRing == FocusRing::StandardDark);

        conventions.focusRing = CREACT_FOCUS_RING_MAC;
        f.layout.resolveInheritance(root);
        CHECK(child->paint.fx.focusRing == FocusRing::Mac);
    }
}
