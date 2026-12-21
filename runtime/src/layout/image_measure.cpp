#include "layout/image_measure.h"

#include "layout/yoga/layout_defaults.h"
#include "render/primitive_node.h"

#include <algorithm>

namespace creact {
    namespace {
        constexpr float kNativeImagePlaceholderSize = 64.0f;

        YGSize naturalOrPlaceholder(const PrimitiveNode &node) {
            const MediaState::ImageNatural &natural = node.media().image;
            const bool known = natural.width > 0.0f && natural.height > 0.0f;
            if (!known && usesNativeDefaults(&node)) return {kNativeImagePlaceholderSize, kNativeImagePlaceholderSize};

            return {natural.width, natural.height};
        }

        bool hasMaxWidth(const PrimitiveNode &node) {
            return node.yoga && YGNodeStyleGetMaxWidth(node.yoga).unit != YGUnitUndefined;
        }

        bool hasMaxHeight(const PrimitiveNode &node) {
            return node.yoga && YGNodeStyleGetMaxHeight(node.yoga).unit != YGUnitUndefined;
        }

        float shrinkToMax(float natural, float limit, YGMeasureMode mode, bool hasMax) {
            if (!hasMax || mode != YGMeasureModeAtMost || natural <= limit) return 1.0f;

            return limit / natural;
        }
    }

    YGSize fitIntrinsicSize(const PrimitiveNode &node, YGSize natural, float width, YGMeasureMode widthMode,
                            float height, YGMeasureMode heightMode) {
        if (!(natural.width > 0.0f) || !(natural.height > 0.0f)) return {0.0f, 0.0f};

        const bool fixedW = widthMode == YGMeasureModeExactly;
        const bool fixedH = heightMode == YGMeasureModeExactly;
        if (fixedW && fixedH) return {width, height};
        if (fixedW) return {width, width * natural.height / natural.width};
        if (fixedH) return {height * natural.width / natural.height, height};

        const float k = std::min(shrinkToMax(natural.width, width, widthMode, hasMaxWidth(node)),
                                 shrinkToMax(natural.height, height, heightMode, hasMaxHeight(node)));

        return {natural.width * k, natural.height * k};
    }

    YGSize measureImage(const PrimitiveNode &node, float width, YGMeasureMode widthMode, float height,
                        YGMeasureMode heightMode) {
        return fitIntrinsicSize(node, naturalOrPlaceholder(node), width, widthMode, height, heightMode);
    }
}
