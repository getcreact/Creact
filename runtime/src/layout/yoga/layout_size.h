#ifndef CREACT_LAYOUT_YOGA_LAYOUT_SIZE_H
#define CREACT_LAYOUT_YOGA_LAYOUT_SIZE_H

namespace creact {
    struct LayoutSize {
        float w = 0.0f;
        float h = 0.0f;

        bool operator==(const LayoutSize &) const = default;
    };
}

#endif
