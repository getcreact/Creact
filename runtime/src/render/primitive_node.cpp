#include "render/primitive_node.h"

#include "protocol/primitive_types.inc"
#include "render/side_storage.h"
#include "render/style/animator.h"

#include <cstring>

namespace creact {
    PrimitiveType primitiveTypeFromString(const char *s) {
        if (!s) return PrimitiveType::Box;

        for (const auto &tag: kPrimitiveTags) {
            if (std::strcmp(s, tag.name) == 0) return tag.type;
        }

        return PrimitiveType::Box;
    }

    const char *primitiveTypeToString(PrimitiveType t) {
        for (const auto &tag: kPrimitiveTags) {
            if (tag.type == t) return tag.name;
        }

        return "box";
    }

    AppliedDecorations &TextParams::editApplied() {
        return ensureSide(applied_);
    }

    size_t TextParams::sideBytes() const {
        return sideSize(applied_);
    }

    ScrollMotion &ScrollState::editMotion() {
        return ensureSide(motion_);
    }

    size_t ScrollState::sideBytes() const {
        return sideSize(motion_);
    }

    DecorPaint &PrimitiveNode::Paint::editDecor() {
        return ensureSide(decor_);
    }

    ShadowList &PrimitiveNode::Paint::editTextShadow() {
        return ensureSide(textShadow_);
    }

    FilterEffects &PrimitiveNode::Paint::editFilters() {
        return ensureSide(filters_);
    }

    TransformParts &PrimitiveNode::Paint::editTransformParts() {
        return ensureSide(transformParts_);
    }

    size_t PrimitiveNode::Paint::sideBytes() const {
        return text.sideBytes() + sideSize(decor_) + sideSize(textShadow_) + sideSize(filters_) +
               sideSize(transformParts_);
    }

    PrimitiveNode::PrimitiveNode() = default;

    PrimitiveNode::PrimitiveNode(PrimitiveNode &&) noexcept = default;

    PrimitiveNode &PrimitiveNode::operator=(PrimitiveNode &&) noexcept = default;

    PrimitiveNode::~PrimitiveNode() = default;

    TextInputState &PrimitiveNode::editInput() {
        return ensureSide(input_);
    }

    MediaState &PrimitiveNode::editMedia() {
        return ensureSide(media_);
    }

    TextCaches &PrimitiveNode::textCaches() const {
        return ensureSide(textCaches_);
    }

    size_t PrimitiveNode::footprintBytes() const {
        return sizeof(PrimitiveNode) + layoutSpec.sideBytes() + scroll.sideBytes() + paint.sideBytes() +
               sideSize(input_) + sideSize(media_) + sideSize(textCaches_);
    }
}
