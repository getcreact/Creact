#include "layout/paint/paint_handlers.h"

#include "layout/paint/border_geometry.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_number.h"
#include "render/style/css_parts.h"

#include <optional>
#include <string>
#include <vector>

namespace creact {
    namespace {
        void expandCornerShorthand(const CornerRadius (&v)[4], int n, CornerRadius (&out)[4]) {
            const CornerRadius &tl = v[0];
            const CornerRadius &tr = n > 1 ? v[1] : tl;
            const CornerRadius &br = n > 2 ? v[2] : tl;
            const CornerRadius &bl = n > 3 ? v[3] : tr;
            out[0] = tl;
            out[1] = tr;
            out[2] = br;
            out[3] = bl;
        }

        std::optional<CornerRadius> cornerRadiusOf(const PropValue &v) {
            if (const auto *d = std::get_if<double>(&v)) return CornerRadius{clampToFloat(*d), false};

            const auto *s = std::get_if<std::string>(&v);
            CornerRadius parsed[4];
            if (!s || parseCornerList(*s, parsed) < 1) return std::nullopt;

            return parsed[0];
        }

        bool parseBorderStyles(std::string_view value, BorderStyle (&out)[4]) {
            std::vector<BorderStyle> parsed;
            for (std::string_view word: cssSplitTop(value)) {
                const std::optional<BorderStyle> style = parseBorderStyle(word);
                if (!style) return false;

                parsed.push_back(*style);
            }

            if (parsed.empty() || parsed.size() > 4) return false;

            expandSides<BorderStyle>(parsed, out);

            return true;
        }
    }

    void applyBorderWidth(PrimitiveNode *node, const PropValue &v) {
        if (const auto *d = std::get_if<double>(&v)) writeBorderWidth(node, clampToFloat(*d));
        else if (isReset(v)) writeBorderWidth(node, 0.0f);
    }

    void applyBorderSideWidth(PrimitiveNode *node, BorderSide side, const PropValue &v) {
        if (const auto *d = std::get_if<double>(&v)) writeBorderSideWidth(node, side, clampToFloat(*d));
        else if (isReset(v)) writeBorderSideWidth(node, side, kUnsetSideWidth);
    }

    void applyBorderStyle(PrimitiveNode *node, const PropValue &v) {
        const auto *s = std::get_if<std::string>(&v);
        if (!s && !isReset(v)) return;

        BorderStyle styles[4] = {
            BorderStyle::Initial, BorderStyle::Initial, BorderStyle::Initial, BorderStyle::Initial
        };
        if (s && !parseBorderStyles(*s, styles)) warnRejectedValue("borderStyle", v);

        for (BorderSide side: {BorderSide::Top, BorderSide::Right, BorderSide::Bottom, BorderSide::Left}) {
            writeBorderStyle(node, side, styles[sideIndex(side)]);
        }
    }

    void applyBorderSideStyle(PrimitiveNode *node, BorderSide side, const PropValue &v) {
        static constexpr const char *kNames[] = {
            "borderTopStyle", "borderRightStyle", "borderBottomStyle", "borderLeftStyle"
        };
        const auto *s = std::get_if<std::string>(&v);
        if (!s && !isReset(v)) return;

        const std::optional<BorderStyle> style = s ? parseBorderStyle(*s) : std::nullopt;
        if (s && !style) warnRejectedValue(kNames[sideIndex(side)], v);

        writeBorderStyle(node, side, style.value_or(BorderStyle::Initial));
    }

    void applyBorderRadius(PrimitiveNode *node, const PropValue &v) {
        CornerRadius radii[4];
        if (const auto *d = std::get_if<double>(&v)) {
            const CornerRadius r{clampToFloat(*d), false};
            writeCornerRadii(node, {r, r, r, r});

            return;
        }

        CornerRadius parsed[4];
        const auto *s = std::get_if<std::string>(&v);
        const int n = s ? parseCornerList(*s, parsed) : 0;
        if (n > 0) expandCornerShorthand(parsed, n, radii);
        else warnRejectedValue("borderRadius", v);

        writeCornerRadii(node, radii);
    }

    void applyCornerRadius(PrimitiveNode *node, Corner corner, const PropValue &v) {
        static constexpr const char *kNames[] = {
            "borderTopLeftRadius", "borderTopRightRadius", "borderBottomRightRadius", "borderBottomLeftRadius"
        };
        const std::optional<CornerRadius> r = cornerRadiusOf(v);
        if (!r) warnRejectedValue(kNames[cornerIndex(corner)], v);

        writeCornerRadius(node, corner, r.value_or(CornerRadius{}));
    }
}
