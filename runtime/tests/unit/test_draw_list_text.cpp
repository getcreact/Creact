#include <doctest/doctest.h>

#include "compositing_fixtures.h"
#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"

namespace creact::test {
    namespace {
        PrimitiveNode *focusedInput(NodeTree &t, const char *text, int caret, float fontSize) {
            PrimitiveNode *n = t.make(PrimitiveType::TextInput, 10, 0, 200, 30);
            n->paint.textValue = text;
            n->editInput().caretPos = caret;
            n->paint.fontSize = fontSize;
            n->editInput().focused = true;
            n->paint.textColor = {1.0f, 1.0f, 1.0f, 1.0f};

            return n;
        }

        const BoxInstance &caretBox(const DrawList &list) {
            return list.boxes().back();
        }
    }

    TEST_CASE("draw list text: the caret counts a 4-byte character as two UTF-16 units") {
        NodeTree t;
        PrimitiveNode *input = focusedInput(t,
                                            "a\xF0\x9F\x98\x80"
                                            "b",
                                            3, 16.0f);

        HalfEmGlyphs glyphs;
        DrawList list;
        list.build(input, nullResolver, &glyphs, 1.0f);

        REQUIRE_FALSE(list.boxes().empty());
        CHECK(caretBox(list).x == doctest::Approx(10.0f + 2.0f * 8.0f + 1.0f));
    }

    TEST_CASE("draw list text: the caret measures with the default font size when none is set") {
        NodeTree t;
        PrimitiveNode *input = focusedInput(t, "ab", 2, 0.0f);

        HalfEmGlyphs glyphs;
        DrawList list;
        list.build(input, nullResolver, &glyphs, 1.0f);

        REQUIRE_FALSE(list.boxes().empty());
        CHECK(caretBox(list).x == doctest::Approx(10.0f + 2.0f * 8.0f + 1.0f));
        CHECK(caretBox(list).h == doctest::Approx(16.0f));
    }

    TEST_CASE("draw list text: centering measures with the glyph source's default font when it resolves no family") {
        FixedGlyphSource glyphs;
        PrimitiveNode text = makeTextNode("AB");
        text.paint.text.whiteSpace = WhiteSpaceMode::NoWrap;
        text.paint.textAlign = creact::TextAlign::Center;
        DrawList list;
        list.build(&text, nullResolver, &glyphs, 1.0f);

        REQUIRE(list.texts().size() == 2);
        CHECK(list.texts()[0].x == doctest::Approx(42.0f));
    }
}
