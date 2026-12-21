#include <doctest/doctest.h>

#include "render/backend/draw/text_lines.h"

#include <cstdint>
#include <vector>

namespace creact::test {
    namespace {
        struct SeenPen {
            uint32_t cp;
            float x;
        };

        struct SeenGlyph {
            uint32_t cp;
            CharFlags flags;
            uint16_t run;
            float pen;
        };

        struct Built {
            TextLayoutResult result;
            TextLine line;

            Built &add(uint32_t cp, float advance, uint16_t run = 0, CharFlags flags = CharFlags::None) {
                const float x = result.chars.empty() ? 0.0f : result.chars.back().x + result.chars.back().advance;
                result.chars.push_back(TextChar{cp, 0, x, advance, flags, run});
                line.contentEnd = uint32_t(result.chars.size());
                line.last = line.contentEnd;

                return *this;
            }
        };

        std::vector<SeenPen> pensOf(const Built &b, const LinePlacement &place, float left = 0.0f) {
            std::vector<SeenPen> out;
            forEachPen(b.result, b.line, place, left,
                       [&](const TextChar &c, float pen) { out.push_back({c.cp, pen}); });

            return out;
        }

        struct Spans {
            std::vector<RunSpan> spans;
            std::vector<SeenGlyph> glyphs;
        };

        Spans spansOf(const Built &b, const LinePlacement &place) {
            Spans out;
            forEachRunSpan(
                b.result, b.line, place, 0.0f,
                [&](uint32_t cp, CharFlags flags, uint16_t run, float pen) {
                    out.glyphs.push_back({cp, flags, run, pen});
                },
                [&](const RunSpan &s) { out.spans.push_back(s); });

            return out;
        }

        void checkSpan(const RunSpan &s, uint16_t run, float x0, float x1) {
            CHECK(s.run == run);
            CHECK(s.x0 == doctest::Approx(x0));
            CHECK(s.x1 == doctest::Approx(x1));
        }
    }

    TEST_CASE("text lines: pens add the separator extra after word separators and the char extra after visible chars") {
        Built b;
        b.add('a', 10.0f)
            .add(' ', 5.0f, 0, CharFlags::WordSeparator)
            .add(0xAD, 0.0f, 0, CharFlags::Hidden)
            .add('b', 10.0f);
        b.add(' ', 5.0f);
        b.line.contentEnd = 4;
        const std::vector<SeenPen> pens = pensOf(b, LinePlacement{3.0f, 6.0f, 1.0f}, 100.0f);
        REQUIRE(pens.size() == 4);
        CHECK(pens[0].x == doctest::Approx(103.0f));
        CHECK(pens[1].x == doctest::Approx(114.0f));
        CHECK(pens[2].x == doctest::Approx(126.0f));
        CHECK(pens[3].x == doctest::Approx(126.0f));
        CHECK(pens[3].cp == 'b');
    }

    TEST_CASE("text lines: line marks put the hyphen then the ellipsis at the running end") {
        Built b;
        b.result.hyphenAdvance = 4.0f;
        b.result.ellipsisAdvance = 6.0f;
        b.line.hyphen = true;
        b.line.ellipsis = true;
        std::vector<SeenPen> marks;
        const float end = appendLineMarks(b.result, b.line, 50.0f,
                                          [&](uint32_t cp, float pen) { marks.push_back({cp, pen}); });
        CHECK(end == doctest::Approx(60.0f));
        REQUIRE(marks.size() == 2);
        CHECK(marks[0].cp == kHyphenCp);
        CHECK(marks[0].x == doctest::Approx(50.0f));
        CHECK(marks[1].cp == kEllipsisCp);
        CHECK(marks[1].x == doctest::Approx(54.0f));

        b.line.hyphen = false;
        b.line.ellipsis = false;
        CHECK(appendLineMarks(b.result, b.line, 50.0f, [](uint32_t, float) { FAIL("no mark expected"); }) ==
              doctest::Approx(50.0f));
    }

    TEST_CASE("text lines: each run change starts a run span and the marks join the last one") {
        Built b;
        b.add('a', 10.0f, 1).add('b', 10.0f, 2).add('c', 10.0f, 1);
        b.result.ellipsisAdvance = 6.0f;
        b.line.ellipsis = true;
        const Spans s = spansOf(b, LinePlacement{});
        REQUIRE(s.spans.size() == 3);
        checkSpan(s.spans[0], 1, 0.0f, 10.0f);
        checkSpan(s.spans[1], 2, 10.0f, 20.0f);
        checkSpan(s.spans[2], 1, 20.0f, 36.0f);
        REQUIRE(s.glyphs.size() == 4);
        CHECK(s.glyphs[3].cp == kEllipsisCp);
        CHECK(s.glyphs[3].flags == CharFlags::None);
        CHECK(s.glyphs[3].run == 1);
        CHECK(s.glyphs[3].pen == doctest::Approx(30.0f));
    }

    TEST_CASE("text lines: an empty line emits no run spans") {
        Built b;
        b.line.hyphen = true;
        const Spans s = spansOf(b, LinePlacement{});
        CHECK(s.spans.empty());
        CHECK(s.glyphs.empty());
    }

    TEST_CASE("text lines: on a justified line a run span reaches the next run's pen") {
        Built b;
        b.add('a', 10.0f, 1).add(' ', 5.0f, 0, CharFlags::WordSeparator).add('b', 10.0f, 2);
        const Spans s = spansOf(b, LinePlacement{0.0f, 6.0f, 0.0f});
        REQUIRE(s.spans.size() == 3);
        checkSpan(s.spans[0], 1, 0.0f, 10.0f);
        checkSpan(s.spans[1], 0, 10.0f, 21.0f);
        checkSpan(s.spans[2], 2, 21.0f, 31.0f);
    }
}
