#ifndef CREACT_ENGINE_PRIMITIVE_DRIVER_H
#define CREACT_ENGINE_PRIMITIVE_DRIVER_H

#include "render/primitive_node.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact {
    class IPrimitiveDriver {
    public:
        virtual ~IPrimitiveDriver() = default;

        virtual uint32_t createPrimitive(const char *type, const char *propsJSON, size_t len) = 0;

        virtual void destroyPrimitive(uint32_t handle) = 0;

        virtual void setProps(uint32_t handle, const char *propsJSON, size_t len) = 0;

        virtual void setPropsDecoded(uint32_t handle, const PropMap &props,
                                     const std::vector<std::string> *classNames) {}

        virtual void appendChild(uint32_t parent, uint32_t child) = 0;

        virtual void removeChild(uint32_t parent, uint32_t child) = 0;

        virtual void insertBefore(uint32_t parent, uint32_t child, uint32_t before) = 0;

        virtual void setRoot(uint32_t handle) = 0;

        virtual void scrollBy(uint32_t handle, float dx, float dy) = 0;

        virtual void scrollTo(uint32_t handle, float x, float y) = 0;

        virtual void smoothScrollTo(uint32_t handle, float x, float y) {}

        virtual bool setPointerCapture(uint32_t handle, uint32_t pointerId, bool capture) { return false; }

        virtual float getScrollX(uint32_t handle) = 0;

        virtual float getScrollY(uint32_t handle) = 0;

        virtual float getContentWidth(uint32_t handle) = 0;

        virtual float getContentHeight(uint32_t handle) = 0;

        virtual float getViewportWidth(uint32_t handle) = 0;

        virtual float getViewportHeight(uint32_t handle) = 0;

        virtual void setFocus(uint32_t handle) = 0;

        struct NodeRect {
            float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
        };

        virtual std::optional<NodeRect> getNodeRect(uint32_t handle) = 0;

        struct LayoutBox {
            float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
            float border[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            float padding[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        };

        virtual std::optional<LayoutBox> getNodeLayoutBox(uint32_t handle) { return std::nullopt; }

        struct WindowState {
            bool focused = true;
            bool hidden = false;
        };

        virtual std::optional<WindowState> getWindowState() { return std::nullopt; }

        virtual bool getCursorVisible() = 0;

        virtual float getCursorX() = 0;

        virtual float getCursorY() = 0;

        virtual bool getCursorHovered() = 0;

        virtual PrimitiveNode *nodeForHandle(uint32_t handle) { return nullptr; }
    };
}

#endif
