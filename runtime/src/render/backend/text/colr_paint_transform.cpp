#include "render/backend/text/colr_paint_transform.h"

#include <cmath>
#include <numbers>

namespace creact {
    namespace {
        constexpr float kRadiansPerDegree = std::numbers::pi_v<float> / PaintReader::kHalfTurnDegrees;

        Affine2D around(Point2D center, const Affine2D &m) {
            return Affine2D::translation(center.x, center.y) * m * Affine2D::translation(-center.x, -center.y);
        }

        Affine2D scaling(float sx, float sy) {
            return Affine2D{sx, 0.0f, 0.0f, sy, 0.0f, 0.0f};
        }

        Affine2D rotation(float degrees) {
            const float r = degrees * kRadiansPerDegree;

            return Affine2D{std::cos(r), std::sin(r), -std::sin(r), std::cos(r), 0.0f, 0.0f};
        }

        Affine2D skewing(float xDegrees, float yDegrees) {
            const float x = std::tan(xDegrees * kRadiansPerDegree);
            const float y = std::tan(yDegrees * kRadiansPerDegree);

            return Affine2D{1.0f, y, -x, 1.0f, 0.0f, 0.0f};
        }

        Affine2D matrixAt(const PaintReader &m) {
            return Affine2D{m.fixed(0), m.fixed(4), m.fixed(8), m.fixed(12), m.fixed(16), m.fixed(20)};
        }
    }

    std::optional<Affine2D> paintTransformOf(const PaintReader &p) {
        switch (p.format()) {
            case PaintFormat::Transform:
            case PaintFormat::VarTransform: return matrixAt(p.linked(4));
            case PaintFormat::Translate:
            case PaintFormat::VarTranslate: return Affine2D::translation(p.fword(4), p.fword(6));
            case PaintFormat::Scale:
            case PaintFormat::VarScale: return scaling(p.f2dot14(4), p.f2dot14(6));
            case PaintFormat::ScaleAroundCenter:
            case PaintFormat::VarScaleAroundCenter: return around(p.point(8), scaling(p.f2dot14(4), p.f2dot14(6)));
            case PaintFormat::ScaleUniform:
            case PaintFormat::VarScaleUniform: return scaling(p.f2dot14(4), p.f2dot14(4));
            case PaintFormat::ScaleUniformAroundCenter:
            case PaintFormat::VarScaleUniformAroundCenter:
                return around(p.point(6), scaling(p.f2dot14(4), p.f2dot14(4)));
            case PaintFormat::Rotate:
            case PaintFormat::VarRotate: return rotation(p.degrees(4));
            case PaintFormat::RotateAroundCenter:
            case PaintFormat::VarRotateAroundCenter: return around(p.point(6), rotation(p.degrees(4)));
            case PaintFormat::Skew:
            case PaintFormat::VarSkew: return skewing(p.degrees(4), p.degrees(6));
            case PaintFormat::SkewAroundCenter:
            case PaintFormat::VarSkewAroundCenter: return around(p.point(8), skewing(p.degrees(4), p.degrees(6)));
            default: return std::nullopt;
        }
    }
}
