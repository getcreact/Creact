#ifndef CREACT_RENDER_STYLE_TRANSFORM_PROPERTIES_H
#define CREACT_RENDER_STYLE_TRANSFORM_PROPERTIES_H

#include "render/style/length_percentage.h"
#include "render/style/transform_function.h"
#include "render/style/transform_matrix.h"

#include <optional>
#include <string_view>

namespace creact {
    struct TransformParts {
        TransformList transform;
        bool hasTranslate = false;
        LengthPercentage translateX;
        LengthPercentage translateY;
        bool hasRotate = false;
        float rotate = 0.0f;
        bool hasScale = false;
        float scaleX = 1.0f;
        float scaleY = 1.0f;
        LengthPercentage originX{50.0f, 0.0f};
        LengthPercentage originY{50.0f, 0.0f};
    };

    struct TranslateProperty {
        bool present = false;
        LengthPercentage x;
        LengthPercentage y;
    };

    struct RotateProperty {
        bool present = false;
        float radians = 0.0f;
    };

    struct ScaleProperty {
        bool present = false;
        float sx = 1.0f;
        float sy = 1.0f;
    };

    struct TransformOrigin {
        LengthPercentage x;
        LengthPercentage y;
    };

    TransformMatrix2x3 composeTransformParts(const TransformParts &parts);

    std::optional<TranslateProperty> parseTranslateProperty(std::string_view s);

    std::optional<RotateProperty> parseRotateProperty(std::string_view s);

    std::optional<ScaleProperty> parseScaleProperty(std::string_view s);

    std::optional<TransformOrigin> parseTransformOrigin(std::string_view s);
}

#endif
