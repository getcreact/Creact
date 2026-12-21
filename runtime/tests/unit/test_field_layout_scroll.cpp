#include <doctest/doctest.h>

#include "text_field_fixture.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    TEST_CASE("field layout: scrolling keeps the caret in view and never past the text") {
        TextField f("0123456789abcdefghij", 80.0f);
        FieldLayout layout(f.n, &f.glyphs);
        f.caret(20);
        layout.scrollToCaret(f.n.editInput().edit);
        CHECK(f.n.editInput().edit.scrollX == doctest::Approx(160.0f + kCaretRoom - 80.0f));

        f.caret(15);
        layout.scrollToCaret(f.n.editInput().edit);
        CHECK(f.n.editInput().edit.scrollX == doctest::Approx(160.0f + kCaretRoom - 80.0f));

        f.caret(5);
        layout.scrollToCaret(f.n.editInput().edit);
        CHECK(f.n.editInput().edit.scrollX == doctest::Approx(40.0f));

        f.caret(0);
        layout.scrollToCaret(f.n.editInput().edit);
        CHECK(f.n.editInput().edit.scrollX == doctest::Approx(0.0f));

        TextField fits("abc", 80.0f);
        fits.caret(3);
        fits.n.editInput().edit.scrollX = 50.0f;
        FieldLayout(fits.n, &fits.glyphs).scrollToCaret(fits.n.editInput().edit);
        CHECK(fits.n.editInput().edit.scrollX == doctest::Approx(0.0f));
    }

    TEST_CASE("field layout: a scrolled field hit-tests in content space") {
        TextField f("0123456789abcdefghij", 80.0f);
        f.n.editInput().edit.scrollX = 40.0f;
        f.click(1.0f);
        CHECK(f.focus() == 5);
    }

    TEST_CASE("field layout: a multi-line field scrolls vertically to the caret's line") {
        TextField f("1\n2\n3\n4\n5\n6");
        f.multiline(48.0f);
        const FieldLayout layout(f.n, &f.glyphs);
        CHECK(layout.lineCount() == 6);
        f.caret(f.value().size());
        layout.scrollToCaret(f.n.editInput().edit);
        CHECK(f.n.editInput().edit.scrollY == doctest::Approx(6 * 16.0f - 48.0f));
        f.caret(0);
        layout.scrollToCaret(f.n.editInput().edit);
        CHECK(f.n.editInput().edit.scrollY == doctest::Approx(0.0f));
    }

    TEST_CASE("field layout: multi-line text starts at the top padding, single-line text is centered") {
        TextField multi("a\nb");
        multi.multiline(100.0f);
        multi.n.layout.padT = 6.0f;
        const FieldLayout top(multi.n, &multi.glyphs);
        CHECK(top.blockTop() == doctest::Approx(6.0f));
        CHECK(top.lineTop(1, 0.0f) == doctest::Approx(22.0f));

        TextField single("a", 200.0f, 100.0f);
        single.n.layout.padT = 6.0f;
        const FieldLayout centered(single.n, &single.glyphs);
        CHECK(centered.blockTop() == doctest::Approx(6.0f + (94.0f - 16.0f) * 0.5f));
    }
}
