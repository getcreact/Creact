#include <doctest/doctest.h>

#include "text_engine_fixture.h"

#include "layout/text_layout.h"
#include "layout/text_run_metrics.h"
#include "layout/text_style_of.h"

#include <span>
#include <string>

namespace creact::test {
    namespace {

        class BatchCountingGlyphs final : public MeasureGlyphSource {
        public:
            int batches = 0;
            size_t batchedGlyphs = 0;
            int singleLookups = 0;

            GlyphMetrics glyphMetrics(void *, float size, int, uint32_t) override {
                ++singleLookups;
                GlyphMetrics g;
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

            float kerning(void *, float, uint32_t, uint32_t) override {
                ++singleLookups;

                return 0.0f;
            }

            void glyphAdvances(void *, float size, int, std::span<const uint32_t> cps,
                               std::span<GlyphAdvance> out) override {
                ++batches;
                batchedGlyphs += cps.size();
                for (GlyphAdvance &g: out) g = GlyphAdvance{true, size * 0.5f, 0.0f};
            }
        };
    }

    TEST_CASE("text engine: the prepared stage is cached until an input changes") {
        TextEngine e;
        const TextStyle style = baseStyle();
        e.run("a b", style);
        e.cache.result.display = "kept";
        CHECK(e.run("a b", style).display == "kept");
        CHECK(e.run("a b", style, 15.0f).display == "kept");
        CHECK(e.run("a b", style, 15.0f).lines.size() == 2);

        CHECK(e.run("abd", style).display == "abd");

        e.cache.result.display = "kept";
        TextStyle spaced = style;
        spaced.letterSpacing = 1.0f;
        CHECK(e.run("abd", spaced).display == "abd");

        e.cache.result.display = "kept";
        KerningGlyphs other;
        CHECK(layoutText(&other, "abd", spaced, -1.0f, e.cache).display == "abd");

        e.cache.result.display = "kept";
        int font = 0;
        other.handle = &font;
        CHECK(layoutText(&other, "abd", spaced, -1.0f, e.cache).display == "abd");
    }

    TEST_CASE("text engine: tab width is measured once with the prepared stage") {
        TextEngine e;
        TextStyle style = baseStyle();
        style.tabSize = 4.0f;
        style.letterSpacing = 1.0f;
        CHECK(e.run("a", style).tabWidth == doctest::Approx(44));

        style.tabSizePx = true;
        style.tabSize = 30.0f;
        CHECK(e.run("a", style).tabWidth == doctest::Approx(30));
    }

    TEST_CASE("text engine: break opportunities are only marked when the text can wrap") {
        TextEngine e;
        TextStyle style = baseStyle();
        CHECK(has(e.run("a b", style).chars[1].flags, CharFlags::BreakAfter));

        style.whiteSpace = WhiteSpaceMode::NoWrap;
        CHECK_FALSE(has(e.run("a b", style).chars[1].flags, CharFlags::BreakAfter));

        style.whiteSpace = WhiteSpaceMode::Pre;
        CHECK_FALSE(has(e.run("a b", style).chars[1].flags, CharFlags::BreakAfter));
    }

    TEST_CASE("text engine: kerning stays within a run and stops at a line break") {
        TextEngine e;
        TextStyle style = baseStyle();
        style.runs = {runOf(20.0f), runOf(40.0f)};
        style.segments = {{2, 0}, {4, 1}};
        const TextLayoutResult &r = e.run("aaBB", style);
        REQUIRE(r.chars.size() == 4);
        CHECK(r.chars[0].advance == doctest::Approx(9));
        CHECK(r.chars[1].advance == doctest::Approx(10));
        CHECK(r.chars[2].advance == doctest::Approx(19));
        CHECK(r.chars[3].advance == doctest::Approx(20));

        TextEngine plain;
        TextStyle field = baseStyle();
        field.plain = true;
        CHECK(plain.run("ab", field).chars[0].advance == doctest::Approx(9));
        CHECK(plain.run("a\nb", field).chars[0].advance == doctest::Approx(10));
    }

