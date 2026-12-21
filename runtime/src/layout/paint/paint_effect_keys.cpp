#include "layout/paint/paint_handlers.h"

#include "layout/inheritance.h"
#include "layout/paint/paint_bits.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_number.h"
#include "render/style/css_parts.h"

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <string>

namespace creact {
    namespace {
        bool anyShadow(const ShadowList &shadows) {
            return std::ranges::any_of(shadows, [](const ShadowSpec &s) { return s.present; });
        }

        ShadowList parsedShadows(const PropValue &v) {
            ShadowList shadows{};
            if (const auto *s = std::get_if<std::string>(&v)) parseShadowList(*s, shadows);

            return shadows;
        }

        void dropInsetShadows(ShadowList &shadows) {
            for (ShadowSpec &sh: shadows) {
                if (sh.present && sh.inset) sh = ShadowSpec{};
            }
        }

        void storeBoxShadows(PrimitiveNode::Paint &p, const ShadowList &shadows) {
            if (anyShadow(shadows) || p.hasDecor()) p.editDecor().boxShadow = shadows;
        }

        void storeTextShadows(PrimitiveNode::Paint &p, const ShadowList &shadows) {
            if (anyShadow(shadows) || p.hasTextShadow()) p.editTextShadow() = shadows;
        }

        FilterChain parsedFilter(const std::string *s, const char *key) {
            FilterChain chain;
            if (s && !parseFilterChain(*s, &chain)) warnPaintValue(key, *s);

            return chain;
        }

        void storeFilter(PrimitiveNode::Paint &p, const FilterSpec &f) {
            if (f.active() || p.hasFilters()) p.editFilters().filter = f;
        }

        void storeBackdrop(PrimitiveNode::Paint &p, const FilterSpec &f) {
            if (f.active() || p.hasFilters()) p.editFilters().backdrop = f;
        }

        void storeBlurKey(PrimitiveNode::Paint &p, float px) {
            if (px > 0.0f || p.hasFilters()) p.editFilters().blurKey = px;
        }

        void storeClipPath(PrimitiveNode::Paint &p, const ClipPathSpec &clip) {
            if (clip.kind != ClipPathKind::None || p.hasFilters()) p.editFilters().clipPath = clip;
        }

        void storeDropShadow(PrimitiveNode::Paint &p, const FilterChain &chain) {
            if (!chain.dropShadow.present && !p.hasDecor()) return;

            DecorPaint &decor = p.editDecor();
            decor.filterDropShadow = chain.dropShadow;
            decor.filtersDropShadow = chain.filtersShadow;
        }

        std::optional<int> zIndexOf(const std::string &s) {
            char *ep = nullptr;
            const long long parsed = std::strtoll(s.c_str(), &ep, 10);
            if (ep == s.c_str()) return std::nullopt;

            return clampToInt(double(parsed));
        }

        int zIndexOrAuto(const std::string &s) {
            if (const std::optional<int> z = zIndexOf(s)) return *z;

            if (!cssIs(s, "auto")) warnPaintValue("zIndex", s);

            return 0;
        }
    }

    void applyOpacity(PrimitiveNode *node, const PropValue &v) {
        if (const auto *d = std::get_if<double>(&v)) node->paint.opacity = clampToFloat(*d);
        else if (isReset(v)) node->paint.opacity = 1.0f;
    }

    void applyMixBlendMode(PrimitiveNode *node, const PropValue &v) {
        const auto *s = std::get_if<std::string>(&v);
        const std::optional<BlendMode> mode = s ? parseBlendMode(*s) : std::nullopt;
        if (s && !mode) warnPaintValue("mixBlendMode", *s);

        node->paint.blendMode = mode.value_or(BlendMode::Normal);
    }

    void applyBoxShadow(PrimitiveNode *node, const PropValue &v) {
        storeBoxShadows(node->paint, parsedShadows(v));
    }

