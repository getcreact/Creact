#include "host/host_tree.h"

#include "diagnostics/bench_probes.h"
#include "input/router.h"
#include "layout/text_spans.h"

#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        PrimitiveNode *topOf(PrimitiveNode *node) {
            while (node->parent) node = node->parent;

            return node;
        }
    }

    HostTree::~HostTree() {
        destroyAll();
    }

    void HostTree::createRoot() {
        root_ = std::make_unique<PrimitiveNode>();
        root_->type = PrimitiveType::Box;
        root_->handle = handles_.allocate(root_.get());
        layout_.attach(root_.get());
    }

    void HostTree::destroyAll() {
        if (root_) {
            destroySubtree(root_.get());
            layout_.detach(root_.get());
            handles_.release(root_->handle);
            root_.reset();
        }

        destroyDetachedNodes();
    }

    void HostTree::destroyDetachedNodes() {
        while (!nodes_.empty()) destroySubtree(topOf(nodes_.begin()->second.get()));
    }

    uint32_t HostTree::createPrimitive(const char *type, const char *propsJSON, size_t len) {
        auto owned = std::make_unique<PrimitiveNode>();
        PrimitiveNode *node = owned.get();
        nodes_.emplace(node, std::move(owned));
        CREACT_BENCH_GAUGE(Nodes, 1, int64_t(sizeof(PrimitiveNode)));
        node->type = primitiveTypeFromString(type);
        node->handle = handles_.allocate(node);
        if (input_) input_->onNodeCreated(node);

        layout_.attach(node);
        trackers_.track(node);
        if (propsJSON && len > 0) {
            layout_.applyProps(node, std::string_view(propsJSON, len));
            bindSpans(node);
        }

        return node->handle;
    }

    void HostTree::destroyPrimitive(uint32_t handle) {
        auto *node = handles_.lookupAs<PrimitiveNode>(handle);
        if (!node || node == root_.get()) return;

        notifyDestroySubtree(node);
        destroySubtree(node);
    }

    void HostTree::setProps(uint32_t handle, const char *propsJSON, size_t len) {
        auto *node = handles_.lookupAs<PrimitiveNode>(handle);
        if (!node || !propsJSON) return;

        layout_.applyProps(node, std::string_view(propsJSON, len));
        bindSpans(node);
        noteGeometryChanged();
    }

    void HostTree::setPropsDecoded(uint32_t handle, const PropMap &props, const std::vector<std::string> *classNames) {
        auto *node = handles_.lookupAs<PrimitiveNode>(handle);
        if (!node) return;

        layout_.applyPropsDecoded(node, props, classNames);
        bindSpans(node);
        noteGeometryChanged();
    }

    void HostTree::noteGeometryChanged() {
        if (input_) input_->invalidateGeometry();
    }

    void HostTree::bindSpans(PrimitiveNode *node) {
        if (!textSpansNeedBinding(*node)) return;

        bindTextSpans(node, [this](uint32_t h) { return handles_.lookupAs<PrimitiveNode>(h); });
    }

    void HostTree::appendChild(uint32_t parent, uint32_t child) {
        auto *p = handles_.lookupAs<PrimitiveNode>(parent);
        auto *c = handles_.lookupAs<PrimitiveNode>(child);
        if (!p || !c) return;

        layout_.appendChild(p, c);
        noteGeometryChanged();
    }

    void HostTree::removeChild(uint32_t parent, uint32_t child) {
        auto *p = handles_.lookupAs<PrimitiveNode>(parent);
        auto *c = handles_.lookupAs<PrimitiveNode>(child);
        if (!p || !c) return;

        layout_.removeChild(p, c);
        noteGeometryChanged();
    }

    void HostTree::insertBefore(uint32_t parent, uint32_t child, uint32_t before) {
        auto *p = handles_.lookupAs<PrimitiveNode>(parent);
        auto *c = handles_.lookupAs<PrimitiveNode>(child);
        auto *b = handles_.lookupAs<PrimitiveNode>(before);
        if (!p || !c || !b) return;

        layout_.insertBefore(p, c, b);
        noteGeometryChanged();
    }

    void HostTree::setRoot(uint32_t handle) {
        auto *node = handles_.lookupAs<PrimitiveNode>(handle);
        if (!node || node == root_.get() || node->parent) return;

        layout_.appendChild(root_.get(), node);
        noteGeometryChanged();
    }

    void HostTree::destroySubtree(PrimitiveNode *n) {
        for (PrimitiveNode *s: textSpanNodesBelow(n)) destroySingle(s);

        const std::vector<PrimitiveNode *> kids = std::exchange(n->children, {});
        for (PrimitiveNode *c: kids) destroySubtree(c);
        if (n != root_.get()) destroySingle(n);
    }

    void HostTree::destroySingle(PrimitiveNode *n) {
        unbindTextSpanNode(n);
        if (n->parent) std::erase(n->parent->children, n);

        trackers_.forget(n);
        layout_.detach(n);
        handles_.release(n->handle);
        CREACT_BENCH_GAUGE(Nodes, -1, -int64_t(n->footprintBytes()));
        nodes_.erase(n);
    }

    void HostTree::notifyDestroySubtree(PrimitiveNode *n) {
        for (PrimitiveNode *c: n->children) notifyDestroySubtree(c);
        if (!input_) return;

        for (PrimitiveNode *s: textSpanNodesBelow(n)) input_->onNodeDestroyed(s);

        input_->onNodeDestroyed(n);
    }
}
