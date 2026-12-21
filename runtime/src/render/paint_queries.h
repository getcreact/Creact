#ifndef CREACT_RENDER_PAINT_QUERIES_H
#define CREACT_RENDER_PAINT_QUERIES_H

#include "render/primitive_node.h"

namespace creact {
    inline bool visibilityHidden(const PrimitiveNode &node, bool parentHidden) {
        switch (node.paint.fx.visibility) {
            case Visibility::Visible: return false;
            case Visibility::Hidden:
            case Visibility::Collapse: return true;
            case Visibility::Inherit: break;
        }

        return parentHidden;
    }

    inline bool visibilityHidden(const PrimitiveNode &node) {
        for (const PrimitiveNode *n = &node; n; n = n->parent) {
            if (n->paint.fx.visibility != Visibility::Inherit) return visibilityHidden(*n, false);
        }

        return false;
    }
}

#endif
