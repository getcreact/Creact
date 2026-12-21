#include "layout/yoga/layout_defaults.h"

namespace creact {
    void useBrowserDefaults(YGConfigRef config) {
        YGConfigSetUseWebDefaults(config, true);
    }

    bool usesNativeDefaults(const PrimitiveNode *node) {
        return node && node->yoga && !YGConfigGetUseWebDefaults(YGNodeGetConfig(node->yoga));
    }

    DisplayMode defaultDisplay(const PrimitiveNode *node) {
        return usesNativeDefaults(node) ? DisplayMode::Flex : DisplayMode::Block;
    }

    PositionMode defaultPosition(const PrimitiveNode *node) {
        return usesNativeDefaults(node) ? PositionMode::Relative : PositionMode::Static;
    }

    bool defaultsToBorderBox(const PrimitiveNode *node) {
        return usesNativeDefaults(node);
    }

    WhiteSpaceMode defaultWhiteSpace(const PrimitiveNode *node) {
        return usesNativeDefaults(node) ? WhiteSpaceMode::PreWrap : WhiteSpaceMode::Normal;
    }

    void applyLayoutDefaults(PrimitiveNode *node) {
        if (!node) return;

        node->layoutSpec.display = defaultDisplay(node);
        node->layoutSpec.position = defaultPosition(node);
        node->layoutSpec.borderBoxSizing = defaultsToBorderBox(node);
        node->paint.text.whiteSpace = defaultWhiteSpace(node);
    }
}
