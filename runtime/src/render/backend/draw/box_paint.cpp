#include "render/backend/draw/box_paint.h"

#include "layout/paint/border_geometry.h"

#include <algorithm>
#include <iterator>

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;
        using CurrentColor = Paint::CurrentColor;
        using BorderSideColor = Paint::BorderSideColor;

        struct SideColorKeys {
            BorderSideColor colorSet;
            CurrentColor current;
            const Color Paint::*own;
        };

        constexpr SideColorKeys kSideColorKeys[4] = {
            {BorderSideColor::Top, CurrentColor::BorderTopColor, &Paint::borderTopC},
            {BorderSideColor::Right, CurrentColor::BorderRightColor, &Paint::borderRightC},
            {BorderSideColor::Bottom, CurrentColor::BorderBottomColor, &Paint::borderBottomC},
            {BorderSideColor::Left, CurrentColor::BorderLeftColor, &Paint::borderLeftC},
        };

        Color colorOrCurrent(const Paint &p, CurrentColor currentColorBit, const Color &own) {
            return has(p.currentColorMask, currentColorBit) ? p.textColor : own;
        }

        Color uniformBorderColor(const Paint &p) {
            if (has(p.currentColorMask, CurrentColor::BorderAccent)) return p.fx.accent;

            if (has(p.currentColorMask, CurrentColor::BorderAccentText)) return textColorOn(p.fx.accent);

            return colorOrCurrent(p, CurrentColor::BorderColor, p.borderColor);
        }

        Color sideColor(const Paint &p, const SideColorKeys &keys, const Color &uniform) {
            if (!has(p.borderSideColorSet, keys.colorSet)) return uniform;

            return colorOrCurrent(p, keys.current, p.*keys.own);
        }

        BorderStyle drawnStyle(BorderStyle s) {
            return s == BorderStyle::Initial ? BorderStyle::Solid : s;
        }
    }

    bool Borders::any() const {
        return std::any_of(std::begin(side), std::end(side), [](const EdgeLine &s) { return s.visible(); });
    }

    bool Borders::uniformSolid() const {
        return std::all_of(std::begin(side), std::end(side), [&](const EdgeLine &s) {
            return s.width == side[0].width && s.color == side[0].color && s.style == BorderStyle::Solid;
        });
    }

    bool Borders::plainSolidSides() const {
        const EdgeLine *first = nullptr;
        for (const EdgeLine &s: side) {
            if (!s.visible()) continue;

            if (s.style != BorderStyle::Solid) return false;

            if (first && s.color != first->color) return false;

            first = first ? first : &s;
        }

        return true;
    }

    Color backgroundFill(const Paint &p) {
        if (has(p.currentColorMask, CurrentColor::BackgroundAccent)) return p.fx.accent;

        return colorOrCurrent(p, CurrentColor::Background, p.background);
    }

    Borders resolveBorders(const Paint &p) {
        const Color uniform = uniformBorderColor(p);
        Borders b;
        for (size_t i = 0; i < 4; ++i) {
            b.side[i].width = computedBorderWidth(p, static_cast<BorderSide>(i));
            b.side[i].color = sideColor(p, kSideColorKeys[i], uniform);
            b.side[i].style = drawnStyle(p.fx.borderStyle[i]);
        }

        return b;
    }
}
