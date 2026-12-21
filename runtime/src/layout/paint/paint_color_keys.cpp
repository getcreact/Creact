#include "layout/paint/paint_handlers.h"

#include "layout/inheritance.h"
#include "layout/paint/paint_bits.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_scan.h"

#include <optional>
#include <string>

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;
        using CurrentColor = Paint::CurrentColor;
        using BorderSideColor = Paint::BorderSideColor;

        struct SideColorTarget {
            Color *color;
            CurrentColor currentColorBit;
            BorderSideColor setBit;
        };

        SideColorTarget sideColorTarget(Paint &p, BorderSide side) {
            switch (side) {
                case BorderSide::Top: return {&p.borderTopC, CurrentColor::BorderTopColor, BorderSideColor::Top};
                case BorderSide::Right:
                    return {&p.borderRightC, CurrentColor::BorderRightColor, BorderSideColor::Right};
                case BorderSide::Bottom:
                    return {&p.borderBottomC, CurrentColor::BorderBottomColor, BorderSideColor::Bottom};
                case BorderSide::Left: break;
            }

            return {&p.borderLeftC, CurrentColor::BorderLeftColor, BorderSideColor::Left};
        }

        bool isCurrentColor(const PropValue &v) {
            const auto *s = std::get_if<std::string>(&v);

            return s && isCurrentColorKeyword(*s);
        }

        constexpr CurrentColor kBorderAccentBits = CurrentColor::BorderAccent | CurrentColor::BorderAccentText;

        constexpr CurrentColor kBorderKeywordBits = CurrentColor::BorderColor | kBorderAccentBits;

        CurrentColor borderAccentBit(const PropValue &v) {
            const auto *s = std::get_if<std::string>(&v);
            if (!s) return CurrentColor::None;

            if (isAccentColorKeyword(*s)) return CurrentColor::BorderAccent;

            return isAccentColorTextKeyword(*s) ? CurrentColor::BorderAccentText : CurrentColor::None;
        }

        void applyTrackedColor(Paint &p, Color *dst, CurrentColor ccBit, const Color &resetTo, const PropValue &v) {
            if (isCurrentColor(v)) {
                setCurrentColorBit(p, ccBit, true);
            } else if (const std::optional<Color> c = colorOf(v)) {
                *dst = *c;
                setCurrentColorBit(p, ccBit, false);
            } else if (isReset(v)) {
                *dst = resetTo;
                setCurrentColorBit(p, ccBit, false);
            }
        }
    }

    void applyTextColor(PrimitiveNode *node, const PropValue &v) {
        if (const std::optional<Color> c = colorOf(v)) {
            node->paint.textColor = *c;
            orExplicitMask(node, PaintBits::TextColor);
        } else if (isReset(v)) {
            node->paint.textColor = kDefaultTextColor;
            clearExplicitMask(node, PaintBits::TextColor);
        }
    }

    void applyBorderColor(PrimitiveNode *node, const PropValue &v) {
        auto &p = node->paint;
        const CurrentColor accentBit = borderAccentBit(v);
        if (accentBit != CurrentColor::None) {
            setCurrentColorBit(p, kBorderKeywordBits, false);
            setCurrentColorBit(p, accentBit, true);

            return;
        }

        if (isCurrentColor(v) || colorOf(v) || isReset(v)) setCurrentColorBit(p, kBorderAccentBits, false);

        applyTrackedColor(p, &p.borderColor, CurrentColor::BorderColor, kTransparent, v);
    }

    void applyBorderSideColor(PrimitiveNode *node, BorderSide side, const PropValue &v) {
        auto &p = node->paint;
        const SideColorTarget t = sideColorTarget(p, side);
        const bool assigns = isCurrentColor(v) || colorOf(v).has_value();
        applyTrackedColor(p, t.color, t.currentColorBit, kTransparent, v);
        if (assigns) p.borderSideColorSet = p.borderSideColorSet | t.setBit;
        else if (isReset(v)) p.borderSideColorSet = p.borderSideColorSet & ~t.setBit;
    }

    void applyImageTint(PrimitiveNode *node, const PropValue &v) {
        if (isReset(v) && !node->hasMedia()) {
            setCurrentColorBit(node->paint, CurrentColor::ImageTint, false);

            return;
        }

        applyTrackedColor(node->paint, &node->editMedia().imageTint, CurrentColor::ImageTint, kDefaultImageTint, v);
    }

    void applyPlaceholderColor(PrimitiveNode *node, const PropValue &v) {
        if (const std::optional<Color> c = colorOf(v)) node->editInput().placeholderColor = *c;
        else if (isReset(v) && node->hasInput()) node->editInput().placeholderColor = kDefaultPlaceholderColor;
    }

    void applySelectionColor(PrimitiveNode *node, const PropValue &v) {
        if (const std::optional<Color> c = colorOf(v)) node->editInput().selectionColor = *c;
        else if (isReset(v) && node->hasInput()) node->editInput().selectionColor = kDefaultSelectionColor;
    }
}
