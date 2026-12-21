#include <doctest/doctest.h>

#include "router_harness.h"

#include "render/measure_glyph_source.h"

#include <vector>

namespace creact::test {
    namespace {
        class CountingGlyphs final : public MeasureGlyphSource {
        public:
            int layouts = 0;

            GlyphMetrics glyphMetrics(void *, float size, int, uint32_t cp) override {
                GlyphMetrics g;
                g.valid = true;
                g.advance = size * (cp == 'W' ? 1.0f : 0.5f);

                return g;
            }

            LineMetrics lineMetrics(void *, float size) override {
                ++layouts;
                LineMetrics m;
                m.ascent = size * 0.8f;
                m.descent = size * 0.2f;

                return m;
            }
        };

        struct FocusedField {
            CountingGlyphs glyphs;
            RouterHarness h;
            std::vector<TextInputArea> areas;
            PrimitiveNode *field = nullptr;

            explicit FocusedField(const char *props) {
                h.tree.layout.setMeasureGlyphSource(&glyphs);
                h.router->setTextInputSink([this](const TextInputArea &a) { areas.push_back(a); });
                field = h.tree.add(h.tree.root, props, PrimitiveType::TextInput);
                h.tree.settle();
                h.router->setFocus(field);
                h.tick();
            }

            ~FocusedField() { h.tree.layout.setMeasureGlyphSource(nullptr); }

            FocusedField(const FocusedField &) = delete;

            FocusedField &operator=(const FocusedField &) = delete;
        };
    }

    TEST_CASE("text input area: idle ticks on a focused field do not lay its text out again") {
        FocusedField f(R"({"width":200,"height":80,"fontSize":16,"multiline":true,"value":"one\ntwo\nthree"})");
        const int layouts = f.glyphs.layouts;
        for (int i = 0; i < 5; ++i) f.h.tick();

        CHECK(f.glyphs.layouts == layouts);
        REQUIRE_FALSE(f.areas.empty());
        CHECK(f.areas.back().active);
    }

    TEST_CASE("text input area: an app value of the same length moves the IME caret") {
        FocusedField f(R"({"width":200,"height":24,"fontSize":16,"value":"aa"})");
        REQUIRE_FALSE(f.areas.empty());
        const float before = f.areas.back().caret;
        f.h.tree.props(f.field, R"({"value":"WW"})");
        f.h.tick();

        CHECK(f.areas.back().caret > before);
    }

    TEST_CASE("text input area: a resized field lays its text out again") {
        FocusedField f(R"({"width":200,"height":24,"fontSize":16,"value":"abc"})");
        const int layouts = f.glyphs.layouts;
        f.h.tree.props(f.field, R"({"width":120})");
        f.h.tree.settle();
        f.glyphs.layouts = layouts;
        f.h.tick();

        CHECK(f.glyphs.layouts > layouts);
    }
}
