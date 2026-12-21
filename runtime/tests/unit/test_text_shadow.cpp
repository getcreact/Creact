#include <doctest/doctest.h>

#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/primitive_node.h"

#include <vector>

namespace creact::test {
    TEST_CASE("text shadow: one shadow draws every glyph twice, shadow first") {
        PrimitiveNode n = makeTextNode("AB");
        n.paint.editTextShadow()[0].present = true;
        n.paint.editTextShadow()[0].offsetX = 0;
        n.paint.editTextShadow()[0].offsetY = 0;
        n.paint.editTextShadow()[0].blur = 18.0f;
        n.paint.editTextShadow()[0].r = 0.55f * 0.55f;
        n.paint.editTextShadow()[0].g = 0.40f * 0.55f;
        n.paint.editTextShadow()[0].b = 0.10f * 0.55f;
        n.paint.editTextShadow()[0].a = 0.55f;

        FixedGlyphSource glyphs;
        DrawList list;
        list.build(&n, nullResolver, &glyphs);

        REQUIRE(list.texts().size() == 4);

        const TextInstance &shadow0 = list.texts()[0];
        const TextInstance &shadow1 = list.texts()[1];
        const TextInstance &body0 = list.texts()[2];
        const TextInstance &body1 = list.texts()[3];

        CHECK(shadow0.blur == doctest::Approx(0.0f));
        CHECK(shadow1.blur == doctest::Approx(0.0f));
        CHECK(body0.blur == doctest::Approx(0.0f));
        CHECK(body1.blur == doctest::Approx(0.0f));

        CHECK(shadow0.a == doctest::Approx(0.55f));
        CHECK(body0.a == doctest::Approx(1.0f));

        CHECK(shadow0.x == doctest::Approx(body0.x));
        CHECK(shadow0.y == doctest::Approx(body0.y));
        CHECK(shadow0.w == doctest::Approx(body0.w));
        CHECK(shadow0.h == doctest::Approx(body0.h));

        const auto &cmds = list.commands();
        REQUIRE(cmds.size() >= 2);
        bool sawShadowCmd = false;
        bool sawBodyCmd = false;
        for (const auto &c: cmds) {
            if (c.kind == DrawKind::TextShadow) {
                sawShadowCmd = true;
                CHECK(c.shadowBlur == doctest::Approx(18.0f));
                CHECK(c.instanceCount == 2);
            } else if (c.kind == DrawKind::Text) {
                sawBodyCmd = true;
                CHECK(c.shadowBlur == doctest::Approx(0.0f));
                CHECK(c.instanceCount == 2);
            }
        }
        CHECK(sawShadowCmd);
        CHECK(sawBodyCmd);
    }

    TEST_CASE("text shadow: without a shadow every glyph draws once") {
        PrimitiveNode n = makeTextNode("AB");
        FixedGlyphSource glyphs;
        DrawList list;
        list.build(&n, nullResolver, &glyphs);
        CHECK(list.texts().size() == 2);
        for (const auto &t: list.texts()) {
            CHECK(t.blur == doctest::Approx(0.0f));
        }
    }

    TEST_CASE("text shadow: three stacked shadows draw the glyph four times, the last shadow first") {
        PrimitiveNode n = makeTextNode("A");
        for (int i = 0; i < 3; ++i) {
            n.paint.editTextShadow()[i].present = true;
            n.paint.editTextShadow()[i].offsetY = float(i + 1);
            n.paint.editTextShadow()[i].blur = float((i + 1) * 4);
            n.paint.editTextShadow()[i].a = 0.5f;
        }

        FixedGlyphSource glyphs;
        DrawList list;
        list.build(&n, nullResolver, &glyphs);

        REQUIRE(list.texts().size() == 4);
        CHECK(list.texts()[0].blur == doctest::Approx(0.0f));
        CHECK(list.texts()[1].blur == doctest::Approx(0.0f));
        CHECK(list.texts()[2].blur == doctest::Approx(0.0f));
        CHECK(list.texts()[3].blur == doctest::Approx(0.0f));

        const auto &cmds = list.commands();
        std::vector<float> shadowBlurs;
        bool sawBody = false;
        for (const auto &c: cmds) {
            if (c.kind == DrawKind::TextShadow) shadowBlurs.push_back(c.shadowBlur);
            else if (c.kind == DrawKind::Text) sawBody = true;
        }
        REQUIRE(shadowBlurs.size() == 3);
        CHECK(shadowBlurs[0] == doctest::Approx(12.0f));
        CHECK(shadowBlurs[1] == doctest::Approx(8.0f));
        CHECK(shadowBlurs[2] == doctest::Approx(4.0f));
        CHECK(sawBody);
    }

    TEST_CASE("text shadow: a shadow command's instances are the glyph rects plus the offset") {
        PrimitiveNode n = makeTextNode("AB");
        n.paint.editTextShadow()[0].present = true;
        n.paint.editTextShadow()[0].offsetX = 6.0f;
        n.paint.editTextShadow()[0].offsetY = -3.0f;
        n.paint.editTextShadow()[0].blur = 24.0f;
        n.paint.editTextShadow()[0].a = 0.8f;

        FixedGlyphSource glyphs;
        DrawList list;
        list.build(&n, nullResolver, &glyphs);

        const auto &cmds = list.commands();
        const std::vector<size_t> shadows = kindIndices(list, DrawKind::TextShadow);
        const std::vector<size_t> bodies = kindIndices(list, DrawKind::Text);
        REQUIRE(shadows.size() == 1);
        REQUIRE(bodies.size() == 1);

        const Box shadowBox = instanceBounds(list, cmds[shadows[0]]);
        const Box bodyBox = instanceBounds(list, cmds[bodies[0]]);

        CHECK(shadowBox.x0 == doctest::Approx(bodyBox.x0 + 6.0f));
        CHECK(shadowBox.x1 == doctest::Approx(bodyBox.x1 + 6.0f));
        CHECK(shadowBox.y0 == doctest::Approx(bodyBox.y0 - 3.0f));
        CHECK(shadowBox.y1 == doctest::Approx(bodyBox.y1 - 3.0f));

        const DrawCmd &shadow = cmds[shadows[0]];
        for (size_t i = shadow.instanceFirst; i < shadow.instanceFirst + shadow.instanceCount; ++i) {
            CHECK(list.texts()[i].blur == doctest::Approx(0.0f));
        }
    }
}
