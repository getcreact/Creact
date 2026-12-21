#include "layout/yoga/display_style.h"

#include "layout/yoga/display_mode.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/layout_defaults.h"
#include "layout/yoga/layout_warn.h"
#include "layout/yoga/overflow_resolve.h"
#include "layout/yoga/style_values.h"
#include "layout/yoga/yoga_keywords.h"

#include <string>
#include <string_view>

namespace creact {
    namespace {
        bool limitsSize(std::string_view word) {
            return word == "strict" || word == "size" || word == "inline-size";
        }

        void warnSizeContainment() {
            warnLayoutOnce("contain-size", "contain: strict/size/inline-size: size containment is not "
                                           "supported, only its layout and paint parts apply");
        }
    }

    void applyDisplayStyle(PrimitiveNode *node, const PropValue &v) {
        const auto *s = std::get_if<std::string>(&v);
        node->layoutSpec.display = s ? parseDisplayMode(*s) : defaultDisplay(node);
        resolveContainer(node);
        resolveChildItems(node);
        resolveAfterTreeChange(node->parent, node);
        resolveOverflow(node);
    }

    void applyContainStyle(PrimitiveNode *node, const PropValue &v) {
        bool layout = false;
        bool paint = false;
        for (const std::string_view word: wordsOf(v)) {
            if (word == "layout") layout = true;
            else if (word == "paint") paint = true;
            else if (word == "content" || word == "strict") layout = paint = true;

            if (limitsSize(word)) warnSizeContainment();
        }

        node->layoutSpec.containLayout = layout;
        node->layoutSpec.containPaint = paint;
        resolveOverflow(node);
    }

    void applyFlexFlowStyle(PrimitiveNode *node, const PropValue &v) {
        FlexDirectionMode direction = FlexDirectionMode::Unset;
        FlexWrapMode wrap = FlexWrapMode::Unset;
        for (const std::string_view word: wordsOf(v)) {
            if (const FlexDirectionMode d = flexDirectionKeyword(word); d != FlexDirectionMode::Unset) direction = d;
            else if (const FlexWrapMode w = flexWrapKeyword(word); w != FlexWrapMode::Unset) wrap = w;
        }

        node->layoutSpec.flexDirection = direction;
        node->layoutSpec.flexWrap = wrap;
        resolveContainer(node);
    }
}
