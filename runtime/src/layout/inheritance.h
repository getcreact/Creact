#ifndef CREACT_LAYOUT_INHERITANCE_H
#define CREACT_LAYOUT_INHERITANCE_H

#include "render/primitive_node.h"

#include <cstdint>

namespace creact {
    struct PlatformStyle {
        Color accent = kDefaultAccent;
        float textScale = 1.0f;
        FocusRing focusRing = FocusRing::StandardLight;

        bool operator==(const PlatformStyle &) const = default;
    };

    void resolveInheritance(PrimitiveNode *root, const PlatformStyle &platform);

    void resolveStaleInheritance(PrimitiveNode *root, const PlatformStyle &platform);

    void markStyleStale(PrimitiveNode *node);

    float fontSizeFrom(const LengthPercentage &spec, float parentFontSize);

    void orExplicitMask(PrimitiveNode *n, PaintBits bits);

    void clearExplicitMask(PrimitiveNode *n, PaintBits bits);
}

#endif
