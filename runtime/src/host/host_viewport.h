#ifndef CREACT_HOST_HOST_VIEWPORT_H
#define CREACT_HOST_HOST_VIEWPORT_H

#include "creact/creact.hpp"

#include <string>

namespace creact {
    struct SafeAreaInsets {
        float top = 0.0f;
        float right = 0.0f;
        float bottom = 0.0f;
        float left = 0.0f;
    };

    class HostViewport {
    public:
        explicit HostViewport(const Host::CreateInfo &info) : info_(info) {}

        void setPhysicalSafeArea(const SafeAreaInsets &insets) { physicalSafeArea_ = insets; }

        void setPhysicalSoftKeyboardInset(float bottom) { physicalSoftKeyboardInset_ = bottom; }

        float softKeyboardInset() const;

        float visibleBottom() const;

        std::string toJSON() const;

    private:
        const Host::CreateInfo &info_;
        SafeAreaInsets physicalSafeArea_;
        float physicalSoftKeyboardInset_ = 0.0f;
    };
}

#endif
