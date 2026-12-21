#include "layout/paint/paint_handlers.h"

#include "layout/paint/paint_values.h"
#include "render/style/css_number.h"
#include "render/style/css_parts.h"
#include "render/svg/svg_markup.h"

#include <optional>
#include <string>

namespace creact {
    namespace {
        int numbersOf(const PropValue &v, float (&out)[4]) {
            if (const auto *s = std::get_if<std::string>(&v)) return parseNumberList(*s, out);

            if (const auto *d = std::get_if<double>(&v)) {
                out[0] = clampToFloat(*d);

                return 1;
            }

            return 0;
        }

        void setUv(MediaState &p, const float (&v)[4], int n) {
            const float u0 = v[0];
            const float v0 = n > 1 ? v[1] : 0.0f;
            const float u1 = n > 2 ? v[2] : 1.0f;
            const float v1 = n > 3 ? v[3] : 1.0f;
            p.uvX = u0;
            p.uvY = v0;
            p.uvW = u1 - u0;
            p.uvH = v1 - v0;
        }

        void setSlices(MediaState &p, const float (&v)[4], int n) {
            p.sliceTop = v[0];
            p.sliceRight = n > 1 ? v[1] : v[0];
            p.sliceBottom = n > 2 ? v[2] : v[0];
            p.sliceLeft = n > 3 ? v[3] : p.sliceRight;
        }

        void setAssetSize(MediaState &p, const float (&v)[4], int n) {
            p.assetW = v[0];
            p.assetH = n > 1 ? v[1] : v[0];
        }

        void applyNumberList(PrimitiveNode *node, const PropValue &v, const float (&resetTo)[4], int resetCount,
                             void (*set)(MediaState &, const float (&)[4], int)) {
            if (isReset(v)) {
                set(node->editMedia(), resetTo, resetCount);

                return;
            }

            float vals[4] = {0, 0, 0, 0};
            const int n = numbersOf(v, vals);
            if (n > 0) set(node->editMedia(), vals, n);
        }
    }

    void applyObjectFit(PrimitiveNode *node, const PropValue &v) {
        static constexpr CssKeyword<ObjectFit> kFits[] = {
            {"fill", ObjectFit::Fill}, {"contain", ObjectFit::Contain},      {"cover", ObjectFit::Cover},
            {"none", ObjectFit::None}, {"scale-down", ObjectFit::ScaleDown},
        };
        const std::optional<ObjectFit> fit = propKeyword<ObjectFit>(v, kFits);
        node->paint.fx.objectFit = fit.value_or(ObjectFit::Fill);
        const auto *s = std::get_if<std::string>(&v);
        if (s && !fit) warnPaintValue("objectFit", *s);
    }

    void applyObjectPosition(PrimitiveNode *node, const PropValue &v) {
        PaintEffects &fx = node->paint.fx;
        LengthPercentage x{50.0f, 0.0f}, y{50.0f, 0.0f};
        const auto *s = std::get_if<std::string>(&v);
        if (s && !parseObjectPosition(*s, &x, &y)) {
            warnPaintValue("objectPosition", *s);
            x = y = LengthPercentage{50.0f, 0.0f};
        }

        fx.objectX = x;
        fx.objectY = y;
    }

    void applyImageAsset(PrimitiveNode *node, const PropValue &v) {
        if (const auto *s = std::get_if<std::string>(&v)) node->editMedia().imageAsset = *s;
        else if (isReset(v) && node->hasMedia()) node->editMedia().imageAsset.clear();
    }

    void applyUv(PrimitiveNode *node, const PropValue &v) {
        constexpr float kFullTexture[4] = {0, 0, 1, 1};
        applyNumberList(node, v, kFullTexture, 4, setUv);
    }

    void applySlices(PrimitiveNode *node, const PropValue &v) {
        constexpr float kNoSlices[4] = {0, 0, 0, 0};
        applyNumberList(node, v, kNoSlices, 4, setSlices);
    }

    void applyAssetSize(PrimitiveNode *node, const PropValue &v) {
        constexpr float kNoSize[4] = {0, 0, 0, 0};
        applyNumberList(node, v, kNoSize, 2, setAssetSize);
    }

    void applySvgMarkup(PrimitiveNode *node, const PropValue &v) {
        const auto *s = std::get_if<std::string>(&v);
        if (!s && !isReset(v)) return;

        const std::string &current = node->media().svg.markup;
        if (s ? current == *s : current.empty()) return;

        MediaState::SvgContent &svg = node->editMedia().svg;

        if (s) svg.markup = *s;
        else svg.markup.clear();
        const SvgIntrinsicSize size = svgIntrinsicSize(svg.markup);
        svg.intrinsicW = size.width;
        svg.intrinsicH = size.height;
        ++svg.revision;
    }
}
