#ifndef CREACT_TESTS_UNIT_SYNTHETIC_COLR_H
#define CREACT_TESTS_UNIT_SYNTHETIC_COLR_H

#include <cstdint>
#include <memory>
#include <vector>

namespace creact::test {
    struct Paint;
    using PaintPtr = std::shared_ptr<const Paint>;

    struct Bgra {
        uint8_t b = 0, g = 0, r = 0, a = 0;
    };

    struct ColorStopSpec {
        float offset = 0.0f;
        uint16_t palette = 0;
        float alpha = 1.0f;
    };

    enum class Extend : uint8_t {
        Pad,
        Repeat,
        Reflect,
    };

    struct ColorLineSpec {
        std::vector<ColorStopSpec> stops;
        Extend extend = Extend::Pad;
    };

    struct FontPoint {
        int x = 0;
        int y = 0;
    };

    struct LinearSpec {
        FontPoint p0, p1, p2;
    };

    struct RadialSpec {
        FontPoint c0;
        int r0 = 0;
        FontPoint c1;
        int r1 = 0;
    };

    struct SweepSpec {
        FontPoint center;
        float startDegrees = 0.0f;
        float endDegrees = 0.0f;
    };

    struct BasePaint {
        uint16_t glyph = 0;
        PaintPtr paint;
    };

    struct ClipSpec {
        uint16_t first = 0;
        uint16_t last = 0;
        int xMin = 0, yMin = 0, xMax = 0, yMax = 0;
    };

    struct ColrV1Spec {
        std::vector<BasePaint> bases;
        std::vector<PaintPtr> layers;
        std::vector<ClipSpec> clips;
    };

    PaintPtr layersPaint(uint8_t count, uint32_t first);

    PaintPtr solidPaint(uint16_t palette, float alpha = 1.0f);

    PaintPtr varSolidPaint(uint16_t palette, float alpha = 1.0f);

    PaintPtr linearPaint(const ColorLineSpec &colors, const LinearSpec &geometry);

    PaintPtr varLinearPaint(const ColorLineSpec &colors, const LinearSpec &geometry);

    PaintPtr radialPaint(const ColorLineSpec &colors, const RadialSpec &geometry);

    PaintPtr sweepPaint(const ColorLineSpec &colors, const SweepSpec &geometry);

    PaintPtr glyphPaint(uint16_t glyph, PaintPtr child);

    PaintPtr colrGlyphPaint(uint16_t glyph);

    PaintPtr transformPaint(const float (&matrix)[6], PaintPtr child);

    PaintPtr translatePaint(int dx, int dy, PaintPtr child);

    PaintPtr varTranslatePaint(int dx, int dy, PaintPtr child);

    PaintPtr scalePaint(float sx, float sy, PaintPtr child);

    PaintPtr rotatePaint(float degrees, PaintPtr child);

    PaintPtr rotateAroundPaint(float degrees, FontPoint center, PaintPtr child);

    PaintPtr skewPaint(float xDegrees, float yDegrees, PaintPtr child);

    PaintPtr compositePaint(PaintPtr source, uint8_t mode, PaintPtr backdrop);

    PaintPtr rawPaint(std::vector<uint8_t> record);

    std::vector<uint8_t> colrV1(const ColrV1Spec &spec);

    std::vector<uint8_t> cpal(const std::vector<Bgra> &colors);
}

#endif
