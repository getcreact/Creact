#include <doctest/doctest.h>

#include "compositing_fixtures.h"
#include "paint_key_fixture.h"

#include "input/hit_test.h"
#include "render/backend/draw/instance_bounds.h"
#include "render/node_transform.h"
#include "render/svg/svg_raster_cache.h"

#include <cmath>
#include <optional>

namespace creact::test {
    TEST_CASE("compositing: affine composition applies the child first and inverts exactly") {
        const Affine2D move = Affine2D::translation(10.0f, 5.0f);
        Affine2D scale;
        scale.a = 2.0f;
        scale.d = 3.0f;
        const Affine2D both = move * scale;
        const Point2D moved = both.apply(1.0f, 1.0f);
        CHECK(moved.x == doctest::Approx(12.0f));
        CHECK(moved.y == doctest::Approx(8.0f));

        const std::optional<Affine2D> inverse = both.inverse();
        REQUIRE(inverse);
        const Point2D back = inverse->apply(moved.x, moved.y);
        CHECK(back.x == doctest::Approx(1.0f));
        CHECK(back.y == doctest::Approx(1.0f));

        Affine2D flat;
        flat.a = 0.0f;
        CHECK_FALSE(flat.inverse());
        CHECK(Affine2D::identity().isIdentity());
        CHECK(move.isTranslation());
        CHECK(scale.isAxisAligned());
    }

    TEST_CASE("compositing: ownTransform applies paint.transform around the border-box centre") {
        NodeTree t;
        PrimitiveNode *n = t.box(0, 0, 100, 100);
        setCssTransform(n, "rotate(90deg)");
        const Point2D rotated = ownTransform(*n, 0.0f, 0.0f).apply(0.0f, 0.0f);
        CHECK(approxPx(rotated.x) == doctest::Approx(100.0f));
        CHECK(approxPx(rotated.y) == doctest::Approx(0.0f));

        setCssTransform(n, "translate(50%, 10px)");
        const Point2D moved = ownTransform(*n, 20.0f, 0.0f).apply(20.0f, 0.0f);
        CHECK(moved.x == doctest::Approx(70.0f));
        CHECK(moved.y == doctest::Approx(10.0f));
    }

    TEST_CASE("compositing: a translated parent moves its own box, text, child box and text input together") {
        NodeTree t;
        PrimitiveNode *panel = t.box(0, 0, 300, 200);
        setCssTransform(panel, "translate(30px, 10px)");
        PrimitiveNode *label = t.make(PrimitiveType::Text, 10, 10, 100, 20, panel);
        label->paint.textValue = "Hi";
        label->paint.fontSize = 16;
        t.box(10, 40, 50, 20, panel, Color{0, 1, 0, 1});
        PrimitiveNode *input = t.make(PrimitiveType::TextInput, 10, 80, 200, 30, panel);
        input->paint.textValue = "abc";
        input->paint.fontSize = 16;
        input->paint.background = {1, 1, 1, 1};
        input->editInput().edit.focused = true;

        InkedGlyphs glyphs;
        DrawList list;
        list.build(panel, nullResolver, &glyphs, 1.0f);

        REQUIRE(list.boxes().size() >= 3);
        for (const BoxInstance &b: list.boxes()) {
            CHECK(b.tfm00 == doctest::Approx(1.0f));
            CHECK(b.tfmTx == doctest::Approx(30.0f));
            CHECK(b.tfmTy == doctest::Approx(10.0f));
        }

        REQUIRE(list.texts().size() >= 2);
        for (const TextInstance &g: list.texts()) {
            CHECK(g.tfmTx == doctest::Approx(30.0f));
            CHECK(g.tfmTy == doctest::Approx(10.0f));
        }
    }