    TEST_CASE("text engine: each run's advances and kerning come from one batched glyph lookup") {
        BatchCountingGlyphs glyphs;
        TextLayoutCache cache;
        TextStyle style = baseStyle();
        style.runs = {runOf(20.0f), runOf(40.0f)};
        style.segments = {{2, 0}, {4, 1}, {6, 0}};
        const TextLayoutResult &r = layoutText(&glyphs, "aaBB c", style, -1.0f, cache);
        REQUIRE(r.chars.size() == 6);
        CHECK(glyphs.batches == 3);
        CHECK(glyphs.batchedGlyphs == 6);
        CHECK(glyphs.singleLookups == 3);
        CHECK(r.chars[2].advance == doctest::Approx(20));
    }

    TEST_CASE("text engine: word-spacing only widens word separators") {
        TextEngine e;
        TextStyle style = baseStyle();
        style.wordSpacing = 3.0f;
        const TextLayoutResult &r = e.run("a b", style);
        CHECK(r.chars[0].advance == doctest::Approx(10));
        CHECK(r.chars[1].advance == doctest::Approx(13));
        CHECK(r.chars[2].advance == doctest::Approx(10));
    }

    TEST_CASE("text engine: without a glyph source sizes are guessed from the font size") {
        TextLayoutCache cache;
        TextStyle style = baseStyle();
        CHECK(layoutText(nullptr, "a", style, -1.0f, cache).chars[0].advance == doctest::Approx(13.4));

        style.weight = 700;
        CHECK(layoutText(nullptr, "a", style, -1.0f, cache).chars[0].advance == doctest::Approx(15.4));

        const LineMetrics m = textLineMetrics(nullptr, style);
        CHECK(m.ascent == doctest::Approx(16));
        CHECK(m.descent == doctest::Approx(4));
        CHECK(m.lineGap == doctest::Approx(4));
    }

    TEST_CASE("text engine: collapsing and capitalizing work across run boundaries") {
        TextEngine e;
        TextStyle style = baseStyle();
        style.runs = {runOf(20.0f), runOf(20.0f)};
        style.segments = {{2, 0}, {4, 1}};
        const TextLayoutResult &r = e.run("a  b", style);
        CHECK(r.display == "a b");
        REQUIRE(r.chars.size() == 3);
        CHECK(r.chars[1].run == 0);
        CHECK(r.chars[2].run == 1);

        style.runs[0].transform = TextTransformMode::Capitalize;
        style.runs[1].transform = TextTransformMode::Capitalize;
        style.segments = {{2, 0}, {11, 1}};
        CHECK(e.run("hello world", style).display == "Hello World");
        style.segments = {{3, 0}, {11, 1}};
        CHECK(e.run("hello world", style).display == "Hello World");
    }

    TEST_CASE("text engine: flag pairs and joiner sequences form clusters") {
        TextEngine e;
        const TextLayoutResult &flags = e.run("\xF0\x9F\x87\xA9\xF0\x9F\x87\xAA\xF0\x9F\x87\xAB\xF0\x9F\x87\xB7",
                                              baseStyle());
        REQUIRE(flags.chars.size() == 4);
        CHECK_FALSE(has(flags.chars[0].flags, CharFlags::Cluster));
        CHECK(has(flags.chars[1].flags, CharFlags::Cluster));
        CHECK_FALSE(has(flags.chars[2].flags, CharFlags::Cluster));
        CHECK(has(flags.chars[3].flags, CharFlags::Cluster));

        TextEngine joined;
        const TextLayoutResult &family = joined.run("\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9", baseStyle());
        REQUIRE(family.chars.size() == 3);
        CHECK_FALSE(has(family.chars[0].flags, CharFlags::Cluster));
        CHECK(has(family.chars[2].flags, CharFlags::Cluster));
    }

    TEST_CASE("text engine: a joiner or a mark never clusters across a line break") {
        TextEngine e;
        TextStyle style = baseStyle();
        style.whiteSpace = WhiteSpaceMode::Pre;
        const TextLayoutResult &r = e.run("a\xE2\x80\x8D\n\xCC\x81"
                                          "b",
                                          style);
        REQUIRE(r.chars.size() == 5);
        CHECK(has(r.chars[1].flags, CharFlags::Cluster));
        CHECK_FALSE(has(r.chars[2].flags, CharFlags::Cluster));
        CHECK_FALSE(has(r.chars[3].flags, CharFlags::Cluster));
    }
}
