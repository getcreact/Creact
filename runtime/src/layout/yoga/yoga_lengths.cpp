#include "layout/yoga/yoga_lengths.h"

#include "core/strtod.h"
#include "layout/yoga/layout_warn.h"
#include "layout/yoga/length_expr.h"
#include "layout/yoga/length_parse.h"
#include "render/style/css_number.h"

#include <optional>
#include <string>

namespace creact {
    namespace {
        Length decodeNumberPrefix(const std::string &t) {
            if (!t.empty() && t.back() == '%')
                return {LengthUnit::Percent, clampToFloat(parseDecimal(t.c_str(), nullptr))};

            char *endp = nullptr;
            const double f = parseDecimal(t.c_str(), &endp);
            if (endp && endp != t.c_str()) return {LengthUnit::Point, clampToFloat(f)};

            return {};
        }

        Length classify(LengthExpr &&e) {
            if (e.isLinear() && !e.linear.usesViewport()) {
                const LengthTerms &t = e.linear;
                if (t.percent == 0.0f) return {LengthUnit::Point, t.px};

                if (t.px == 0.0f) return {LengthUnit::Percent, t.percent};

                Length l{LengthUnit::Mixed, 0};
                l.mixed = LengthPercentage{t.percent, t.px};

                return l;
            }

            Length l{LengthUnit::Expr, 0};
            l.expr = std::make_shared<const LengthExpr>(std::move(e));

            return l;
        }

        Length decodeString(const std::string &t) {
            if (t == "auto") return {LengthUnit::Auto, 0};

            if (std::optional<LengthExpr> e = parseLengthExpr(t)) return classify(std::move(*e));

            const std::string message = "a length the layout cannot read is used as far as it parses: \"" + t + "\"";
            warnLayoutOnce("length:" + t, message.c_str());

            return decodeNumberPrefix(t);
        }

        template<class Point, class Percent, class Auto, class Reset>
        void applyLength(const Length &l, Point point, Percent percent, Auto autoFn, Reset reset) {
            switch (l.unit) {
                case LengthUnit::Point: point(l.value); break;
                case LengthUnit::Percent: percent(l.value); break;
                case LengthUnit::Auto: autoFn(); break;
                case LengthUnit::Reset: reset(); break;
                case LengthUnit::Mixed:
                case LengthUnit::Expr:
                case LengthUnit::Invalid: break;
            }
        }

        void ignore() {
        }
    }

    Length decodeLength(const PropValue &v) {
        if (std::holds_alternative<std::monostate>(v)) return {LengthUnit::Reset, 0};

        if (const auto *d = std::get_if<double>(&v)) return {LengthUnit::Point, clampToFloat(*d)};

        if (const auto *s = std::get_if<std::string>(&v)) return decodeString(*s);

        return {};
    }

    void setPadding(YGNodeRef n, YGEdge edge, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetPadding(n, edge, f); },
            [&](float f) { YGNodeStyleSetPaddingPercent(n, edge, f); }, ignore,
            [&] { YGNodeStyleSetPadding(n, edge, YGUndefined); });
    }

    void setMargin(YGNodeRef n, YGEdge edge, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetMargin(n, edge, f); },
            [&](float f) { YGNodeStyleSetMarginPercent(n, edge, f); }, [&] { YGNodeStyleSetMarginAuto(n, edge); },
            [&] { YGNodeStyleSetMargin(n, edge, YGUndefined); });
    }

    void setPosition(YGNodeRef n, YGEdge edge, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetPosition(n, edge, f); },
            [&](float f) { YGNodeStyleSetPositionPercent(n, edge, f); }, ignore,
            [&] { YGNodeStyleSetPosition(n, edge, YGUndefined); });
    }

    void setWidth(YGNodeRef n, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetWidth(n, f); }, [&](float f) { YGNodeStyleSetWidthPercent(n, f); },
            [&] { YGNodeStyleSetWidthAuto(n); }, [&] { YGNodeStyleSetWidthAuto(n); });
    }

    void setHeight(YGNodeRef n, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetHeight(n, f); }, [&](float f) { YGNodeStyleSetHeightPercent(n, f); },
            [&] { YGNodeStyleSetHeightAuto(n); }, [&] { YGNodeStyleSetHeightAuto(n); });
    }

    void setMinWidth(YGNodeRef n, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetMinWidth(n, f); }, [&](float f) { YGNodeStyleSetMinWidthPercent(n, f); },
            ignore, [&] { YGNodeStyleSetMinWidth(n, YGUndefined); });
    }

    void setMinHeight(YGNodeRef n, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetMinHeight(n, f); }, [&](float f) { YGNodeStyleSetMinHeightPercent(n, f); },
            ignore, [&] { YGNodeStyleSetMinHeight(n, YGUndefined); });
    }

    void setMaxWidth(YGNodeRef n, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetMaxWidth(n, f); }, [&](float f) { YGNodeStyleSetMaxWidthPercent(n, f); },
            ignore, [&] { YGNodeStyleSetMaxWidth(n, YGUndefined); });
    }

    void setMaxHeight(YGNodeRef n, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetMaxHeight(n, f); }, [&](float f) { YGNodeStyleSetMaxHeightPercent(n, f); },
            ignore, [&] { YGNodeStyleSetMaxHeight(n, YGUndefined); });
    }

    void setFlexBasis(YGNodeRef n, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetFlexBasis(n, f); }, [&](float f) { YGNodeStyleSetFlexBasisPercent(n, f); },
            [&] { YGNodeStyleSetFlexBasisAuto(n); }, [&] { YGNodeStyleSetFlexBasisAuto(n); });
    }

    void setGap(YGNodeRef n, YGGutter gutter, const Length &l) {
        applyLength(
            l, [&](float f) { YGNodeStyleSetGap(n, gutter, f); },
            [&](float f) { YGNodeStyleSetGapPercent(n, gutter, f); }, ignore,
            [&] { YGNodeStyleSetGap(n, gutter, YGUndefined); });
    }
}
