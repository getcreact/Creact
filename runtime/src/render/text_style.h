#ifndef CREACT_RENDER_TEXT_STYLE_H
#define CREACT_RENDER_TEXT_STYLE_H

#include "render/primitive_node.h"

namespace creact {
    constexpr float kTextFitTolerance = 0.5f;

    inline float resolvedFontSize(const PrimitiveNode::Paint &p) {
        return p.fontSize > 0 ? p.fontSize : kDefaultFontSize;
    }

    inline int resolvedFontWeight(const PrimitiveNode::Paint &p) {
        return p.fontWeight > 0 ? p.fontWeight : kDefaultFontWeight;
    }

    inline uint32_t transformedCodepoint(uint32_t cp, bool uppercase) {
        return (uppercase && cp >= 'a' && cp <= 'z') ? cp - 'a' + 'A' : cp;
    }

    inline bool isLineBreak(uint32_t cp) {
        return cp == '\n' || cp == '\r';
    }
}

#endif
