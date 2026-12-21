#ifndef CREACT_TESTS_UNIT_NULL_DRIVER_H
#define CREACT_TESTS_UNIT_NULL_DRIVER_H

#include "engine/primitive_driver.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace creact::test {
    class NullDriver : public creact::IPrimitiveDriver {
    public:
        uint32_t createPrimitive(const char *, const char *, size_t) override { return 0; }

        void destroyPrimitive(uint32_t) override {}

        void setProps(uint32_t, const char *, size_t) override {}

        void appendChild(uint32_t, uint32_t) override {}

        void removeChild(uint32_t, uint32_t) override {}

        void insertBefore(uint32_t, uint32_t, uint32_t) override {}

        void setRoot(uint32_t) override {}

        void scrollBy(uint32_t, float, float) override {}

        void scrollTo(uint32_t, float, float) override {}

        float getScrollX(uint32_t) override { return 0.0f; }

        float getScrollY(uint32_t) override { return 0.0f; }

        float getContentWidth(uint32_t) override { return 0.0f; }

        float getContentHeight(uint32_t) override { return 0.0f; }

        float getViewportWidth(uint32_t) override { return 0.0f; }

        float getViewportHeight(uint32_t) override { return 0.0f; }

        void setFocus(uint32_t) override {}

        std::optional<NodeRect> getNodeRect(uint32_t) override { return std::nullopt; }

        bool getCursorVisible() override { return false; }

        float getCursorX() override { return 0.0f; }

        float getCursorY() override { return 0.0f; }

        bool getCursorHovered() override { return false; }
    };
}

#endif
