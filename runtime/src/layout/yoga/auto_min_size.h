#ifndef CREACT_LAYOUT_YOGA_AUTO_MIN_SIZE_H
#define CREACT_LAYOUT_YOGA_AUTO_MIN_SIZE_H

#include "render/primitive_node.h"

namespace creact {
    bool applyAutoMinSizes(PrimitiveNode *root);

    bool hasAppliedAutoMin(const LayoutSpec &spec);

    bool sizedByContent(const LayoutSpec &spec);

    void forgetContentBasis(LayoutSpec &spec);
}

#endif
