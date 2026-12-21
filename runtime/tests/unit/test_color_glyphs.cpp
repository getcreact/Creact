#include <doctest/doctest.h>

#include "font_test_support.h"
#include "synthetic_colr.h"
#include "synthetic_font.h"
#include "text_draw_fixtures.h"

#include "render/backend/draw/text_emitter.h"
#include "render/backend/text/color_glyphs.h"
#include "render/backend/text/font_atlas.h"

#include <cstdint>
#include <span>
#include <vector>

namespace creact::test {
    namespace {
        constexpr char32_t kSmiley = 0x263A;
        constexpr uint16_t kSmileyGlyph = 4;
        constexpr uint16_t kForeground = 0xFFFF;

        struct ColorBaseRecord {
            uint16_t glyph = 0;
            uint16_t firstLayer = 0;
            uint16_t layerCount = 0;
        };

        struct ColorLayerRecord {
            uint16_t glyph = 0;
            uint16_t palette = 0;
        };

        std::vector<uint8_t> colrV0(const std::vector<ColorBaseRecord> &bases,
                                    const std::vector<ColorLayerRecord> &layers) {
            constexpr uint32_t kBasesAt = 14;
            BigEndian t;
            t.u16(0)
                .u16(uint32_t(bases.size()))
                .u32(kBasesAt)
                .u32(kBasesAt + uint32_t(bases.size()) * 6)
                .u16(uint32_t(layers.size()));
            for (const ColorBaseRecord &b: bases) t.u16(b.glyph).u16(b.firstLayer).u16(b.layerCount);
            for (const ColorLayerRecord &l: layers) t.u16(l.glyph).u16(l.palette);

            return t.b;
        }

        std::vector<FontTable> lettersAndHollowSmiley() {
            const SyntheticFace face{
                .family = "Smiley Face", .coverage = {{U'A', U'C'}}, .hollow = {{kSmiley, kSmiley}}
            };

            return syntheticFaceTables(face);
        }

        std::vector<uint8_t> smileyFont(const std::vector<ColorBaseRecord> &bases,
                                        const std::vector<ColorLayerRecord> &layers) {
            std::vector<FontTable> tables = lettersAndHollowSmiley();
            tables.insert(tables.begin(), {
                                              {"COLR", colrV0(bases, layers)},
                                              {"CPAL", cpal({{0, 0, 255, 255}, {255, 0, 0, 128}})},
                                          });

            return sfnt(tables);
        }

        std::vector<uint8_t> layeredSmiley() {
            return smileyFont({{kSmileyGlyph, 0, 2}}, {{2, 0}, {3, kForeground}});
        }

        struct SmileyAtlas {
            FontMemoryAssets assets;
            FontAtlas atlas;

            SmileyAtlas() {
                assets.put(kDefaultFontAsset, layeredSmiley());
                REQUIRE(atlas.loadFonts(assets));
            }
        };
    }

    TEST_CASE("color glyphs: COLR layers take palette colours, the foreground index takes the text colour") {
        const std::vector<uint8_t> font = layeredSmiley();
        const ColorGlyphs colors = ColorGlyphs::parse(font, 0);

        const std::span<const ColorLayer> layers = colors.layersOf(kSmileyGlyph);
        REQUIRE(layers.size() == 2);
        CHECK(layers[0].glyph == 2);
        REQUIRE(layers[0].color);
        CHECK(*layers[0].color == Color{1.0f, 0.0f, 0.0f, 1.0f});
        CHECK(layers[1].glyph == 3);
        CHECK_FALSE(layers[1].color);
        CHECK(colors.layersOf(1).empty());
    }

    TEST_CASE("color glyphs: a base glyph whose layers run past the layer list is dropped") {
        const std::vector<uint8_t> font = smileyFont({{1, 0, 1}, {kSmileyGlyph, 1, 2}}, {{2, 0}, {3, 1}});
        const ColorGlyphs colors = ColorGlyphs::parse(font, 0);

        CHECK(colors.layersOf(1).size() == 1);
        CHECK(colors.layersOf(kSmileyGlyph).empty());
    }

    TEST_CASE("color glyphs: a font without COLR or with a cut COLR table has no colour layers") {
        CHECK(ColorGlyphs::parse(syntheticFont({.coverage = {{U'A', U'A'}}}), 0).empty());

        std::vector<FontTable> tables = syntheticFaceTables({.coverage = {{U'A', U'A'}}});
        std::vector<uint8_t> cut = colrV0({{1, 0, 1}}, {{1, 0}});
        cut.resize(cut.size() - 2);
        tables.insert(tables.begin(), {{"COLR", cut}, {"CPAL", cpal({{0, 0, 255, 255}})}});
        CHECK(ColorGlyphs::parse(sfnt(tables), 0).empty());
    }

    TEST_CASE("color glyphs: the atlas marks a COLR glyph as layered and packs each layer") {
        SmileyAtlas f;
        void *stack = f.atlas.findFont("", 400);

        const Glyph base = f.atlas.glyph(stack, 16.0f, 400, kSmiley, 0);
        CHECK(base.layered);
        CHECK_FALSE(f.atlas.glyph(stack, 16.0f, 400, 'A', 0).layered);

        std::vector<GlyphLayer> layers;
        f.atlas.glyphLayers(stack, 16.0f, 400, kSmiley, 0, layers);
        REQUIRE(layers.size() == 2);
        CHECK(layers[0].glyph.hasInk());
        CHECK(layers[0].color.has_value());
        CHECK(layers[1].glyph.hasInk());
        CHECK_FALSE(layers[1].color.has_value());

        f.atlas.glyphLayers(stack, 16.0f, 400, 'A', 0, layers);
        CHECK(layers.empty());
    }

    TEST_CASE("color glyphs: the emitter draws one instance per layer, palette colours fade with opacity") {
        SmileyAtlas f;
        TextEmitter emitter;
        emitter.begin(&f.atlas, 1.0f, 1.0f);
        PrimitiveNode n = makeTextNode("\xE2\x98\xBA");
        n.paint.textColor = Color{0.0f, 1.0f, 0.0f, 1.0f};
        DrawBuffers out;
        emitter.emit(TextBlock{n.paint.textValue, n.paint, n.paint.textColor, 0.5f, 0.0f, 0.0f, 100.0f, nullptr, true},
                     out);

        REQUIRE(out.texts().size() == 2);
        const TextInstance &paletteLayer = out.texts()[0];
        CHECK(paletteLayer.r == doctest::Approx(0.5f));
        CHECK(paletteLayer.g == doctest::Approx(0.0f));
        CHECK(paletteLayer.a == doctest::Approx(0.5f));
        const TextInstance &textLayer = out.texts()[1];
        CHECK(textLayer.r == doctest::Approx(0.0f));
        CHECK(textLayer.g == doctest::Approx(0.5f));
        CHECK(textLayer.a == doctest::Approx(0.5f));
    }
}
