#ifndef CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_READER_H
#define CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_READER_H

#include "render/affine.h"
#include "render/backend/text/colr_tables.h"

#include <cstddef>
#include <cstdint>

namespace creact {
    enum class PaintFormat : uint8_t {
        ColrLayers = 1,
        Solid = 2,
        VarSolid = 3,
        LinearGradient = 4,
        VarLinearGradient = 5,
        RadialGradient = 6,
        VarRadialGradient = 7,
        SweepGradient = 8,
        VarSweepGradient = 9,
        Glyph = 10,
        ColrGlyph = 11,
        Transform = 12,
        VarTransform = 13,
        Translate = 14,
        VarTranslate = 15,
        Scale = 16,
        VarScale = 17,
        ScaleAroundCenter = 18,
        VarScaleAroundCenter = 19,
        ScaleUniform = 20,
        VarScaleUniform = 21,
        ScaleUniformAroundCenter = 22,
        VarScaleUniformAroundCenter = 23,
        Rotate = 24,
        VarRotate = 25,
        RotateAroundCenter = 26,
        VarRotateAroundCenter = 27,
        Skew = 28,
        VarSkew = 29,
        SkewAroundCenter = 30,
        VarSkewAroundCenter = 31,
        Composite = 32,
    };

    struct PaintReader {
        static constexpr float kHalfTurnDegrees = 180.0f;

        const ColrTables &tables;
        size_t at;

        PaintFormat format() const { return PaintFormat(u8(0)); }

        uint8_t u8(size_t field) const { return tables.colr.u8(at + field); }

        uint16_t u16(size_t field) const { return tables.colr.u16(at + field); }

        uint32_t u32(size_t field) const { return tables.colr.u32(at + field); }

        float f2dot14(size_t field) const { return float(tables.colr.i16(at + field)) / 16384.0f; }

        float fixed(size_t field) const { return float(int32_t(u32(field))) / 65536.0f; }

        float fword(size_t field) const { return float(tables.colr.i16(at + field)); }

        float ufword(size_t field) const { return float(u16(field)); }

        Point2D point(size_t field) const { return Point2D{fword(field), fword(field + 2)}; }

        size_t offset24(size_t field) const { return at + tables.colr.u24(at + field); }

        PaintReader linked(size_t field) const { return PaintReader{tables, offset24(field)}; }

        float degrees(size_t field) const { return f2dot14(field) * kHalfTurnDegrees; }

        float biasedDegrees(size_t field) const { return degrees(field) + kHalfTurnDegrees; }
    };
}

#endif