    void applyTextShadow(PrimitiveNode *node, const PropValue &v) {
        if (isReset(v)) {
            storeTextShadows(node->paint, kNoShadows);
            clearExplicitMask(node, PaintBits::TextShadow);

            return;
        }

        ShadowList shadows = parsedShadows(v);
        dropInsetShadows(shadows);
        storeTextShadows(node->paint, shadows);
        orExplicitMask(node, PaintBits::TextShadow);
    }

    void applyFilter(PrimitiveNode *node, const PropValue &v) {
        const FilterChain chain = parsedFilter(std::get_if<std::string>(&v), "filter");
        storeDropShadow(node->paint, chain);
        storeFilter(node->paint, chain.filter);
    }

    void applyBackdropFilter(PrimitiveNode *node, const PropValue &v) {
        storeBackdrop(node->paint, parsedFilter(std::get_if<std::string>(&v), "backdropFilter").filter);
    }

    void applyBlur(PrimitiveNode *node, const PropValue &v) {
        float px = 0.0f;
        if (const auto *d = std::get_if<double>(&v)) {
            px = clampToFloat(*d);
        } else if (const auto *s = std::get_if<std::string>(&v)) {
            CssScanner scan(*s);
            if (!scan.parseLengthPx(&px)) {
                warnPaintValue("blur", *s);
                px = 0.0f;
            }
        }

        storeBlurKey(node->paint, std::max(0.0f, px));
    }

    void applyClipPath(PrimitiveNode *node, const PropValue &v) {
        const auto *s = std::get_if<std::string>(&v);
        const std::optional<ClipPathSpec> clip = s ? parseClipPath(*s) : std::nullopt;
        if (s && !clip) warnPaintValue("clipPath", *s);
        storeClipPath(node->paint, clip.value_or(ClipPathSpec{}));
    }

    void applyIsolation(PrimitiveNode *node, const PropValue &v) {
        const auto *s = std::get_if<std::string>(&v);
        node->paint.fx.isolate = s && cssIs(*s, "isolate");
        if (s && !node->paint.fx.isolate && !cssIs(*s, "auto")) warnPaintValue("isolation", *s);
    }

    void applyVisibility(PrimitiveNode *node, const PropValue &v) {
        static constexpr CssKeyword<Visibility> kVisibility[] = {
            {"visible", Visibility::Visible},
            {"hidden", Visibility::Hidden},
            {"collapse", Visibility::Collapse},
            {"inherit", Visibility::Inherit},
        };
        const std::optional<Visibility> visibility = propKeyword<Visibility>(v, kVisibility);
        node->paint.fx.visibility = visibility.value_or(Visibility::Inherit);
        const auto *s = std::get_if<std::string>(&v);
        if (s && !visibility) warnPaintValue("visibility", *s);
    }

    void applyAccentColor(PrimitiveNode *node, const PropValue &v) {
        PaintEffects &fx = node->paint.fx;
        fx.accentState = AccentState::Inherit;
        const auto *s = std::get_if<std::string>(&v);
        if (isReset(v) || (s && cssIs(*s, "inherit"))) return;

        if (s && cssIs(*s, "auto")) {
            fx.accentState = AccentState::Auto;
        } else if (const std::optional<Color> c = colorOf(v)) {
            fx.accent = *c;
            fx.accentState = AccentState::Color;
        } else if (s) {
            warnPaintValue("accentColor", *s);
        }
    }

    void applyZIndex(PrimitiveNode *node, const PropValue &v) {
        if (const auto *d = std::get_if<double>(&v)) {
            node->paint.zIndex = clampToInt(*d);
        } else if (const auto *s = std::get_if<std::string>(&v)) {
            node->paint.zIndex = zIndexOrAuto(*s);
        } else if (isReset(v)) {
            node->paint.zIndex = 0;
        }
    }

    void applyCursor(PrimitiveNode *node, const PropValue &v) {
        if (const auto *s = std::get_if<std::string>(&v)) node->paint.cursor = *s;
        else if (isReset(v)) node->paint.cursor.clear();
    }

    void applyPointerEvents(PrimitiveNode *node, const PropValue &v) {
        if (const auto *s = std::get_if<std::string>(&v)) node->pointerEventsNone = *s == "none";
        else if (isReset(v)) node->pointerEventsNone = false;
    }
}
