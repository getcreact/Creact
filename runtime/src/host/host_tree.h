#ifndef CREACT_HOST_HOST_TREE_H
#define CREACT_HOST_HOST_TREE_H

#include "engine/primitive_driver.h"
#include "host/handle_table.h"
#include "host/node_trackers.h"
#include "layout/layout.h"
#include "render/primitive_node.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace creact {
    class InputRouter;

    class HostTree final : public IPrimitiveDriver {
    public:
        HostTree() = default;

        ~HostTree();

        HostTree(const HostTree &) = delete;

        HostTree &operator=(const HostTree &) = delete;

        void setInput(InputRouter *input) { input_ = input; }

        Layout &layout() { return layout_; }

        PrimitiveNode *root() const { return root_.get(); }

        NodeTrackers &trackers() { return trackers_; }

        const NodeTrackers &trackers() const { return trackers_; }

        bool takeRedrawRequest() { return std::exchange(redrawRequested_, false); }

        void createRoot();

        void destroyAll();

        uint32_t createPrimitive(const char *type, const char *propsJSON, size_t len) override;

        void destroyPrimitive(uint32_t handle) override;

        void setProps(uint32_t handle, const char *propsJSON, size_t len) override;

        void setPropsDecoded(uint32_t handle, const PropMap &props,
                             const std::vector<std::string> *classNames) override;

        void appendChild(uint32_t parent, uint32_t child) override;

        void removeChild(uint32_t parent, uint32_t child) override;

        void insertBefore(uint32_t parent, uint32_t child, uint32_t before) override;

        void setRoot(uint32_t handle) override;

        void scrollBy(uint32_t handle, float dx, float dy) override;

        void scrollTo(uint32_t handle, float x, float y) override;

        void smoothScrollTo(uint32_t handle, float x, float y) override;

        bool setPointerCapture(uint32_t handle, uint32_t pointerId, bool capture) override;

        float getScrollX(uint32_t handle) override { return layoutOf(handle).scrollX; }

        float getScrollY(uint32_t handle) override { return layoutOf(handle).scrollY; }

        float getContentWidth(uint32_t handle) override { return layoutOf(handle).contentW; }

        float getContentHeight(uint32_t handle) override { return layoutOf(handle).contentH; }

        float getViewportWidth(uint32_t handle) override { return layoutOf(handle).w; }

        float getViewportHeight(uint32_t handle) override { return layoutOf(handle).h; }

        void setFocus(uint32_t handle) override;

        std::optional<NodeRect> getNodeRect(uint32_t handle) override;

        std::optional<LayoutBox> getNodeLayoutBox(uint32_t handle) override;

        std::optional<WindowState> getWindowState() override;

        PrimitiveNode *nodeForHandle(uint32_t handle) override { return handles_.lookupAs<PrimitiveNode>(handle); }

        bool getCursorVisible() override;

        float getCursorX() override;

        float getCursorY() override;

        bool getCursorHovered() override;

    private:
        void destroyDetachedNodes();

        void destroySubtree(PrimitiveNode *n);

        void destroySingle(PrimitiveNode *n);

        void bindSpans(PrimitiveNode *node);

        void noteGeometryChanged();

        PrimitiveNode *scrollable(uint32_t handle);

        const PrimitiveNode::Layout &layoutOf(uint32_t handle);

        void smoothScroll(PrimitiveNode *node, float x, float y);

        void notifyDestroySubtree(PrimitiveNode *n);

        std::unordered_map<const PrimitiveNode *, std::unique_ptr<PrimitiveNode>> nodes_;
        HandleTable handles_;
        NodeTrackers trackers_;
        Layout layout_;
        std::unique_ptr<PrimitiveNode> root_;
        InputRouter *input_ = nullptr;
        bool redrawRequested_ = false;
    };
}

#endif
