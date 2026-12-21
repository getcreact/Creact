#ifndef CREACT_TESTS_UNIT_MINI_DRIVER_H
#define CREACT_TESTS_UNIT_MINI_DRIVER_H

#include "null_driver.h"

#include "host/handle_table.h"
#include "layout/layout.h"
#include "render/primitive_node.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace creact::test {
    class MiniDriver : public NullDriver {
    public:
        MiniDriver() : root_(adopt(creact::PrimitiveType::Box)) {}

        ~MiniDriver() override {
            for (const auto &n: owned_) layout_.detach(n.get());
        }

        MiniDriver(const MiniDriver &) = delete;

        MiniDriver &operator=(const MiniDriver &) = delete;

        void setStyleTable(creact::StyleTable *t) { layout_.setStyleTable(t); }

        creact::PrimitiveNode *root() const { return root_; }

        creact::PrimitiveNode *node(uint32_t wire) const {
            const auto it = nodes_.find(wire);

            return it == nodes_.end() ? nullptr : it->second;
        }

        void createAt(uint32_t wire, const char *type) { nodes_[wire] = adopt(creact::primitiveTypeFromString(type)); }

        void calculate(float w, float h) {
            layout_.resolveInheritance(root_);
            layout_.calculate(root_, w, h);
        }

        uint32_t createPrimitive(const char *type, const char *propsJSON, size_t len) override {
            const uint32_t wire = ++autoWire_;
            createAt(wire, type);
            if (propsJSON && len > 0) layout_.applyProps(nodes_[wire], std::string_view(propsJSON, len));

            return wire;
        }

        void destroyPrimitive(uint32_t wire) override {
            auto *n = node(wire);
            if (!n || n == root_) return;

            if (n->parent) layout_.removeChild(n->parent, n);

            nodes_.erase(wire);
        }

        void setProps(uint32_t wire, const char *propsJSON, size_t len) override {
            auto *n = node(wire);
            if (!n || !propsJSON) return;

            layout_.applyProps(n, std::string_view(propsJSON, len));
        }

        void setPropsDecoded(uint32_t wire, const creact::PropMap &props,
                             const std::vector<std::string> *classNames) override {
            auto *n = node(wire);
            if (!n) return;

            layout_.applyPropsDecoded(n, props, classNames);
        }

        void appendChild(uint32_t p, uint32_t c) override {
            auto *a = node(p);
            auto *b = node(c);
            if (!a || !b) return;

            layout_.appendChild(a, b);
        }

        void removeChild(uint32_t p, uint32_t c) override {
            auto *a = node(p);
            auto *b = node(c);
            if (!a || !b) return;

            layout_.removeChild(a, b);
        }

        void insertBefore(uint32_t p, uint32_t c, uint32_t before) override {
            auto *a = node(p);
            auto *b = node(c);
            auto *d = node(before);
            if (!a || !b || !d) return;

            layout_.insertBefore(a, b, d);
        }

        void setRoot(uint32_t wire) override {
            auto *n = node(wire);
            if (!n || n->parent) return;

            layout_.appendChild(root_, n);
        }

    private:
        creact::PrimitiveNode *adopt(creact::PrimitiveType type) {
            creact::PrimitiveNode *n = owned_.emplace_back(std::make_unique<creact::PrimitiveNode>()).get();
            n->type = type;
            n->handle = handles_.allocate(n);
            layout_.attach(n);

            return n;
        }

        creact::HandleTable handles_;
        creact::Layout layout_;
        std::vector<std::unique_ptr<creact::PrimitiveNode>> owned_;
        creact::PrimitiveNode *root_ = nullptr;
        std::map<uint32_t, creact::PrimitiveNode *> nodes_;
        uint32_t autoWire_ = 1000000;
    };
}

#endif
