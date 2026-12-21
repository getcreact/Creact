#include <doctest/doctest.h>

#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/inline_shadow_blur.h"
#include "render/primitive_node.h"

#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("text shadow: each node's shadow is its own command, never merged with a sibling's") {
        PrimitiveNode parent;
        parent.type = PrimitiveType::Box;
        parent.layout.x = 0;
        parent.layout.y = 0;
        parent.layout.w = 400;
        parent.layout.h = 100;
        parent.paint.opacity = 1;

        PrimitiveNode a = makeTextNode("A");
        PrimitiveNode b = makeTextNode("B");
        b.layout.x = 120;
        for (PrimitiveNode *t: {&a, &b}) {
            t->paint.editTextShadow()[0].present = true;
            t->paint.editTextShadow()[0].offsetX = 0;
            t->paint.editTextShadow()[0].offsetY = 0;
            t->paint.editTextShadow()[0].blur = 24.0f;
            t->paint.editTextShadow()[0].a = 0.6f;
            t->parent = &parent;
            parent.children.push_back(t);
        }

        FixedGlyphSource glyphs;
        DrawList list;
        list.build(&parent, nullResolver, &glyphs);

        const auto &cmds = list.commands();
        const std::vector<size_t> shadows = kindIndices(list, DrawKind::TextShadow);
        REQUIRE(shadows.size() == 2);
        CHECK(shadows[1] > shadows[0] + 1);
        CHECK(cmds[shadows[0]].instanceCount == 1);
        CHECK(cmds[shadows[1]].instanceCount == 1);
        CHECK(cmds[shadows[0] + 1].kind == DrawKind::Text);

        const Box first = instanceBounds(list, cmds[shadows[0]]);
        const Box second = instanceBounds(list, cmds[shadows[1]]);
        CHECK(second.x0 == doctest::Approx(first.x0 + 120.0f));
        CHECK(first.x1 - first.x0 == doctest::Approx(second.x1 - second.x0));
    }

    TEST_CASE("text shadow: stacked blurs stay in separate commands with their own bounds") {
        PrimitiveNode n = makeTextNode("AB");
        n.paint.editTextShadow()[0].present = true;
        n.paint.editTextShadow()[0].offsetY = 0.0f;
        n.paint.editTextShadow()[0].blur = 2.0f;
        n.paint.editTextShadow()[0].a = 0.9f;
        n.paint.editTextShadow()[1].present = true;
        n.paint.editTextShadow()[1].offsetY = 10.0f;
        n.paint.editTextShadow()[1].blur = 24.0f;
        n.paint.editTextShadow()[1].a = 0.7f;
        n.paint.editTextShadow()[2].present = true;
        n.paint.editTextShadow()[2].offsetY = 20.0f;
        n.paint.editTextShadow()[2].blur = 30.0f;
        n.paint.editTextShadow()[2].a = 0.5f;

        FixedGlyphSource glyphs;
        DrawList list;
        list.build(&n, nullResolver, &glyphs);

        const auto &cmds = list.commands();
        const std::vector<size_t> shadows = kindIndices(list, DrawKind::TextShadow);
        REQUIRE(shadows.size() == 3);

        CHECK(cmds[shadows[0]].shadowBlur == doctest::Approx(30.0f));
        CHECK(cmds[shadows[1]].shadowBlur == doctest::Approx(24.0f));
        CHECK(cmds[shadows[2]].shadowBlur == doctest::Approx(2.0f));

        const Box deepest = instanceBounds(list, cmds[shadows[0]]);
        const Box middle = instanceBounds(list, cmds[shadows[1]]);
        const Box nearest = instanceBounds(list, cmds[shadows[2]]);
        CHECK(deepest.y0 == doctest::Approx(middle.y0 + 10.0f));
        CHECK(middle.y0 == doctest::Approx(nearest.y0 + 10.0f));
    }

    TEST_CASE("drop shadow: a text node's shadow comes from its layer once, without glyph or box-shaped copies") {
        PrimitiveNode n = makeTextNode("AB");
        ShadowSpec &shadow = n.paint.editDecor().filterDropShadow;
        shadow.present = true;
        shadow.offsetX = 2.0f;
        shadow.offsetY = 3.0f;
        shadow.blur = 4.0f;
        shadow.a = 1.0f;

        FixedGlyphSource glyphs;
        DrawList list;
        list.setViewport(400.0f, 300.0f);
        list.build(&n, nullResolver, &glyphs);

        CHECK(list.boxes().empty());
        CHECK(list.texts().size() == 2);
        CHECK(kindIndices(list, DrawKind::TextShadow).empty());
        REQUIRE(list.effects().size() == 1);
        CHECK(list.effects()[0].shadow.present);
        CHECK(list.effects()[0].shadow.sigma == doctest::Approx(2.0f));
    }

    TEST_CASE("text shadow: a blur of 0.5px or less stays on the inline path") {
        PrimitiveNode n = makeTextNode("A");
        n.paint.editTextShadow()[0].present = true;
        n.paint.editTextShadow()[0].offsetX = 1.0f;
        n.paint.editTextShadow()[0].offsetY = 1.0f;
        n.paint.editTextShadow()[0].blur = 0.5f;
        n.paint.editTextShadow()[0].a = 1.0f;

        FixedGlyphSource glyphs;
        DrawList list;
        list.build(&n, nullResolver, &glyphs);

        CHECK(kindIndices(list, DrawKind::TextShadow).empty());
        CHECK(list.texts().size() == 2);
    }

    TEST_CASE("text shadow: device scale maps instance rects into device pixels") {
        PrimitiveNode n = makeTextNode("AB");
        n.paint.editTextShadow()[0].present = true;
        n.paint.editTextShadow()[0].offsetX = 4.0f;
        n.paint.editTextShadow()[0].offsetY = 0.0f;
        n.paint.editTextShadow()[0].blur = 24.0f;
        n.paint.editTextShadow()[0].a = 0.6f;

        FixedGlyphSource glyphs;
        DrawList unscaled;
        unscaled.build(&n, nullResolver, &glyphs, 1.0f, 1.0f);
        DrawList scaled;
        scaled.build(&n, nullResolver, &glyphs, 2.0f, 2.0f);

        const std::vector<size_t> a = kindIndices(unscaled, DrawKind::TextShadow);
        const std::vector<size_t> b = kindIndices(scaled, DrawKind::TextShadow);
        REQUIRE(a.size() == 1);
        REQUIRE(b.size() == 1);

        const Box one = instanceBounds(unscaled, unscaled.commands()[a[0]]);
        const Box two = instanceBounds(scaled, scaled.commands()[b[0]]);

        CHECK(one.x0 == doctest::Approx(two.x0));
        const auto &u = unscaled.texts()[unscaled.commands()[a[0]].instanceFirst];
        const auto &s2 = scaled.texts()[scaled.commands()[b[0]].instanceFirst];
        CHECK(s2.w == doctest::Approx(u.w / 2.0f));
        CHECK(two.x1 > two.x0);
        CHECK(unscaled.commands()[a[0]].shadowBlur == doctest::Approx(24.0f));
        CHECK(scaled.commands()[b[0]].shadowBlur == doctest::Approx(24.0f));
    }

    TEST_CASE("text shadow: the inline blur copy carries each shadow command's blur") {
        PrimitiveNode n = makeTextNode("AB");
        n.paint.editTextShadow()[0].present = true;
        n.paint.editTextShadow()[0].blur = 12.0f;
        n.paint.editTextShadow()[0].a = 1.0f;

        FixedGlyphSource glyphs;
        DrawList list;
        list.build(&n, nullResolver, &glyphs);

        std::vector<TextInstance> texts;
        creact::textsWithInlineShadowBlur(list, texts);
        REQUIRE(texts.size() == 4);
        CHECK(texts[0].blur == doctest::Approx(12.0f));
        CHECK(texts[1].blur == doctest::Approx(12.0f));
        CHECK(texts[2].blur == doctest::Approx(0.0f));
        CHECK(texts[3].blur == doctest::Approx(0.0f));
    }

    TEST_CASE("text shadow: a shadow that reaches the viewport keeps its offscreen text node painted") {
        PrimitiveNode parent;
        parent.type = PrimitiveType::Box;
        parent.layout.w = 200;
        parent.layout.h = 100;
        parent.paint.opacity = 1;

        PrimitiveNode text = makeTextNode("A");
        text.layout.x = -150;
        text.paint.editTextShadow()[0].present = true;
        text.paint.editTextShadow()[0].offsetX = 200.0f;
        text.paint.editTextShadow()[0].blur = 24.0f;
        text.paint.editTextShadow()[0].a = 1.0f;
        text.parent = &parent;
        parent.children.push_back(&text);

        FixedGlyphSource glyphs;
        DrawList list;
        list.setViewport(200.0f, 100.0f);
        list.build(&parent, nullResolver, &glyphs);

        const std::vector<size_t> shadows = kindIndices(list, DrawKind::TextShadow);
        REQUIRE(shadows.size() == 1);
        CHECK(instanceBounds(list, list.commands()[shadows[0]]).x0 > 0.0f);
    }
}