    TEST_CASE("compositing: an untransformed tree keeps identity matrices on every instance") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 100, 100);
        PrimitiveNode *label = t.make(PrimitiveType::Text, 0, 0, 100, 20, root);
        label->paint.textValue = "A";
        InkedGlyphs glyphs;
        DrawList list;
        list.build(root, nullResolver, &glyphs, 1.0f);

        REQUIRE_FALSE(list.texts().empty());
        CHECK(instanceTransform(list.boxes()[0]).isIdentity());
        CHECK(instanceTransform(list.texts()[0]).isIdentity());
    }

    TEST_CASE("compositing: a rotated parent composes with its child's own transform") {
        NodeTree t;
        PrimitiveNode *parent = t.box(0, 0, 100, 100);
        setCssTransform(parent, "rotate(90deg)");
        PrimitiveNode *child = t.box(0, 0, 10, 10, parent, Color{0, 0, 1, 1});
        setCssTransform(child, "translateX(10px)");

        DrawList list;
        list.build(parent, nullResolver, nullptr, 1.0f);

        REQUIRE(list.boxes().size() == 2);
        const BoxInstance &c = list.boxes()[1];
        const Point2D p = screenPoint(c, c.x, c.y);
        CHECK(approxPx(p.x) == doctest::Approx(100.0f));
        CHECK(approxPx(p.y) == doctest::Approx(10.0f));
    }

    TEST_CASE("compositing: a moved subtree snaps to whole device pixels") {
        NodeTree t;
        PrimitiveNode *n = t.box(0, 0, 10, 10);
        setCssTransform(n, "translateX(10.3px)");
        DrawList list;
        list.build(n, nullResolver, nullptr, 2.0f);

        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes()[0].tfmTx == doctest::Approx(10.5f));
    }

    TEST_CASE("compositing: text under scale rasterizes at the scaled size") {
        NodeTree t;
        PrimitiveNode *n = t.make(PrimitiveType::Text, 0, 0, 100, 20);
        n->paint.textValue = "A";
        InkedGlyphs glyphs;
        DrawList list;

        list.build(n, nullResolver, &glyphs, 1.0f);
        REQUIRE(list.texts().size() == 1);
        CHECK(list.texts()[0].w == doctest::Approx(4.0f));

        setCssTransform(n, "scale(2)");
        list.build(n, nullResolver, &glyphs, 1.0f);
        REQUIRE(list.texts().size() == 1);
        CHECK(list.texts()[0].w == doctest::Approx(2.0f));
        CHECK(list.texts()[0].tfm00 == doctest::Approx(2.0f));
    }

    TEST_CASE("compositing: svg rasters grow with the transform scale, in quarter octaves") {
        NodeTree t;
        PrimitiveNode *parent = t.box(0, 0, 100, 100);
        PrimitiveNode *icon = t.make(PrimitiveType::Svg, 0, 0, 24, 24, parent);
        CHECK(svgTransformScale(icon).x == doctest::Approx(1.0f));

        setCssTransform(parent, "scale(2)");
        CHECK(svgTransformScale(icon).x == doctest::Approx(2.0f));
        CHECK(svgTransformScale(icon).y == doctest::Approx(2.0f));

        setCssTransform(icon, "rotate(30deg) scale(1.1)");
        CHECK(svgTransformScale(icon).x == doctest::Approx(std::exp2(5.0f / 4.0f)));

        setCssTransform(parent, "translateX(40px)");
        setCssTransform(icon, "none");
        CHECK(svgTransformScale(icon).x == doctest::Approx(1.0f));
    }

    TEST_CASE("compositing: a laid-out drawer with text, a child box and a field slides as one") {
        PaintKeyFixture f;
        PrimitiveNode *drawer = f.add(
            f.root,
            R"J({"width":240,"height":300,"backgroundColor":"#202020","transform":"translateX(-50%)","flexDirection":"column","padding":10})J");
        f.add(drawer, R"J({"textValue":"Today","fontSize":16,"height":20})J", PrimitiveType::Text);
        PrimitiveNode *row = f.add(drawer, R"J({"height":30,"backgroundColor":"#ff0000"})J");
        PrimitiveNode *field = f.add(drawer,
                                     R"J({"height":30,"textValue":"milk","fontSize":16,"backgroundColor":"#ffffff"})J",
                                     PrimitiveType::TextInput);
        f.settle(400, 300);
        const float shift = std::round(-0.5f * drawer->layout.w);
        REQUIRE(drawer->layout.w > 200.0f);

        InkedGlyphs glyphs;
        DrawList list;
        list.setViewport(400, 300);
        list.build(f.root, nullResolver, &glyphs, 1.0f);

        REQUIRE(list.boxes().size() >= 3);
        REQUIRE(list.texts().size() >= 5);
        for (const BoxInstance &b: list.boxes()) CHECK(b.tfmTx == doctest::Approx(shift));
        for (const TextInstance &g: list.texts()) CHECK(g.tfmTx == doctest::Approx(shift));

        const float rowY = row->layout.y + 5.0f;
        const HitResult hit = hitTestWithLocalPoint(f.root, row->layout.x + shift + 150.0f, rowY);
        REQUIRE(hit.node == row);
        CHECK(hit.localX == doctest::Approx(150.0f));
        CHECK(hitTestWithLocalPoint(f.root, row->layout.x + 200.0f, rowY).node != row);
        CHECK(hitTestWithLocalPoint(f.root, field->layout.x + shift + 150.0f, field->layout.y + 5.0f).node == field);

        f.props(drawer, R"J({"transform":"none"})J");
        list.build(f.root, nullResolver, &glyphs, 1.0f);
        for (const BoxInstance &b: list.boxes()) CHECK(b.tfmTx == doctest::Approx(0.0f));
        CHECK(hitTestWithLocalPoint(f.root, row->layout.x + 30.0f, rowY).node == row);
    }
}
