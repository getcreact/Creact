#include <doctest/doctest.h>

#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/text_decorations.h"

namespace creact::test {
    TEST_CASE("text draw: decorations draw as boxes under and over the glyph run") {
        FixedGlyphSource glyphs;
        PrimitiveNode text = makeTextNode("AB");
        text.paint.text.appliedCount = 2;
        text.paint.text.editApplied()[0].lines = DecorationLines::Underline;
        text.paint.text.editApplied()[0].color = Color{1, 0, 0, 1};
        text.paint.text.editApplied()[1].lines = DecorationLines::LineThrough;
        text.paint.text.editApplied()[1].color = Color{0, 1, 0, 1};
        DrawList list;
        list.build(&text, nullResolver, &glyphs, 1.0f);

        const auto &cmds = list.commands();
        REQUIRE(cmds.size() == 3);
        CHECK(cmds[0].kind == DrawKind::Box);
        CHECK(cmds[1].kind == DrawKind::Text);
        CHECK(cmds[2].kind == DrawKind::Box);
        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[0].w == doctest::Approx(16.0f));
        CHECK(list.boxes()[0].fillR == doctest::Approx(1.0f));
        CHECK(list.boxes()[1].fillG == doctest::Approx(1.0f));
        CHECK(list.boxes()[1].y < list.boxes()[0].y);
    }

    TEST_CASE("text draw: wrapped lines each get their own decoration") {
        FixedGlyphSource glyphs;
        PrimitiveNode text = makeTextNode("aaaa bbbb cccc");
        text.layout.w = 40;
        text.paint.text.appliedCount = 1;
        text.paint.text.editApplied()[0].lines = DecorationLines::Underline;
        text.paint.text.editApplied()[0].color = Color{1, 1, 1, 1};
        DrawList list;
        list.build(&text, nullResolver, &glyphs, 1.0f);

        REQUIRE(list.boxes().size() == 3);
        for (const auto &b: list.boxes()) CHECK(b.w == doctest::Approx(32.0f));
        CHECK(list.boxes()[1].y > list.boxes()[0].y);
    }

    TEST_CASE("text draw: justify widens word gaps on all but the last line") {
        FixedGlyphSource glyphs;
        PrimitiveNode text = makeTextNode("aa bb cc dd");
        text.layout.w = 60;
        text.paint.textAlign = TextAlign::Justify;
        DrawList list;
        list.build(&text, nullResolver, &glyphs, 1.0f);

        REQUIRE(list.texts().size() == 10);
        CHECK(list.texts()[3].x == doctest::Approx(44.0f));
        CHECK(list.texts()[8].x == doctest::Approx(24.0f));
    }

    TEST_CASE("text draw: a clamped paragraph ends in an ellipsis glyph") {
        FixedGlyphSource glyphs;
        PrimitiveNode text = makeTextNode("aaaa bbbb cccc dddd");
        text.layout.w = 40;
        text.paint.text.lineClamp = 2;
        DrawList list;
        list.build(&text, nullResolver, &glyphs, 1.0f);

        CHECK(list.texts().size() == 9);
    }

    TEST_CASE("text draw: caret-color paints the caret, auto falls back to the text colour") {
        HalfEmGlyphs glyphs;
        PrimitiveNode input;
        input.type = PrimitiveType::TextInput;
        input.layout.w = 200;
        input.layout.h = 30;
        input.paint.textValue = "ab";
        input.editInput().caretPos = 2;
        input.editInput().focused = true;
        input.paint.textColor = Color{1, 1, 1, 1};
        input.paint.text.caretColorSet = true;
        input.paint.text.caretColor = Color{1, 0, 0, 1};
        DrawList list;
        list.build(&input, nullResolver, &glyphs, 1.0f);
        REQUIRE_FALSE(list.boxes().empty());
        CHECK(list.boxes().back().fillG == doctest::Approx(0.0f));
        CHECK(list.boxes().back().fillR == doctest::Approx(1.0f));
    }
}
