#include "host/host_impl.h"

#include "host/platform_conventions.h"
#include "host/platform_locale.h"
#include "input/router.h"

#include <cmath>
#include <string>
#include <utility>

namespace creact {
    void HostImpl::resize(int w, int h, float scale) {
        if (info_.logicalWidth == w && info_.logicalHeight == h && info_.deviceScale == scale) return;

        info_.logicalWidth = w;
        info_.logicalHeight = h;
        info_.deviceScale = scale;
        input_.invalidatePointerDensity();
        frame_.requestRedraw();
        frame_.resizeRenderer(w, h, scale);
        tree_.layout().markDirty();
        script_.pushViewport();
    }

    void HostImpl::setSafeArea(const SafeAreaInsets &insets) {
        viewport_.setPhysicalSafeArea(insets);
        frame_.requestRedraw();
        script_.pushViewport();
    }

    void HostImpl::setSoftKeyboardInset(float bottom) {
        if (!std::isfinite(bottom) || bottom < 0.0f) {
            errors_.record("creact_host_set_soft_keyboard_inset: invalid inset " + std::to_string(bottom));

            return;
        }

        const float before = viewport_.softKeyboardInset();
        viewport_.setPhysicalSoftKeyboardInset(bottom);
        if (viewport_.softKeyboardInset() > before && input_.router()) {
            input_.router()->revealFocusedFieldAbove(viewport_.visibleBottom());
        }

        frame_.requestRedraw();
        script_.pushViewport();
    }

    void HostImpl::setColorScheme(int32_t scheme) {
        if (scheme != CREACT_COLOR_SCHEME_LIGHT && scheme != CREACT_COLOR_SCHEME_DARK) {
            errors_.record("creact_host_set_color_scheme: unknown scheme " + std::to_string(scheme));

            return;
        }

        requestedConventions_.colorScheme = static_cast<creact_color_scheme>(scheme);
        applyConventions(resolveRequestedConventions(nullptr));
    }

    void HostImpl::setPlatformConventions(const PlatformConventions &conventions) {
        requestedConventions_ = conventions;
        applyConventions(resolveRequestedConventions("creact_host_set_platform_conventions"));
    }

    PlatformConventions HostImpl::resolveRequestedConventions(const char *problemSource) {
        std::string problems;
        PlatformConventions resolved = resolvePlatformConventions(withOsLocale(requestedConventions_), &problems);
        if (problemSource && !problems.empty()) errors_.record(std::string(problemSource) + ": " + problems);

        return resolved;
    }

    void HostImpl::applyConventions(PlatformConventions resolved) {
        if (resolved == info_.conventions) return;

        info_.conventions = std::move(resolved);
        applyConventionEffects();
        frame_.requestRedraw();
        script_.pushViewport();
    }

    void HostImpl::applyConventionEffects() {
        tree_.trackers().caretBlink().setIntervalMs(info_.conventions.caretBlinkMs);
        tree_.trackers().caretBlink().setTimeoutMs(info_.conventions.caretBlinkTimeoutMs);
        input_.applyConventions();
        tree_.layout().setMotionDurationScale(info_.conventions.animationScale);
        frame_.followSystemFonts();
    }
}
