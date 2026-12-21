#include <doctest/doctest.h>

#include "colr_fixtures.h"

#include "render/backend/text/color_paint_glyphs.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace creact::test {
    namespace {
        constexpr Rgba kOpaqueRed{255, 0, 0, 255};
        constexpr Rgba kOpaqueBlue{0, 0, 255, 255};
        constexpr Rgba kClear{0, 0, 0, 0};
    }

    TEST_CASE("colr paint: a font lists only the glyphs it has a paint for") {
        const ColrFont font(oneGlyph(solidBox(kRed)));

        CHECK_FALSE(font.paints.empty());
        CHECK(font.paints.has(kColorGlyph));
        CHECK_FALSE(font.paints.has(kSecondColorGlyph));
        CHECK_FALSE(font.paints.has(kBoxGlyph));
    }

    TEST_CASE("colr paint: fonts without a version 1 COLR table or with a cut one paint nothing") {
        CHECK(ColorPaintGlyphs::parse(syntheticFont({.coverage = {{U'A', U'A'}}}), 0).empty());

        std::vector<FontTable> tables = boxesAndHollowColorGlyphs();
        std::vector<uint8_t> cut = colrV1(oneGlyph(solidBox(kRed)));
        cut.resize(20);
        tables.insert(tables.begin(), {{"COLR", cut}, {"CPAL", cpal({{0, 0, 255, 255}})}});
        const ColorPaintGlyphs paints = ColorPaintGlyphs::parse(sfnt(tables), 0);
        CHECK_FALSE(paints.has(kColorGlyph));
    }

    TEST_CASE("colr paint: a solid paint fills the glyph outline and the bitmap hugs the outline") {
        const ColrFont font(oneGlyph(glyphPaint(kBoxGlyph, solidPaint(kRed, 0.5f))));

        const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
        REQUIRE(bitmap);
        CHECK(bitmap->left == kBoxLeft);
        CHECK(bitmap->top == kBoxTop);
        CHECK(bitmap->width == kBoxWidth);
        CHECK(bitmap->height == kBoxHeight);
        CHECK(bitmap->pixels.size() == size_t(kBoxWidth * kBoxHeight * 4));
        CHECK(boxCenter(*bitmap) == Rgba{128, 0, 0, 128});
    }

    TEST_CASE("colr paint: a clip box sets the bitmap bounds and leaves pixels outside the outline clear") {
        ColrV1Spec spec = oneGlyph(solidBox(kBlue));
        spec.clips = {{kColorGlyph, kColorGlyph, 0, -100, 1000, 800}};
        const ColrFont font(spec);

        const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
        REQUIRE(bitmap);
        CHECK(bitmap->left == 0);
        CHECK(bitmap->top == -16);
        CHECK(bitmap->width == 20);
        CHECK(bitmap->height == 18);
        CHECK(boxCenter(*bitmap) == kOpaqueBlue);
        CHECK(pixel(*bitmap, 15, -7) == kClear);
        CHECK(pixel(*bitmap, 5, 1) == kClear);
    }

    TEST_CASE("colr paint: a linear gradient runs from its first point towards its second") {
        const ColorLineSpec redToBlue{{{0.0f, kRed}, {1.0f, kBlue}}};
        const ColrFont font(oneGlyph(glyphPaint(kBoxGlyph, linearPaint(redToBlue, {{50, 0}, {550, 0}, {50, 100}}))));

        const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
        REQUIRE(bitmap);
        const Rgba left = pixel(*bitmap, kBoxLeft, -7);
        const Rgba right = pixel(*bitmap, kBoxLeft + kBoxWidth - 1, -7);
        CHECK(left[0] > 200);
        CHECK(left[2] < 50);
        CHECK(right[0] < 50);
        CHECK(right[2] > 200);
        CHECK(pixel(*bitmap, kBoxLeft, -1) == left);
    }

    TEST_CASE("colr paint: the colour line extend mode decides the colour past the last stop") {
        const auto rightEdge = [](Extend extend) {
            const ColorLineSpec line{{{0.0f, kRed}, {1.0f, kBlue}}, extend};
            const ColrFont font(oneGlyph(glyphPaint(kBoxGlyph, linearPaint(line, {{50, 0}, {250, 0}, {50, 100}}))));
            const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
            REQUIRE(bitmap);

            return pixel(*bitmap, 6, -7);
        };

        CHECK(rightEdge(Extend::Pad) == kOpaqueBlue);
        CHECK(rightEdge(Extend::Repeat)[0] > 128);
        CHECK(rightEdge(Extend::Reflect)[2] > 128);
        CHECK(rightEdge(Extend::Reflect)[0] > 0);
    }

    TEST_CASE("colr paint: a radial gradient grows from its start circle to its end circle") {
        const ColorLineSpec redToBlue{{{0.0f, kRed}, {1.0f, kBlue}}};
        const ColrFont font(oneGlyph(glyphPaint(kBoxGlyph, radialPaint(redToBlue, {{300, 350}, 0, {300, 350}, 250}))));

        const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
        REQUIRE(bitmap);
        const Rgba center = pixel(*bitmap, 6, -7);
        CHECK(center[0] > 200);
        CHECK(pixel(*bitmap, kBoxLeft, kBoxTop) == kOpaqueBlue);
    }

    TEST_CASE("colr paint: a sweep gradient turns counter-clockwise from its start angle") {
        const ColorLineSpec redToBlue{{{0.0f, kRed}, {1.0f, kBlue}}};
        const ColrFont font(oneGlyph(glyphPaint(kBoxGlyph, sweepPaint(redToBlue, {{300, 350}, 0.0f, 270.0f}))));

        const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
        REQUIRE(bitmap);
        const Rgba justAbove = pixel(*bitmap, 10, -8);
        const Rgba justBelow = pixel(*bitmap, 10, -7);
        CHECK(justAbove[0] > justAbove[2]);
        CHECK(justBelow[2] > justBelow[0]);
    }

    TEST_CASE("colr paint: a sweep gradient reads its angles with a half-turn bias, so it can cover a full turn") {
        const ColorLineSpec redToBlue{{{0.0f, kRed}, {1.0f, kBlue}}};
        const ColrFont font(oneGlyph(glyphPaint(kBoxGlyph, sweepPaint(redToBlue, {{300, 350}, 0.0f, 360.0f}))));

        const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
        REQUIRE(bitmap);
        const Rgba justAbove = pixel(*bitmap, 10, -8);
        const Rgba justBelow = pixel(*bitmap, 10, -7);
        CHECK(justAbove[0] > justAbove[2]);
        CHECK(justBelow[2] > justBelow[0]);
    }

    TEST_CASE("colr paint: translate, scale, rotate and skew move the painted outline") {
        const auto boundsOf = [](PaintPtr paint) {
            const ColrFont font(oneGlyph(std::move(paint)));
            const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
            REQUIRE(bitmap);

            return std::array<int, 4>{bitmap->left, bitmap->top, bitmap->width, bitmap->height};
        };

        CHECK(boundsOf(translatePaint(500, 100, solidBox(kRed))) == std::array<int, 4>{11, -16, 10, 14});
        CHECK(boundsOf(scalePaint(1.0f, 0.5f, solidBox(kRed))) == std::array<int, 4>{1, -7, 10, 7});
        CHECK(boundsOf(rotatePaint(90.0f, solidBox(kRed))) == std::array<int, 4>{-14, -11, 14, 10});
        CHECK(boundsOf(rotateAroundPaint(180.0f, {300, 0}, solidBox(kRed))) == std::array<int, 4>{1, 0, 10, 14});
        CHECK(boundsOf(skewPaint(-45.0f, 0.0f, solidBox(kRed))) == std::array<int, 4>{1, -14, 24, 14});
        const float doubleWidth[6] = {2.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
        CHECK(boundsOf(transformPaint(doubleWidth, solidBox(kRed))) == std::array<int, 4>{2, -14, 20, 14});
    }

    TEST_CASE("colr paint: layers paint in order, later layers over earlier ones") {
        ColrV1Spec spec{.bases = {{kColorGlyph, layersPaint(2, 0)}}};
        spec.layers = {solidBox(kRed), translatePaint(0, 350, solidBox(kBlue))};
        const ColrFont font(spec);

        const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
        REQUIRE(bitmap);
        CHECK(pixel(*bitmap, 6, -12) == kOpaqueBlue);
        CHECK(pixel(*bitmap, 6, -2) == kOpaqueRed);
    }

    TEST_CASE("colr paint: a colour glyph can reuse another colour glyph's paint") {
        const ColrFont font(ColrV1Spec{
            .bases = {{kColorGlyph, colrGlyphPaint(kSecondColorGlyph)}, {kSecondColorGlyph, solidBox(kRed)}}
        });

        const std::optional<RgbaGlyphBitmap> reused = font.draw(kColorGlyph);
        const std::optional<RgbaGlyphBitmap> original = font.draw(kSecondColorGlyph);
        REQUIRE(reused);
        REQUIRE(original);
        CHECK(reused->pixels == original->pixels);
        CHECK(reused->left == original->left);
    }

    TEST_CASE("colr paint: a colour glyph that refers back to itself stops at the cycle") {
        ColrV1Spec spec{.bases = {{kColorGlyph, layersPaint(2, 0)}}};
        spec.layers = {solidBox(kRed), colrGlyphPaint(kColorGlyph)};
        const ColrFont font(spec);

        const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
        REQUIRE(bitmap);
        CHECK(boxCenter(*bitmap) == kOpaqueRed);

        const ColrFont onlyItself(oneGlyph(colrGlyphPaint(kColorGlyph)));
        CHECK_FALSE(onlyItself.draw());
    }

    TEST_CASE("colr paint: variable paints draw with their default values") {
        const ColorLineSpec redToBlue{{{0.0f, kRed}, {1.0f, kBlue}}};
        const LinearSpec across{{50, 0}, {550, 0}, {50, 100}};
        const ColrFont plain(oneGlyph(translatePaint(100, 0, glyphPaint(kBoxGlyph, linearPaint(redToBlue, across)))));
        const ColrFont variable(
            oneGlyph(varTranslatePaint(100, 0, glyphPaint(kBoxGlyph, varLinearPaint(redToBlue, across)))));
        const ColrFont solid(oneGlyph(glyphPaint(kBoxGlyph, varSolidPaint(kBlue))));

        REQUIRE(plain.draw());
        REQUIRE(variable.draw());
        CHECK(variable.draw()->pixels == plain.draw()->pixels);
        REQUIRE(solid.draw());
        CHECK(boxCenter(*solid.draw()) == kOpaqueBlue);
    }

    TEST_CASE("colr paint: the foreground palette index paints opaque black") {
        const ColrFont font(oneGlyph(glyphPaint(kBoxGlyph, solidPaint(0xFFFF))));

        REQUIRE(font.draw());
        CHECK(boxCenter(*font.draw()) == Rgba{0, 0, 0, 255});
    }

    TEST_CASE("colr paint: hostile paint graphs end without drawing out of bounds") {
        const std::vector<uint8_t> selfTranslate{14, 0, 0, 0, 0, 0, 0, 0};
        const std::vector<uint8_t> farChild{10, 0xFF, 0xFF, 0xFF, 0, 1};
        ColrV1Spec spec{.bases = {{kColorGlyph, rawPaint(selfTranslate)}, {kSecondColorGlyph, layersPaint(200, 0)}}};
        spec.layers = {rawPaint(farChild)};
        const ColrFont font(spec);

        CHECK_FALSE(font.draw(kColorGlyph));
        const std::optional<RgbaGlyphBitmap> unreachable = font.draw(kSecondColorGlyph);
        REQUIRE(unreachable);
        CHECK(std::ranges::all_of(unreachable->pixels, [](uint8_t v) { return v == 0; }));
    }

    TEST_CASE("colr paint: a scale too large for a bitmap or a zero scale draws nothing") {
        const ColrFont font(oneGlyph(solidBox(kRed)));

        CHECK_FALSE(font.draw(kColorGlyph, 10.0f));
        CHECK_FALSE(font.draw(kColorGlyph, 0.0f));
    }
}
