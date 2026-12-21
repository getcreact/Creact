#ifndef CREACT_LAYOUT_YOGA_INTRINSIC_SIZE_H
#define CREACT_LAYOUT_YOGA_INTRINSIC_SIZE_H

#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <cstdint>

namespace creact {
    enum class SizeAxis : uint8_t { Horizontal, Vertical };

    bool isHorizontal(SizeAxis axis);

    float paddingBorder(YGNodeConstRef y, SizeAxis axis);

    bool isContentBox(YGNodeConstRef y);

    float styleSize(YGNodeConstRef y, SizeAxis axis);

    float styleMax(YGNodeConstRef y, SizeAxis axis);

    bool minDeclared(const LayoutSpec &spec, SizeAxis axis);

    class IntrinsicSizes {
    public:
        explicit IntrinsicSizes(uint32_t passStamp) : passStamp_(passStamp) {}

        float minContent(PrimitiveNode *node, SizeAxis axis) const;

        float maxContent(PrimitiveNode *node, SizeAxis axis) const;

    private:
        enum class Kind : uint8_t { MinContent, MaxContent };

        float of(PrimitiveNode *node, SizeAxis axis, Kind kind) const;

        float contribution(PrimitiveNode *child, SizeAxis axis, Kind kind) const;

        float boxIntrinsic(PrimitiveNode *node, SizeAxis axis, Kind kind) const;

        float measuredIntrinsic(PrimitiveNode *node, SizeAxis axis, Kind kind) const;

        uint32_t passStamp_;
    };
}

#endif
