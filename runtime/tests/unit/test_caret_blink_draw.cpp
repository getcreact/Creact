#include <doctest/doctest.h>

#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/primitive_node.h"

#include <cstddef>

namespace creact::test {
    namespace {
        PrimitiveNode focusedField(const char *value, int caret) {
            PrimitiveNode n;
            n.type = PrimitiveType::TextInput;
            n.layout.x = 10;
            n.layout.w = 200;
            n.layout.h = 30;
            n.paint.textValue = value;
            n.editInput().caretPos = caret;
            n.paint.fontSize = 16;
            n.editInput().focused = true;
            n.paint.textColor = {1, 1, 1, 1};

            return n;
        }

        const BoxInstance *caretOf(const DrawList &list) {
            return list.boxes().empty() ? nullptr : &list.boxes().back();
        }

        DrawList build(PrimitiveNode &n) {
            HalfEmGlyphs glyphs;
            DrawList list;
            list.build(&n, nullResolver, &glyphs, 1.0f);

            return list;
        }
    }

    TEST_CASE("caret blink draw: the hidden phase draws no caret") {
        PrimitiveNode n = focusedField("ab", 2);
        const size_t shown = build(n).boxes().size();
        n.editInput().caretVisible = false;
        CHECK(build(n).boxes().size() == shown - 1);
    }

    TEST_CASE("caret blink draw: the caret spans the glyph box and leaves a pixel after the last glyph") {
        PrimitiveNode n = focusedField("ab", 2);
        const DrawList list = build(n);
        const BoxInstance *caret = caretOf(list);
        REQUIRE(caret);

        CHECK(caret->x == doctest::Approx(10.0f + 16.0f + 1.0f));
        CHECK(caret->w == doctest::Approx(1.0f));
        CHECK(caret->y == doctest::Approx(7.0f));
        CHECK(caret->h == doctest::Approx(16.0f));

        PrimitiveNode empty = focusedField("", 0);
        const DrawList atStart = build(empty);
        REQUIRE(caretOf(atStart));
        CHECK(caretOf(atStart)->x == doctest::Approx(10.0f));
    }

    TEST_CASE("caret blink draw: with a line height the line box is centered and the caret spans its glyphs") {
        PrimitiveNode n = focusedField("ab", 2);
        n.paint.lineHeightUnit = creact::LineHeightUnit::Px;
        n.paint.lineHeightValue = 24.0f;
        const DrawList list = build(n);
        const BoxInstance *caret = caretOf(list);
        REQUIRE(caret);

        CHECK(caret->y == doctest::Approx(7.0f));
        CHECK(caret->h == doctest::Approx(16.0f));
    }
}
