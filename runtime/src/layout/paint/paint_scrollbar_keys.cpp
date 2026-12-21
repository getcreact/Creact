#include "layout/paint/paint_handlers.h"

#include "core/ascii.h"
#include "diagnostics/log.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_parts.h"

#include <optional>
#include <string>

namespace creact {
    namespace {
        void warnValue(const char *key, const PropValue &v, const char *expected) {
            const auto *s = std::get_if<std::string>(&v);
            const std::string text = s ? *s : std::string("<non-string>");
            diag::warnOnce(std::string(key) + ":" + text, "creact: %s: '%s' is not %s", key, text.c_str(), expected);
        }

        std::string lowered(const PropValue &v) {
            const auto *s = std::get_if<std::string>(&v);
            return asciiLowered(s ? *s : std::string());
        }
    }

    void applyScrollbarWidth(PrimitiveNode *node, const PropValue &v) {
        static constexpr CssKeyword<ScrollbarWidth> kWidths[] = {
            {"auto", ScrollbarWidth::Auto},
            {"thin", ScrollbarWidth::Thin},
            {"none", ScrollbarWidth::None},
        };
        const std::optional<ScrollbarWidth> width = propKeyword<ScrollbarWidth>(v, kWidths);
        node->scroll.style.scrollbarWidth = width.value_or(ScrollbarWidth::Auto);
        if (!isReset(v) && !width) {
            warnValue("scrollbarWidth", v, "auto, thin or none; using auto");
        }
    }

    void applyScrollbarColor(PrimitiveNode *node, const PropValue &v) {
        ScrollStyle &style = node->scroll.style;
        style.scrollbarColorSet = false;
        style.scrollbarThumb = kTransparent;
        style.scrollbarTrack = kTransparent;
        const auto *s = std::get_if<std::string>(&v);
        if (isReset(v) || (s && cssIs(*s, "auto"))) return;

        const std::vector<std::string_view> colors = s ? cssSplitTop(*s) : std::vector<std::string_view>{};
        const std::optional<Color> thumb = colors.size() == 2 ? Color::parseCSS(colors[0]) : std::nullopt;
        const std::optional<Color> track = colors.size() == 2 ? Color::parseCSS(colors[1]) : std::nullopt;
        if (thumb && track) {
            style.scrollbarColorSet = true;
            style.scrollbarThumb = *thumb;
            style.scrollbarTrack = *track;

            return;
        }

        warnValue("scrollbarColor", v, "auto or two colors; using the platform colors");
    }

    void applyScrollbarGutter(PrimitiveNode *, const PropValue &v) {
        const std::string s = lowered(v);
        if (isReset(v) || s == "auto") return;

        if (s != "stable" && s != "stable both-edges" && s != "both-edges stable") {
            warnValue("scrollbarGutter", v, "auto, stable or stable both-edges; using auto");

            return;
        }

        diag::warnOnce("scrollbarGutter-stable",
                       "creact: scrollbarGutter: %s is not honored: creact draws scrollbars over the content and "
                       "never reserves layout space for them, so there is no gutter to keep stable",
                       s.c_str());
    }
}
