#include "layout/paint/paint_handlers.h"

#include "diagnostics/log.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_scan.h"
#include "render/style/gradient/gradient_parser.h"

#include <optional>
#include <string>
#include <string_view>

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;

        using CurrentColor = Paint::CurrentColor;

        constexpr CurrentColor kBackgroundKeywordBits = CurrentColor::Background | CurrentColor::BackgroundAccent;

        void setBackgroundKeyword(Paint &p, CurrentColor bit) {
            setCurrentColorBit(p, kBackgroundKeywordBits, false);
            setCurrentColorBit(p, bit, true);
        }

        void clearBackgroundGradient(Paint &p) {
            if (p.hasDecor()) p.editDecor().backgroundGradient = GradientSpec{};
        }

        void setBackgroundColor(Paint &p, const Color &c, PaintKey key = PaintKey::Background) {
            p.background = c;
            if (key == PaintKey::Background) clearBackgroundGradient(p);
            setCurrentColorBit(p, kBackgroundKeywordBits, false);
        }

        void setBackgroundGradient(Paint &p, const GradientSpec &g, PaintKey key) {
            p.editDecor().backgroundGradient = g;
            if (key == PaintKey::Background) {
                p.background = kTransparent;
                setCurrentColorBit(p, kBackgroundKeywordBits, false);
            }
        }

        const char *backgroundKeyName(PaintKey key) {
            if (key == PaintKey::BackgroundImage) return "backgroundImage";

            return key == PaintKey::BackgroundColor ? "backgroundColor" : "background";
        }

        void warnIgnoredAfterGradient(PaintKey key, const std::string &value, std::string_view rest) {
            if (rest.empty()) return;

            diag::warnOnce(std::string("paint-value:") + backgroundKeyName(key) + ":rest",
                           "creact: %s: only the first gradient of \"%s\" is drawn, the rest is ignored",
                           backgroundKeyName(key), value.c_str());
        }

        void rejectBackground(Paint &p, PaintKey key, const std::string &value) {
            if (!value.empty()) warnPaintValue(backgroundKeyName(key), value);
            if (key == PaintKey::BackgroundImage) clearBackgroundGradient(p);
            else setBackgroundColor(p, kTransparent, key);
        }

        void applyBackgroundString(Paint &p, PaintKey key, const std::string &s) {
            if (isCurrentColorKeyword(s) || isAccentColorKeyword(s)) {
                const bool accent = isAccentColorKeyword(s);
                setBackgroundKeyword(p, accent ? CurrentColor::BackgroundAccent : CurrentColor::Background);
                if (key == PaintKey::Background) clearBackgroundGradient(p);

                return;
            }

            if (s == "none" && key == PaintKey::BackgroundImage) {
                clearBackgroundGradient(p);

                return;
            }

            if (s == "none" && key == PaintKey::Background) {
                setBackgroundColor(p, kTransparent);

                return;
            }

            std::string_view rest;
            if (const std::optional<GradientSpec> g = parseGradient(s, &rest)) {
                setBackgroundGradient(p, *g, key);
                warnIgnoredAfterGradient(key, s, rest);
            } else if (const std::optional<Color> c = key != PaintKey::BackgroundImage ? Color::parseCSS(s)
                                                                                       : std::nullopt) {
                setBackgroundColor(p, *c, key);
            } else {
                rejectBackground(p, key, s);
            }
        }

        void rejectColorImage(Paint &p) {
            diag::warnOnce("paint-value:backgroundImage:color",
                           "creact: backgroundImage: a color is not an image, ignored; use backgroundColor");
            clearBackgroundGradient(p);
        }

        void applyBackgroundColorValue(Paint &p, PaintKey key, const Color &c) {
            if (key == PaintKey::BackgroundImage) rejectColorImage(p);
            else setBackgroundColor(p, c, key);
        }
    }

    void applyBackground(PrimitiveNode *node, PaintKey key, const PropValue &v) {
        auto &p = node->paint;
        if (const auto *c = std::get_if<Color>(&v)) applyBackgroundColorValue(p, key, *c);
        else if (const auto *s = std::get_if<std::string>(&v)) applyBackgroundString(p, key, *s);
        else if (isReset(v) && key == PaintKey::BackgroundImage) {
            clearBackgroundGradient(p);
            setCurrentColorBit(p, CurrentColor::Background, false);
        } else if (isReset(v)) setBackgroundColor(p, kTransparent, key);
    }
}
