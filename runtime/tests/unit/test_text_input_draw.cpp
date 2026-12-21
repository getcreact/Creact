#include <doctest/doctest.h>

#include "text_input_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "text_edit/field_layout.h"

namespace creact::test {
    TEST_CASE("text input draw: router focus alone draws the caret, no focus draws none") {
        PrimitiveNode n = inputField("ab");
        n.editInput().edit.anchor = n.editInput().edit.focus = 2;
        const DrawList focused = buildInput(n);
        REQUIRE_FALSE(focused.boxes().empty());
        CHECK(focused.boxes().back().x == doctest::Approx(10.0f + 16.0f + 1.0f));

        n.editInput().edit.focused = false;
        CHECK(buildInput(n).boxes().size() == focused.boxes().size() - 1);
    }

    TEST_CASE("text input draw: a selection paints one highlight behind the text and hides the caret") {
        PrimitiveNode n = inputField("hello");
        n.editInput().selectionColor = {0.0f, 0.0f, 1.0f, 0.5f};
        n.editInput().edit.anchor = 1;
        n.editInput().edit.focus = 4;
        const DrawList list = buildInput(n);
        REQUIRE(list.boxes().size() == 1);
        const BoxInstance &sel = list.boxes().front();
        CHECK(sel.x == doctest::Approx(10.0f + 8.0f));
        CHECK(sel.w == doctest::Approx(24.0f));
        CHECK(sel.y == doctest::Approx(7.0f));
        CHECK(sel.h == doctest::Approx(16.0f));
        CHECK(sel.fillB == doctest::Approx(0.5f));
        CHECK(sel.fillA == doctest::Approx(0.5f));
        CHECK(list.texts().size() == 5);

        n.editInput().edit.focused = false;
        CHECK(buildInput(n).boxes().empty());
    }

    TEST_CASE("text input draw: a secure field draws one bullet per character and selects over bullets") {
        PrimitiveNode n = inputField("a\xF0\x9F\x98\x80"
                                     "b");
        n.editInput().secure = true;
        n.editInput().edit.anchor = 0;
        n.editInput().edit.focus = 5;
        const DrawList list = buildInput(n);
        CHECK(list.texts().size() == 3);
        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes().front().w == doctest::Approx(16.0f));
    }

    TEST_CASE("text input draw: text wider than the field scrolls to the caret and is clipped") {
        PrimitiveNode n = inputField("0123456789abcdefghij", 80.0f);
        n.editInput().edit.anchor = n.editInput().edit.focus = 20;
        const DrawList list = buildInput(n);
        CHECK(n.editInput().edit.scrollX == doctest::Approx(160.0f + text_edit::kCaretRoom - 80.0f));
        CHECK(clipCount(list) == 1);
        REQUIRE_FALSE(list.boxes().empty());
        const BoxInstance &caret = list.boxes().back();
        CHECK(caret.x == doctest::Approx(10.0f + 160.0f - n.editInput().edit.scrollX + 1.0f));
        CHECK(caret.x <= 10.0f + 80.0f);

        PrimitiveNode fits = inputField("abc", 80.0f);
        CHECK(clipCount(buildInput(fits)) == 0);
    }

    TEST_CASE("text input draw: an unfocused field scrolls back to the start") {
        PrimitiveNode n = inputField("0123456789abcdefghij", 80.0f);
        n.editInput().edit.scrollX = 50.0f;
        n.editInput().edit.focused = false;
        buildInput(n);
        CHECK(n.editInput().edit.scrollX == 0.0f);
    }

    TEST_CASE("text input draw: text longer than the box is clipped to the padding box even when unfocused") {
        PrimitiveNode n = inputField("Courage Reborn Release Lists", 80.0f);
        n.editInput().edit.focused = false;
        n.paint.borderWidth = 2.0f;
        const DrawList list = buildInput(n);
        const DrawCmd *clip = nullptr;
        for (const DrawCmd &c: list.commands()) {
            if (c.kind == DrawKind::BeginClip) clip = &c;
        }

        REQUIRE(clip);
        CHECK(clip->clip.x == doctest::Approx(12.0f));
        CHECK(clip->clip.y == doctest::Approx(2.0f));
        CHECK(clip->clip.w == doctest::Approx(76.0f));
        CHECK(clip->clip.h == doctest::Approx(26.0f));
        CHECK(list.commands().back().kind == DrawKind::EndClip);
        REQUIRE_FALSE(list.texts().empty());
        CHECK(list.texts().front().x == doctest::Approx(10.0f));
        CHECK(n.editInput().edit.scrollX == 0.0f);
    }
}
