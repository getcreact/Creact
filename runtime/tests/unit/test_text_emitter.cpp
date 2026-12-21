#include <doctest/doctest.h>

#include "text_draw_fixtures.h"

#include "render/backend/draw/text_emitter.h"

#include <string>
#include <vector>

namespace creact::test {
    namespace {
        class SlantRecordingGlyphs final : public FixedGlyphSource {
        public:
            std::vector<FontSlant> slants;

            void *findFontStyled(const std::string &, int, FontSlant slant) override {
                slants.push_back(slant);

                return nullptr;
            }
        };

        struct EmitterFixture {
            FixedGlyphSource glyphs;
            TextEmitter emitter;
            DrawBuffers out;

            explicit EmitterFixture(float scale = 1.0f) { emitter.begin(&glyphs, scale, scale); }

            const std::vector<TextInstance> &emit(const TextBlock &block) {
                out.clear();
                emitter.emit(block, out);

                return out.texts();
            }
        };

        TextBlock plainBlock(const PrimitiveNode &n, float top) {
            return TextBlock{n.paint.textValue, n.paint, n.paint.textColor, 1.0f, 0.0f, top, 100.0f, nullptr, true};
        }
    }

    TEST_CASE("text emitter: a plain block with normal line height has no half-leading") {
        EmitterFixture f;
        PrimitiveNode n = makeTextNode("ab");
        const auto &texts = f.emit(plainBlock(n, 10.0f));
        REQUIRE(texts.size() == 2);
        CHECK(texts[0].y == doctest::Approx(10.0f + 8.0f - 8.0f));

        n.paint.lineHeightUnit = creact::LineHeightUnit::Multiplier;
        n.paint.lineHeightValue = 2.0f;
        const auto &spaced = f.emit(plainBlock(n, 10.0f));
        REQUIRE(spaced.size() == 2);
        CHECK(spaced[0].y == doctest::Approx(10.0f + (32.0f - 10.0f) * 0.5f));
    }

    TEST_CASE("text emitter: wrapped lines are one line height apart") {
        EmitterFixture f;
        PrimitiveNode n = makeTextNode("a b");
        n.paint.lineHeightUnit = creact::LineHeightUnit::Px;
        n.paint.lineHeightValue = 20.0f;
        const auto &texts = f.emit(TextBlock{n.paint.textValue, n.paint, n.paint.textColor, 1.0f, 0.0f, 0.0f, 10.0f});
        REQUIRE(texts.size() >= 2);
        CHECK(texts.back().y - texts.front().y == doctest::Approx(20.0f));
        CHECK(texts.back().x == doctest::Approx(texts.front().x));
    }

    TEST_CASE("text emitter: a block drawn through its node's cache draws the same glyphs as one without") {
        EmitterFixture f;
        PrimitiveNode n = makeTextNode("one two three four");
        const TextBlock cached{n.paint.textValue, n.paint, n.paint.textColor, 1.0f, 0.0f, 0.0f, 50.0f, &n};
        const std::vector<TextInstance> withCache = f.emit(cached);
        const TextBlock uncached{n.paint.textValue, n.paint, n.paint.textColor, 1.0f, 0.0f, 0.0f, 50.0f, nullptr};
        const std::vector<TextInstance> withoutCache = f.emit(uncached);

        REQUIRE(withCache.size() == withoutCache.size());
        REQUIRE_FALSE(withCache.empty());
        for (size_t i = 0; i < withCache.size(); ++i) {
            CAPTURE(i);
            CHECK(withCache[i].x == doctest::Approx(withoutCache[i].x));
            CHECK(withCache[i].y == doctest::Approx(withoutCache[i].y));
        }

        CHECK(withCache.back().y > withCache.front().y);
    }

    TEST_CASE("text emitter: font-style reaches the glyph source as a slant") {
        SlantRecordingGlyphs glyphs;
        TextEmitter emitter;
        emitter.begin(&glyphs, 1.0f, 1.0f);
        DrawBuffers out;
        PrimitiveNode n = makeTextNode("ab");
        n.paint.text.fontStyle = creact::FontSlant::Italic;
        emitter.emit(TextBlock{n.paint.textValue, n.paint, n.paint.textColor, 1.0f, 0.0f, 0.0f, 100.0f, &n}, out);

        REQUIRE_FALSE(glyphs.slants.empty());
        CHECK(glyphs.slants.front() == FontSlant::Italic);
        CHECK(out.texts().size() == 2);
    }
}
