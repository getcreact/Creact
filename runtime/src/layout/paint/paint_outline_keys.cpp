#include "layout/paint/paint_handlers.h"

#include "layout/paint/paint_outline_values.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_parts.h"
#include "render/style/css_scan.h"

#include <optional>
#include <string>

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;

        void setOutlineCurrentColor(Paint &p, bool on) {
            p.outlineColorSet = !on;
        }

        bool applyColorValue(Paint &p, const PropValue &v) {
            if (const auto *s = std::get_if<std::string>(&v); s && isCurrentColorKeyword(*s)) {
                setOutlineCurrentColor(p, true);

                return true;
            }

            const std::optional<Color> c = colorOf(v);
            if (!c) return false;

            p.outlineColor = *c;
            setOutlineCurrentColor(p, false);

            return true;
        }

        void resetColor(Paint &p) {
            p.outlineColor = kTransparent;
            setOutlineCurrentColor(p, true);
        }

        void writeOutline(Paint &p, const OutlineParts &parts, bool authored) {
            p.outlineStyleSet = authored;
            p.outlineStyle = parts.style.code;
            p.fx.outlineStyle = parts.style.full;
            p.outlineWidth = parts.width;
            if (!parts.color) {
                resetColor(p);

                return;
            }

            p.outlineColor = *parts.color;
            setOutlineCurrentColor(p, false);
        }
    }

    void applyOutlineStyle(PrimitiveNode *node, const PropValue &v) {
        Paint &p = node->paint;
        if (isReset(v)) {
            p.outlineStyleSet = false;
            p.outlineStyle = OutlineMode::None;
            p.fx.outlineStyle = BorderStyle::None;

            return;
        }

        const auto *s = std::get_if<std::string>(&v);
        const std::optional<OutlineStyle> style = s ? outlineStyleOf(*s) : std::nullopt;
        if (!style) warnRejectedValue("outlineStyle", v);

        const OutlineStyle chosen = style.value_or(OutlineStyle{});
        p.outlineStyleSet = style.has_value();
        p.outlineStyle = chosen.code;
        p.fx.outlineStyle = chosen.full;
    }

    void applyOutlineWidth(PrimitiveNode *node, const PropValue &v) {
        Paint &p = node->paint;
        if (isReset(v)) {
            p.outlineWidth = kMediumOutlineWidth;

            return;
        }

        const std::optional<float> width = outlineLengthOf(v);
        const bool valid = width && *width >= 0.0f;
        if (!valid) warnRejectedValue("outlineWidth", v);

        p.outlineWidth = valid ? *width : kMediumOutlineWidth;
    }

    void applyOutlineOffset(PrimitiveNode *node, const PropValue &v) {
        Paint &p = node->paint;
        if (isReset(v)) {
            p.outlineOffset = 0.0f;

            return;
        }

        const std::optional<float> offset = outlineLengthOf(v);
        if (!offset) warnRejectedValue("outlineOffset", v);

        p.outlineOffset = offset.value_or(0.0f);
    }

    void applyOutlineColor(PrimitiveNode *node, const PropValue &v) {
        Paint &p = node->paint;
        if (isReset(v)) {
            resetColor(p);

            return;
        }

        if (const auto *s = std::get_if<std::string>(&v); s && (cssIs(*s, "auto") || cssIs(*s, "invert"))) {
            resetColor(p);

            return;
        }

        if (applyColorValue(p, v)) return;

        warnRejectedValue("outlineColor", v);
        resetColor(p);
    }

    void applyOutline(PrimitiveNode *node, const PropValue &v) {
        const std::optional<OutlineParts> parts = outlineOf(v);
        if (!parts) warnRejectedValue("outline", v);

        writeOutline(node->paint, parts.value_or(OutlineParts{}), parts.has_value() && !isReset(v));
    }
}
