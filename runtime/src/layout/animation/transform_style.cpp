#include "layout/animation/transform_style.h"

#include "diagnostics/log.h"
#include "layout/paint/paint_handlers.h"
#include "render/style/css_angle.h"
#include "render/style/transform_parser.h"
#include "render/style/transform_properties.h"

#include <optional>
#include <string>
#include <string_view>

namespace creact {
    namespace {
        void warnUnsupportedValue(const char *property, const std::string &value) {
            diag::warnOnce(
                std::string("transform-value:") + property + ":" + value,
                "creact: unsupported %s value '%s' (only 2D transforms are supported); using the initial value",
                property, value.c_str());
        }

        bool keepsDefaultParts(const PrimitiveNode *node, const PropValue &v) {
            return std::holds_alternative<std::monostate>(v) && !node->paint.hasTransformParts();
        }

        template<class Parsed>
        std::optional<Parsed> parseText(const PropValue &v, const char *property,
                                        std::optional<Parsed> (*parse)(std::string_view)) {
            const auto *s = std::get_if<std::string>(&v);
            if (!s) return std::nullopt;

            std::optional<Parsed> parsed = parse(*s);
            if (!parsed) warnUnsupportedValue(property, *s);

            return parsed;
        }
    }

    void recomposeNodeTransform(PrimitiveNode *node) {
        node->paint.transform = composeTransformParts(node->paint.transformParts());
    }

    void applyTransform(PrimitiveNode *node, const PropValue &v) {
        if (keepsDefaultParts(node, v)) return;

        TransformParts &p = node->paint.editTransformParts();
        p.transform = parseText(v, "transform", parseTransformList).value_or(TransformList{});
        recomposeNodeTransform(node);
    }

    void applyTranslate(PrimitiveNode *node, const PropValue &v) {
        if (keepsDefaultParts(node, v)) return;

        TransformParts &p = node->paint.editTransformParts();
        const TranslateProperty translate =
            parseText(v, "translate", parseTranslateProperty).value_or(TranslateProperty{});
        p.hasTranslate = translate.present;
        p.translateX = translate.x;
        p.translateY = translate.y;
        if (const double *d = std::get_if<double>(&v)) {
            p.hasTranslate = true;
            p.translateX = {0.0f, float(*d)};
        }

        recomposeNodeTransform(node);
    }

    void applyRotate(PrimitiveNode *node, const PropValue &v) {
        if (keepsDefaultParts(node, v)) return;

        TransformParts &p = node->paint.editTransformParts();
        const RotateProperty rotate = parseText(v, "rotate", parseRotateProperty).value_or(RotateProperty{});
        p.hasRotate = rotate.present;
        p.rotate = rotate.radians;
        if (const double *d = std::get_if<double>(&v)) {
            p.hasRotate = true;
            p.rotate = float(*d) * (kPi / 180.0f);
        }

        recomposeNodeTransform(node);
    }

    void applyScale(PrimitiveNode *node, const PropValue &v) {
        if (keepsDefaultParts(node, v)) return;

        TransformParts &p = node->paint.editTransformParts();
        const ScaleProperty scale = parseText(v, "scale", parseScaleProperty).value_or(ScaleProperty{});
        p.hasScale = scale.present;
        p.scaleX = scale.sx;
        p.scaleY = scale.sy;
        if (const double *d = std::get_if<double>(&v)) {
            p.hasScale = true;
            p.scaleX = float(*d);
            p.scaleY = p.scaleX;
        }

        recomposeNodeTransform(node);
    }

    void applyTransformOrigin(PrimitiveNode *node, const PropValue &v) {
        if (keepsDefaultParts(node, v)) return;

        TransformParts &p = node->paint.editTransformParts();
        const TransformOrigin origin = parseText(v, "transform-origin", parseTransformOrigin)
                                           .value_or(TransformOrigin{kCenterPosition, kCenterPosition});
        p.originX = origin.x;
        p.originY = origin.y;
        recomposeNodeTransform(node);
    }
}
