#include <doctest/doctest.h>

#include "text_input_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"

#include <string>

namespace creact::test {
    namespace {
        class CountingInk final : public GlyphSource {
        public:
            int lookups = 0;

            void *findFont(const std::string &, int) override { return nullptr; }

            Glyph glyph(void *, float size, int, uint32_t, int) override {
                ++lookups;
                Glyph g;
                g.valid = true;
                g.advance = size * 0.5f;

                return g;
            }

            LineMetrics lineMetrics(void *, float size) override {
                LineMetrics m;
                m.ascent = size * 0.8f;
                m.descent = size * 0.2f;

                return m;
            }
        };
    }

    TEST_CASE("text input draw: a multi-line field is top-aligned and draws each line under the last") {
        PrimitiveNode n = inputField("ab\ncd", 200.0f, 100.0f);
        n.editInput().multiline = true;
        n.layout.padT = 4.0f;
        n.editInput().edit.anchor = n.editInput().edit.focus = 5;
        const DrawList list = buildInput(n);
        REQUIRE(list.texts().size() == 4);
        CHECK(list.texts()[2].y > list.texts()[0].y);
        CHECK(list.texts()[2].y - list.texts()[0].y == doctest::Approx(16.0f));
        REQUIRE_FALSE(list.boxes().empty());
        const BoxInstance &caret = list.boxes().back();
        CHECK(caret.y == doctest::Approx(4.0f + 16.0f));
        CHECK(caret.x == doctest::Approx(10.0f + 16.0f + 1.0f));
    }

    TEST_CASE("text input draw: a multi-line placeholder starts at the top, a single-line one is centered") {
        PrimitiveNode multi = inputField("", 200.0f, 100.0f);
        multi.editInput().multiline = true;
        multi.editInput().placeholder = "Description";
        multi.editInput().edit.focused = false;
        const DrawList top = buildInput(multi);
        REQUIRE_FALSE(top.texts().empty());

        PrimitiveNode single = inputField("", 200.0f, 100.0f);
        single.editInput().placeholder = "Description";
        single.editInput().edit.focused = false;
        const DrawList centered = buildInput(single);
        REQUIRE_FALSE(centered.texts().empty());
        CHECK(centered.texts()[0].y - top.texts()[0].y == doctest::Approx((100.0f - 16.0f) * 0.5f));
    }

    TEST_CASE("text input draw: a selection across lines paints a highlight per line, including the newline") {
        PrimitiveNode n = inputField("ab\ncd", 200.0f, 100.0f);
        n.editInput().multiline = true;
        n.editInput().edit.anchor = 1;
        n.editInput().edit.focus = 4;
        const DrawList list = buildInput(n);
        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[0].w == doctest::Approx(8.0f + 16.0f * 0.25f));
        CHECK(list.boxes()[0].h == doctest::Approx(16.0f));
        CHECK(list.boxes()[1].x == doctest::Approx(10.0f));
        CHECK(list.boxes()[1].w == doctest::Approx(8.0f));
        CHECK(list.boxes()[1].y == doctest::Approx(16.0f));
    }

    TEST_CASE("text input draw: a multi-line field taller than its box is clipped too") {
        PrimitiveNode n = inputField("1\n2\n3\n4\n5\n6", 200.0f, 40.0f);
        n.editInput().multiline = true;
        n.editInput().edit.focused = false;
        CHECK(clipCount(buildInput(n)) == 1);
    }

    TEST_CASE("text input draw: two fields drawn in turn keep their own line layouts") {
        PrimitiveNode first = inputField("one\ntwo", 200.0f, 100.0f);
        PrimitiveNode second = inputField("three\nfour", 200.0f, 100.0f);
        first.editInput().multiline = true;
        second.editInput().multiline = true;
        CountingInk glyphs;
        DrawList list;
        const auto lookupsToDraw = [&](PrimitiveNode &n) {
            const int before = glyphs.lookups;
            list.build(&n, nullResolver, &glyphs, 1.0f);

            return glyphs.lookups - before;
        };

        const int firstDraw = lookupsToDraw(first);
        lookupsToDraw(second);
        const int redraw = lookupsToDraw(first);
        lookupsToDraw(second);

        CHECK(redraw < firstDraw);
        REQUIRE(first.input().visibleLines.size() == 2);
        CHECK(first.input().visibleLines[1].source == "two");
    }
}
