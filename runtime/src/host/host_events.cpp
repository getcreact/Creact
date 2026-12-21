#include "host/host_impl.h"

#include "input/router.h"

#include <string>

namespace creact {
    bool HostImpl::handleEvent(const creact_event &ev) {
        applyLifecycle(ev);
        notePixelDensityChange(ev);
        if (!open_ || !input_.router()) return false;

        markEventRedraw(ev);

        return input_.router()->handleEvent(ev, info_.logicalWidth, info_.logicalHeight, surface_.swapchainW,
                                            surface_.swapchainH);
    }

    void HostImpl::applyLifecycle(const creact_event &ev) {
        switch (ev.type) {
            case CREACT_EVENT_APP_WILL_SUSPEND: surfaceLost(); break;
            case CREACT_EVENT_APP_DID_RESUME: surfaceRestored(nullptr); break;
            case CREACT_EVENT_APP_LOW_MEMORY:
                if (frame_.renderer()) frame_.renderer()->invalidateTexture(std::string());

                break;
            default: break;
        }
    }

    void HostImpl::notePixelDensityChange(const creact_event &ev) {
        switch (ev.type) {
            case CREACT_EVENT_WINDOW_RESIZED:
            case CREACT_EVENT_WINDOW_SCALE_CHANGED:
            case CREACT_EVENT_WINDOW_DISPLAY_CHANGED: input_.invalidatePointerDensity(); break;
            default: break;
        }
    }

    void HostImpl::markEventRedraw(const creact_event &ev) {
        switch (ev.type) {
            case CREACT_EVENT_WINDOW_EXPOSED:
            case CREACT_EVENT_WINDOW_SCALE_CHANGED:
            case CREACT_EVENT_WINDOW_RESIZED:
            case CREACT_EVENT_WINDOW_DISPLAY_CHANGED:
            case CREACT_EVENT_WINDOW_SAFE_AREA_CHANGED:
            case CREACT_EVENT_APP_FOREGROUND:
            case CREACT_EVENT_APP_DID_RESUME: frame_.requestRedraw(); break;
            case CREACT_EVENT_WINDOW_OCCLUDED:
            case CREACT_EVENT_APP_BACKGROUND: break;
            default:
                if (!InputRouter::reportsVisualChange(static_cast<creact_event_type>(ev.type))) frame_.requestRedraw();

                break;
        }
    }
}
