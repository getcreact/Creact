#include <doctest/doctest.h>

#include "layout_fixture.h"
#include "text_draw_fixtures.h"

#include "layout/text_measure.h"
#include "layout/text_metrics.h"
#include "layout/text_run_metrics.h"
#include "layout/text_style_of.h"
#include "render/backend/draw/draw_list.h"

#include <yoga/Yoga.h>

#include <memory>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        class CountingGlyphs final : public GlyphSource {
        public:
            int metricLookups = 0;

            void *findFont(const std::string &, int) override { return nullptr; }

            Glyph glyph(void *, float size, int, uint32_t cp, int) override {
                const int ink = cp == ' ' ? 0 : int(size * 0.5f);
                Glyph g;
                g.valid = true;
                g.w = ink;
                g.h = ink;
                g.advance = size * 0.5f;

                return g;
            }

            GlyphMetrics glyphMetrics(void *font, float size, int weight, uint32_t cp) override {
                ++metricLookups;

                return glyph(font, size, weight, cp, 0);
            }

            LineMetrics lineMetrics(void *, float size) override {
                LineMetrics m;
                m.ascent = size * 0.8f;
                m.descent = size * 0.2f;

                return m;
            }
        };

        struct MeasureFixture {
            Layout &layout;
            CountingGlyphs glyphs;

            explicit MeasureFixture(Layout &target) : layout(target) { layout.setMeasureGlyphSource(&glyphs); }

            ~MeasureFixture() { layout.setMeasureGlyphSource(nullptr); }

            MeasureFixture(const MeasureFixture &) = delete;

            MeasureFixture &operator=(const MeasureFixture &) = delete;
        };

        const std::vector<TextInstance> &drawn(LayoutTree &t, MeasureFixture &f, DrawList &list) {
            list.build(t.root, nullResolver, &f.glyphs, 1.0f);

            return list.texts();
        }

        float plainBaseline(const PrimitiveNode &n) {
            return textBaselineInLine(n.paint, textLineMetrics(measureGlyphsOf(n), textStyleOf(n.paint)));
        }
    }

    TEST_CASE("text measure: the yoga measure mode constrains the text's own size") {
        LayoutTree t;
        MeasureFixture f(t.layout);
        PrimitiveNode *text = t.add(t.root, R"({"text":"aaaa bbbb","fontSize":10})", PrimitiveType::Text);
        t.settle();

        const YGSize natural = measureTextOrImage(text->yoga, 0.0f, YGMeasureModeUndefined, 0.0f,
                                                  YGMeasureModeUndefined);
        CHECK(natural.width == doctest::Approx(45.0f));
        CHECK(natural.height == doctest::Approx(10.0f));

        const YGSize exact = measureTextOrImage(text->yoga, 70.0f, YGMeasureModeExactly, 0.0f, YGMeasureModeUndefined);
        CHECK(exact.width == doctest::Approx(70.0f));
        CHECK(exact.height == doctest::Approx(10.0f));

        const YGSize wrapped = measureTextOrImage(text->yoga, 30.0f, YGMeasureModeAtMost, 0.0f, YGMeasureModeUndefined);
        CHECK(wrapped.width == doctest::Approx(20.0f));
        CHECK(wrapped.height == doctest::Approx(20.0f));

        const YGSize capped = measureTextOrImage(text->yoga, 30.0f, YGMeasureModeAtMost, 15.0f, YGMeasureModeAtMost);
        CHECK(capped.height == doctest::Approx(15.0f));
    }

    TEST_CASE("text measure: the baseline starts below the top padding and border") {
        LayoutTree t;
        MeasureFixture f(t.layout);
        PrimitiveNode *plain = t.add(t.root, R"({"text":"ab","fontSize":10})", PrimitiveType::Text);
        PrimitiveNode *boxed = t.add(t.root,
                                     R"({"text":"ab","fontSize":10,"paddingTop":6,"borderTopWidth":2,)"
                                     R"("borderStyle":"solid","lineHeight":2})",
                                     PrimitiveType::Text);
        t.settle();

        CHECK(textBaseline(plain->yoga, 100.0f, 10.0f) == doctest::Approx(8.0f));
        CHECK(textBaseline(boxed->yoga, 100.0f, 30.0f) == doctest::Approx(8.0f + plainBaseline(*boxed)));
        CHECK(plainBaseline(*boxed) == doctest::Approx(13.0f));
    }

    TEST_CASE("text measure: a text input's baseline is its first line's baseline") {
        LayoutTree t;
        MeasureFixture f(t.layout);
        PrimitiveNode *input = t.add(t.root, R"({"text":"ab","fontSize":16,"paddingTop":4})", PrimitiveType::TextInput);
        t.settle();

        CHECK(textBaseline(input->yoga, 100.0f, 24.0f) == doctest::Approx(4.0f + 12.8f));
    }

    TEST_CASE("text measure: a yoga node without a primitive measures nothing") {
        const std::unique_ptr<YGNode, decltype(&YGNodeFree)> bare{YGNodeNew(), &YGNodeFree};

        const YGSize size = measureTextOrImage(bare.get(), 50.0f, YGMeasureModeAtMost, 50.0f, YGMeasureModeAtMost);
        CHECK(size.width == doctest::Approx(0.0f));
        CHECK(size.height == doctest::Approx(0.0f));
        CHECK(textBaseline(bare.get(), 50.0f, 50.0f) == doctest::Approx(0.0f));
    }

    TEST_CASE("text measure: a baseline row lines up first baselines past padding, borders and inputs") {
        LayoutTree t;
        MeasureFixture f(t.layout);
        PrimitiveNode *row = t.add(t.root, R"({"display":"flex","flexDirection":"row","alignItems":"baseline"})");
        PrimitiveNode *plain = t.add(row, R"({"text":"ab","fontSize":10})", PrimitiveType::Text);
        PrimitiveNode *boxed = t.add(row,
                                     R"({"text":"ab","fontSize":10,"paddingTop":6,"borderTopWidth":2,)"
                                     R"("borderStyle":"solid"})",
                                     PrimitiveType::Text);
        PrimitiveNode *input = t.add(row, R"({"text":"ab","fontSize":10,"width":50})", PrimitiveType::TextInput);
        t.settle();

        CHECK(plain->layout.y - boxed->layout.y == doctest::Approx(8.0f));
        CHECK(input->layout.y == doctest::Approx(plain->layout.y));
    }

    TEST_CASE("text measure: drawing a laid out text node reuses the layout measured for it") {
        LayoutTree t;
        MeasureFixture f(t.layout);
        t.add(t.root, R"({"text":"one two three","fontSize":10})", PrimitiveType::Text);
        t.settle();
        const int measured = f.glyphs.metricLookups;
        REQUIRE(measured > 0);

        DrawList list;
        CHECK(drawn(t, f, list).size() == 11);
        CHECK(f.glyphs.metricLookups == measured);
    }

    TEST_CASE("text measure: a drawn text node follows later text, font size and inherited changes") {
        LayoutTree t;
        MeasureFixture f(t.layout);
        PrimitiveNode *box = t.add(t.root, R"({"fontSize":10})");
        PrimitiveNode *text = t.add(box, R"({"text":"abc"})", PrimitiveType::Text);
        t.settle();
        DrawList list;
        REQUIRE(drawn(t, f, list).size() == 3);

        t.props(text, R"({"text":"ab"})");
        t.settle();
        CHECK(drawn(t, f, list).size() == 2);

        t.props(box, R"({"fontSize":20})");
        t.settle();
        REQUIRE(drawn(t, f, list).size() == 2);
        CHECK(list.texts()[1].x == doctest::Approx(10.0f));

        t.props(text, R"({"fontSize":40})");
        REQUIRE(drawn(t, f, list).size() == 2);
        CHECK(list.texts()[1].x == doctest::Approx(20.0f));
    }

    TEST_CASE("text measure: two layouts measure the same text with their own glyph sources") {
        LayoutTree narrow;
        MeasureFixture half(narrow.layout);
        FixedGlyphSource fixed;
        LayoutTree wide;
        wide.layout.setMeasureGlyphSource(&fixed);

        const char *props = R"({"text":"abcd","fontSize":10})";
        PrimitiveNode *halfText = narrow.add(narrow.root, props, PrimitiveType::Text);
        PrimitiveNode *fixedText = wide.add(wide.root, props, PrimitiveType::Text);
        narrow.settle();
        wide.settle();

        const auto naturalWidth = [](const PrimitiveNode *n) {
            return measureTextOrImage(n->yoga, 0.0f, YGMeasureModeUndefined, 0.0f, YGMeasureModeUndefined).width;
        };
        CHECK(naturalWidth(halfText) == doctest::Approx(20.0f));
        CHECK(naturalWidth(fixedText) == doctest::Approx(32.0f));
        CHECK(measureGlyphsOf(*halfText) == &half.glyphs);
        CHECK(measureGlyphsOf(*fixedText) == &fixed);
    }
}
