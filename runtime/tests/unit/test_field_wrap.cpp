#include <doctest/doctest.h>

#include "compositing_fixtures.h"
#include "field_area_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "text_edit/field_layout.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    namespace {
        DrawList build(PrimitiveNode &n) {
            InkedGlyphs glyphs;
            DrawList list;
            list.build(&n, nullResolver, &glyphs, 1.0f);

            return list;
        }
    }

    TEST_CASE("field wrap: a long line wraps before the word that overflows, its space hanging above") {
        TextArea a("hello world foo");
        const FieldLayout layout(a.n, &a.glyphs);
        CHECK(layout.wraps());
        REQUIRE(layout.lineCount() == 2);
        CHECK(layout.line(0).begin == 0);
        CHECK(layout.line(0).end == 6);
        CHECK(layout.softBreak(0));
        CHECK(layout.line(1).begin == 6);
        CHECK(layout.line(1).end == 15);
        CHECK_FALSE(layout.softBreak(1));
        CHECK(layout.lineVisualEnd(0) == 5);
        CHECK(layout.lineWidth(0) == doctest::Approx(40.0f));
    }

    TEST_CASE("field wrap: a word wider than the field breaks inside, hard newlines still break") {
        TextArea a("abcdefghijklmnop\nxy");
        const FieldLayout layout(a.n, &a.glyphs);
        REQUIRE(layout.lineCount() == 3);
        CHECK(layout.line(0).end == 10);
        CHECK(layout.softBreak(0));
        CHECK(layout.line(1).begin == 10);
        CHECK(layout.line(1).end == 16);
        CHECK_FALSE(layout.softBreak(1));
        CHECK(layout.line(2).begin == 17);
        CHECK(layout.textHeight() == doctest::Approx(48.0f));
    }

    TEST_CASE("field wrap: wrap=\"off\" and single-line fields keep one line per paragraph") {
        TextArea off("hello world foo");
        off.n.props.set("wrap", std::string("off"));
        const FieldLayout layout(off.n, &off.glyphs);
        CHECK_FALSE(layout.wraps());
        CHECK(layout.lineCount() == 1);

        TextArea single("hello world foo");
        single.n.editInput().multiline = false;
        CHECK(FieldLayout(single.n, &single.glyphs).lineCount() == 1);

        off.caret(15);
        FieldLayout(off.n, &off.glyphs).scrollToCaret(off.n.editInput().edit);
        CHECK(off.n.editInput().edit.scrollX > 0.0f);
    }

    TEST_CASE("field wrap: a caret at a soft break is at the next line's start, upstream at the line's end") {
        TextArea a("abcdefghijklmnop");
        a.caret(10);
        CHECK(a.caretLine() == 1);
        CHECK(a.caretX() == doctest::Approx(0.0f));
        a.caret(10, true);
        CHECK(a.caretLine() == 0);
        CHECK(a.caretX() == doctest::Approx(80.0f - kCaretRoom));

        TextArea w("hello world foo");
        w.caret(6);
        CHECK(w.caretLine() == 1);
        CHECK(w.caretX() == doctest::Approx(0.0f));
    }

    TEST_CASE("field wrap: scrolling follows the caret's visual line and never scrolls sideways") {
        TextArea a("abcdefghij klmnopqrst uvwxyzabcd efghijklmn", 80.0f, 32.0f);
        a.caret(a.n.paint.textValue.size());
        const FieldLayout layout(a.n, &a.glyphs);
        REQUIRE(layout.lineCount() == 4);
        layout.scrollToCaret(a.n.editInput().edit);
        CHECK(a.n.editInput().edit.scrollX == 0.0f);
        CHECK(a.n.editInput().edit.scrollY == doctest::Approx(32.0f));
    }

    TEST_CASE("field wrap: a selection across a soft break paints per visual line without a newline tail") {
        TextArea a("hello world foo");
        a.n.layout.x = 10.0f;
        a.n.paint.textColor = {1, 1, 1, 1};
        a.n.editInput().edit.focused = true;
        a.n.editInput().edit.anchor = 3;
        a.n.editInput().edit.focus = 8;
        const DrawList list = build(a.n);
        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[0].x == doctest::Approx(10.0f + 24.0f));
        CHECK(list.boxes()[0].w == doctest::Approx(24.0f));
        CHECK(list.boxes()[1].x == doctest::Approx(10.0f));
        CHECK(list.boxes()[1].w == doctest::Approx(16.0f));
        CHECK(list.boxes()[1].y == doctest::Approx(16.0f));
    }

    TEST_CASE("field wrap: the caret draws at the end of the line above when upstream") {
        TextArea a("abcdefghijklmnop");
        a.n.paint.textColor = {1, 1, 1, 1};
        a.n.editInput().edit.focused = true;
        a.caret(4);
        a.key("End");
        const DrawList list = build(a.n);
        REQUIRE_FALSE(list.boxes().empty());
        const BoxInstance &caret = list.boxes().back();
        CHECK(caret.y == doctest::Approx(0.0f));
        CHECK(caret.x > 70.0f);
    }
}
