#ifndef CREACT_LAYOUT_YOGA_FLEX_ITEM_FIT_H
#define CREACT_LAYOUT_YOGA_FLEX_ITEM_FIT_H

#include "render/primitive_node.h"

#include <limits>

namespace creact {
    class FlexItemFit {
    public:
        explicit FlexItemFit(const PrimitiveNode *container);

        void add(const PrimitiveNode *item);

        bool mayNeedAutoMin() const;

    private:
        bool measuring_ = false;
        bool horizontal_ = true;
        bool wraps_ = false;
        bool needsAutoMin_ = false;
        float room_ = 0.0f;
        float start_ = std::numeric_limits<float>::infinity();
        float end_ = -std::numeric_limits<float>::infinity();
    };
}

#endif
