#ifndef CREACT_TESTS_UNIT_FLOW_FIXTURE_H
#define CREACT_TESTS_UNIT_FLOW_FIXTURE_H

#include "layout/yoga/flow.h"
#include "layout/yoga/layout_defaults.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <deque>
#include <memory>

namespace creact::test {
    inline YGConfigRef browserYogaConfig() {
        YGConfigRef config = YGConfigNew();
        creact::useBrowserDefaults(config);

        return config;
    }

    struct FlowTree {
        std::unique_ptr<YGConfig, decltype(&YGConfigFree)> config{browserYogaConfig(), &YGConfigFree};
        std::deque<creact::PrimitiveNode> nodes;
        creact::PrimitiveNode *root = make(creact::DisplayMode::Block);

        FlowTree() = default;

        ~FlowTree() {
            for (creact::PrimitiveNode &n: nodes) YGNodeFree(n.yoga);
        }

        FlowTree(const FlowTree &) = delete;

        FlowTree &operator=(const FlowTree &) = delete;

        creact::PrimitiveNode *make(creact::DisplayMode display) {
            creact::PrimitiveNode &n = nodes.emplace_back();
            n.yoga = YGNodeNewWithConfig(config.get());
            n.layoutSpec.display = display;
            creact::initYogaNode(&n);

            return &n;
        }

        creact::PrimitiveNode *add(creact::PrimitiveNode *parent, creact::DisplayMode display) {
            creact::PrimitiveNode *child = make(display);
            parent->children.push_back(child);
            child->parent = parent;
            YGNodeInsertChild(parent->yoga, child->yoga, YGNodeGetChildCount(parent->yoga));
            creact::resolveAfterTreeChange(parent, child);

            return child;
        }

        void remove(creact::PrimitiveNode *child) {
            creact::PrimitiveNode *parent = child->parent;
            auto &siblings = parent->children;
            siblings.erase(std::find(siblings.begin(), siblings.end(), child));
            YGNodeRemoveChild(parent->yoga, child->yoga);
            child->parent = nullptr;
            creact::resolveAfterRemoval(parent, child);
        }

        void setDisplay(creact::PrimitiveNode *n, creact::DisplayMode display) {
            n->layoutSpec.display = display;
            creact::resolveContainer(n);
            creact::resolveChildItems(n);
            creact::resolveAfterTreeChange(n->parent, n);
        }

        void setPosition(creact::PrimitiveNode *n, creact::PositionMode position) {
            n->layoutSpec.position = position;
            creact::resolveAfterTreeChange(n->parent, n);
        }
    };

    inline bool isInlineRow(const creact::PrimitiveNode *n) {
        return YGNodeStyleGetFlexDirection(n->yoga) == YGFlexDirectionRow &&
               YGNodeStyleGetFlexWrap(n->yoga) == YGWrapWrap;
    }

    inline bool isStack(const creact::PrimitiveNode *n) {
        return YGNodeStyleGetFlexDirection(n->yoga) == YGFlexDirectionColumn &&
               YGNodeStyleGetFlexWrap(n->yoga) == YGWrapNoWrap;
    }
}

#endif
