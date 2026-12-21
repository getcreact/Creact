#include "layout/paint/paint_handlers.h"

#include "diagnostics/log.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_parts.h"

#include <optional>
#include <string>
#include <vector>

namespace creact {
    namespace {
        constexpr CssKeyword<OverscrollBehavior> kOverscroll[] = {
            {"auto", OverscrollBehavior::Auto},
            {"contain", OverscrollBehavior::Contain},
            {"none", OverscrollBehavior::None},
        };

        constexpr CssKeyword<TouchAction> kTouchActions[] = {
            {"auto", TouchAction::Auto},
            {"none", TouchAction::None},
            {"manipulation", TouchAction::Manipulation},
        };

        constexpr CssKeyword<TouchAction> kTouchGestures[] = {
            {"pan-x", TouchAction::PanX},           {"pan-left", TouchAction::PanX}, {"pan-right", TouchAction::PanX},
            {"pan-y", TouchAction::PanY},           {"pan-up", TouchAction::PanY},   {"pan-down", TouchAction::PanY},
            {"pinch-zoom", TouchAction::PinchZoom},
        };

        std::vector<std::string_view> words(const PropValue &v) {
            const auto *s = std::get_if<std::string>(&v);

            return s ? cssSplitTop(*s) : std::vector<std::string_view>{};
        }

        bool isOnly(const std::vector<std::string_view> &w, const char *keyword) {
            return w.size() == 1 && cssIs(w[0], keyword);
        }

        void warnValue(const char *key, const PropValue &v) {
            const auto *s = std::get_if<std::string>(&v);
            warnPaintValue(key, s ? *s : std::string("?"));
        }

        std::optional<OverscrollBehavior> overscrollOf(std::string_view word) {
            return cssKeyword<OverscrollBehavior>(word, kOverscroll);
        }

        void applyOverscrollAxis(PrimitiveNode *node, const PropValue &v, const char *key, bool xAxis) {
            const std::vector<std::string_view> w = words(v);
            const std::optional<OverscrollBehavior> behavior = w.size() == 1 ? overscrollOf(w[0]) : std::nullopt;
            if (!isReset(v) && !behavior) {
                warnValue(key, v);

                return;
            }

            (xAxis ? node->scroll.style.overscrollX
                   : node->scroll.style.overscrollY) = behavior.value_or(OverscrollBehavior::Auto);
        }

        std::optional<TouchAction> gestureBits(const std::vector<std::string_view> &w) {
            TouchAction bits = TouchAction::None;
            for (std::string_view word: w) {
                const std::optional<TouchAction> gesture = cssKeyword<TouchAction>(word, kTouchGestures);
                if (!gesture) return std::nullopt;

                bits |= *gesture;
            }

            if (bits == TouchAction::None) return std::nullopt;

            return bits;
        }

        std::optional<TouchAction> touchActionOf(const std::vector<std::string_view> &w) {
            if (w.size() == 1) {
                if (const std::optional<TouchAction> action = cssKeyword<TouchAction>(w[0], kTouchActions)) {
                    return action;
                }
            }

            return gestureBits(w);
        }
    }

    void applyOverscrollBehavior(PrimitiveNode *node, const PropValue &v) {
        ScrollStyle &s = node->scroll.style;
        if (isReset(v)) {
            s.overscrollX = s.overscrollY = OverscrollBehavior::Auto;

            return;
        }

        const std::vector<std::string_view> w = words(v);
        const std::optional<OverscrollBehavior> x = w.empty() || w.size() > 2 ? std::nullopt : overscrollOf(w[0]);
        const std::optional<OverscrollBehavior> y = w.size() == 2 ? overscrollOf(w[1]) : x;
        if (!x || !y) {
            warnValue("overscrollBehavior", v);

            return;
        }

        s.overscrollX = *x;
        s.overscrollY = *y;
    }

    void applyOverscrollBehaviorX(PrimitiveNode *node, const PropValue &v) {
        applyOverscrollAxis(node, v, "overscrollBehaviorX", true);
    }

    void applyOverscrollBehaviorY(PrimitiveNode *node, const PropValue &v) {
        applyOverscrollAxis(node, v, "overscrollBehaviorY", false);
    }

    void applyScrollBehavior(PrimitiveNode *node, const PropValue &v) {
        const std::vector<std::string_view> w = words(v);
        if (isReset(v) || isOnly(w, "auto") || isOnly(w, "smooth")) node->scroll.style.smooth = isOnly(w, "smooth");
        else warnValue("scrollBehavior", v);
    }

    void applyTouchAction(PrimitiveNode *node, const PropValue &v) {
        const std::optional<TouchAction> action = isReset(v) ? TouchAction::Auto : touchActionOf(words(v));
        if (action) node->scroll.style.touchAction = *action;
        else warnValue("touchAction", v);
    }

    void applyScrollY(PrimitiveNode *node, const PropValue &v) {
        const auto *d = std::get_if<double>(&v);
        if (!d) {
            if (!isReset(v)) warnValue("scrollY", v);

            return;
        }

        node->layout.scrollY = clampToFloat(*d);
        node->layout.scrollVelocity = 0.0f;
        if (node->scroll.hasMotion()) node->scroll.editMotion().animY.active = false;
    }

    void applyUserSelect(PrimitiveNode *, const PropValue &v) {
        const std::vector<std::string_view> w = words(v);
        if (isReset(v) || isOnly(w, "none") || isOnly(w, "auto")) return;

        const std::string first = w.empty() ? std::string("?") : std::string(w[0]);
        diag::warnOnce("style-key:userSelect",
                       "creact: user-select: static text is not selectable natively; only "
                       "none/auto are honored (got \"%s\")",
                       first.c_str());
    }
}
