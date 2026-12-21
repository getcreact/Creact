#include "render/backend/text/colr_paint.h"

#include "render/backend/text/color_palette.h"
#include "render/backend/text/colr_paint_reader.h"
#include "render/backend/text/colr_paint_transform.h"

#include <algorithm>
#include <optional>

namespace creact {
    namespace {
        constexpr size_t kColorStopSize = 6;
        constexpr size_t kVarColorStopSize = 10;
        constexpr size_t kColorStopsAt = 3;

        LayerPixel premultipliedPaletteColor(const ColrTables &tables, uint16_t index, float alpha) {
            const Color color = paletteColor(tables.palette, index).value_or(Color{0.0f, 0.0f, 0.0f, 1.0f});
            const float a = std::clamp(color.a * alpha, 0.0f, 1.0f);

            return LayerPixel{color.r * a, color.g * a, color.b * a, a};
        }

        ColorLineExtend extendOf(uint8_t value) {
            return value <= uint8_t(ColorLineExtend::Reflect) ? ColorLineExtend(value) : ColorLineExtend::Pad;
        }

        ColorStop colorStopAt(const PaintReader &stop) {
            return ColorStop{stop.f2dot14(0), premultipliedPaletteColor(stop.tables, stop.u16(2), stop.f2dot14(4))};
        }

        ColorLine readColorLine(const PaintReader &line, bool variable) {
            const size_t stride = variable ? kVarColorStopSize : kColorStopSize;
            const uint16_t count = line.u16(1);
            ColorLine out;
            if (!line.tables.colr.has(line.at + kColorStopsAt, size_t(count) * stride)) return out;

            out.extend = extendOf(line.u8(0));
            out.stops.reserve(count);
            for (size_t i = 0; i < count; ++i) {
                out.stops.push_back(colorStopAt(PaintReader{line.tables, line.at + kColorStopsAt + i * stride}));
            }
            std::ranges::stable_sort(out.stops, {}, &ColorStop::offset);

            return out;
        }

        bool hasVariableColorLine(PaintFormat format) {
            return format == PaintFormat::VarLinearGradient || format == PaintFormat::VarRadialGradient ||
                   format == PaintFormat::VarSweepGradient;
        }

        GradientGeometry geometryOf(const PaintReader &p) {
            switch (p.format()) {
                case PaintFormat::LinearGradient:
                case PaintFormat::VarLinearGradient: return LinearGradient{p.point(4), p.point(8), p.point(12)};
                case PaintFormat::RadialGradient:
                case PaintFormat::VarRadialGradient:
                    return RadialGradient{p.point(4), p.ufword(8), p.point(10), p.ufword(14)};
                default: return SweepGradient{p.point(4), p.biasedDegrees(8), p.biasedDegrees(10)};
            }
        }

        PaintNode gradientNode(const PaintReader &p) {
            PaintNode node;
            node.kind = PaintKind::Gradient;
            node.geometry = geometryOf(p);
            node.colors = readColorLine(p.linked(1), hasVariableColorLine(p.format()));

            return node;
        }

        PaintNode layersNode(const PaintReader &p) {
            PaintNode node;
            node.kind = PaintKind::Layers;
            node.layerCount = p.u8(1);
            node.firstLayer = p.u32(2);

            return node;
        }

        PaintNode solidNode(const PaintReader &p) {
            PaintNode node;
            node.kind = PaintKind::Solid;
            node.color = premultipliedPaletteColor(p.tables, p.u16(1), p.f2dot14(3));

            return node;
        }

        PaintNode glyphNode(const PaintReader &p) {
            PaintNode node;
            node.kind = PaintKind::Glyph;
            node.child = p.offset24(1);
            node.glyph = p.u16(4);

            return node;
        }

        PaintNode colrGlyphNode(const PaintReader &p) {
            PaintNode node;
            node.kind = PaintKind::ColrGlyph;
            node.glyph = p.u16(1);

            return node;
        }

        PaintNode transformNode(const PaintReader &p, const Affine2D &transform) {
            PaintNode node;
            node.kind = PaintKind::Transform;
            node.child = p.offset24(1);
            node.transform = transform;

            return node;
        }

        PaintNode compositeNode(const PaintReader &p) {
            PaintNode node;
            const uint8_t mode = p.u8(4);
            if (mode >= kCompositeModeCount) return node;

            node.kind = PaintKind::Composite;
            node.child = p.offset24(1);
            node.mode = CompositeMode(mode);
            node.backdrop = p.offset24(5);

            return node;
        }
    }

    PaintNode readPaint(const ColrTables &tables, size_t offset) {
        const PaintReader p{tables, offset};
        if (const std::optional<Affine2D> transform = paintTransformOf(p)) return transformNode(p, *transform);

        switch (p.format()) {
            case PaintFormat::ColrLayers: return layersNode(p);
            case PaintFormat::Solid:
            case PaintFormat::VarSolid: return solidNode(p);
            case PaintFormat::LinearGradient:
            case PaintFormat::VarLinearGradient:
            case PaintFormat::RadialGradient:
            case PaintFormat::VarRadialGradient:
            case PaintFormat::SweepGradient:
            case PaintFormat::VarSweepGradient: return gradientNode(p);
            case PaintFormat::Glyph: return glyphNode(p);
            case PaintFormat::ColrGlyph: return colrGlyphNode(p);
            case PaintFormat::Composite: return compositeNode(p);
            default: return PaintNode{};
        }
    }
}
