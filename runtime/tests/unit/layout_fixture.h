#ifndef CREACT_TESTS_UNIT_LAYOUT_FIXTURE_H
#define CREACT_TESTS_UNIT_LAYOUT_FIXTURE_H

#include "module_fixture.h"

#include "layout/layout.h"
#include "render/primitive_node.h"
#include "render/style/animator.h"
#include "render/style/style_table.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace creact::test {
    enum class TreeLayout { Browser, Native };

    struct LayoutTree {
        creact::Layout layout;
        creact::StyleTable styles;
        creact::KeyframeTable keyframes;
        std::vector<std::unique_ptr<creact::PrimitiveNode>> owned;
        creact::PrimitiveNode *root = nullptr;
        uint32_t nextHandle = 0;

        explicit LayoutTree(uint32_t firstHandle = 0, TreeLayout treeLayout = TreeLayout::Browser)
            : nextHandle(firstHandle) {
            if (treeLayout == TreeLayout::Browser) installBrowserLayout(layout);
            layout.setStyleTable(&styles);
            layout.setKeyframeTable(&keyframes);
            root = add(nullptr);
        }

        ~LayoutTree() {
            for (const auto &n: owned) n->parent = nullptr;
            while (!owned.empty()) {
                layout.detach(owned.back().get());
                owned.pop_back();
            }
        }

        LayoutTree(const LayoutTree &) = delete;

        LayoutTree &operator=(const LayoutTree &) = delete;

        creact::PrimitiveNode *add(creact::PrimitiveNode *parent,
                                   creact::PrimitiveType type = creact::PrimitiveType::Box) {
            creact::PrimitiveNode *n = owned.emplace_back(std::make_unique<creact::PrimitiveNode>()).get();
            n->type = type;
            if (nextHandle) n->handle = nextHandle++;

            layout.attach(n);
            if (parent) layout.appendChild(parent, n);

            return n;
        }

        creact::PrimitiveNode *add(creact::PrimitiveNode *parent, const std::string &json,
                                   creact::PrimitiveType type = creact::PrimitiveType::Box) {
            creact::PrimitiveNode *n = add(parent, type);
            props(n, json);

            return n;
        }

        std::unique_ptr<creact::PrimitiveNode> release(creact::PrimitiveNode *n) {
            const auto it = std::find_if(owned.begin(), owned.end(), [n](const auto &o) { return o.get() == n; });
            if (it == owned.end()) return nullptr;

            std::unique_ptr<creact::PrimitiveNode> released = std::move(*it);
            owned.erase(it);

            return released;
        }

        creact::PrimitiveNode *byHandle(uint32_t handle) const {
            for (const auto &n: owned) {
                if (n->handle == handle) return n.get();
            }

            return nullptr;
        }

        void props(creact::PrimitiveNode *n, const std::string &json) { layout.applyProps(n, json); }

        bool loadStyles(const char *json) {
            std::string err;

            return styles.loadFromJSON(json, &err);
        }

        bool loadKeyframes(const char *json) {
            std::string err;

            return keyframes.loadFromJSON(json, &err);
        }

        void settle(float w = 400.0f, float h = 300.0f) {
            layout.resolveInheritance(root);
            layout.calculate(root, w, h);
            layout.takeDirty();
        }

        void tick(double nowMs) { layout.tickAnimations(nowMs); }
    };
}

#endif
