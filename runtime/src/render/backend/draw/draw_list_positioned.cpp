#include "render/backend/draw/draw_list.h"

#include "layout/fixed_position.h"
#include "layout/sticky.h"
#include "render/backend/draw/opacity.h"
#include "render/paint_queries.h"
#include "render/top_layer.h"

namespace creact {
    void DrawList::walkSticky(PrimitiveNode *node) {
        const StickyOffset stick = stickyOffsetOf(node);
        const DrawOffset saved = state_.offset;
        state_.offset.x -= stick.dx;
        state_.offset.y -= stick.dy;
        paintNode(node);
        state_.offset = saved;
    }

    void DrawList::walkFixed(PrimitiveNode *node) {
        const FixedFrame *found = fixed_.frameOrInnermost(node);
        if (!found) {
            paintNode(node);

            return;
        }

        const FixedFrame frame = *found;
        groups_.noteClipEscape(frame.clipDepth, buffers_.clipDepth());

        const SavedState saved = saveState();
        const DrawBuffers::SuspendedClips clips = buffers_.suspendClips(frame.clipDepth);
        state_.offset = frame.offset;
        state_.world = frame.world;
        visibleStack_.push_back(frame.visible);
        paintNode(node);
        visibleStack_.pop_back();
        buffers_.resumeClips(clips);
    }

    void DrawList::walkEscapingFixed(PrimitiveNode &skipped) {
        if (!fixed_.holdsFixedNodes()) return;

        for (PrimitiveNode *c: skipped.children) {
            if (!c || inTopLayer(*c)) continue;

            if (isFixedPosition(c)) {
                if (fixed_.frameFor(c)) walk(c);

                continue;
            }

            if (clampedOpacity(c->paint) <= 0.0f || isFixedContainingBlock(c)) continue;

            walkEscapingFixed(*c);
        }
    }

    void DrawList::deferTopLayer(const PrimitiveNode &node) {
        fixed_.deferTopLayerWithin(node, state_.offset);
    }

    void DrawList::walkTopLayer() {
        while (const auto entry = fixed_.nextTopLayer()) {
            const PrimitiveNode *parent = entry->node->parent;
            beginPass(DrawOffset{entry->offsetX, entry->offsetY}, parent && visibilityHidden(*parent));
            walk(entry->node);
        }
    }
}
