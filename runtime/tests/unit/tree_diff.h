#ifndef CREACT_TESTS_UNIT_TREE_DIFF_H
#define CREACT_TESTS_UNIT_TREE_DIFF_H

#include "render/primitive_node.h"

#include <string>
#include <variant>

namespace creact::test {
    struct Diff {
        bool same = true;
        std::string what;
        std::string path;
    };

    inline bool nearlyEqual(float a, float b) {
        if (a == b) return true;

        const float d = a > b ? a - b : b - a;

        return d <= 1e-4f * (1.0f + (a > 0 ? a : -a));
    }

    inline bool colorEq(const creact::Color &x, const creact::Color &y) {
        return nearlyEqual(x.r, y.r) && nearlyEqual(x.g, y.g) && nearlyEqual(x.b, y.b) && nearlyEqual(x.a, y.a);
    }

    inline bool shadowEq(const creact::ShadowSpec &x, const creact::ShadowSpec &y) {
        return x.present == y.present && x.inset == y.inset && nearlyEqual(x.offsetX, y.offsetX) &&
               nearlyEqual(x.offsetY, y.offsetY) && nearlyEqual(x.blur, y.blur) && nearlyEqual(x.spread, y.spread) &&
               nearlyEqual(x.r, y.r) && nearlyEqual(x.g, y.g) && nearlyEqual(x.b, y.b) && nearlyEqual(x.a, y.a);
    }

    inline bool stopEq(const creact::GradientSpec &x, const creact::GradientSpec &y, int i) {
        return nearlyEqual(x.stops[i].r, y.stops[i].r) && nearlyEqual(x.stops[i].g, y.stops[i].g) &&
               nearlyEqual(x.stops[i].b, y.stops[i].b) && nearlyEqual(x.stops[i].a, y.stops[i].a) &&
               nearlyEqual(x.offsets[i], y.offsets[i]);
    }

    inline bool gradientEq(const creact::GradientSpec &x, const creact::GradientSpec &y) {
        if (x.mode != y.mode || x.stopCount != y.stopCount) return false;

        for (int i = 0; i < creact::kMaxGradientStops; ++i) {
            if (!stopEq(x, y, i)) return false;
        }

        return nearlyEqual(x.directionX, y.directionX) && nearlyEqual(x.directionY, y.directionY) &&
               x.centerX == y.centerX && x.centerY == y.centerY;
    }

    inline bool transformEq(const creact::TransformMatrix2x3 &x, const creact::TransformMatrix2x3 &y) {
        return nearlyEqual(x.a, y.a) && nearlyEqual(x.b, y.b) && nearlyEqual(x.c, y.c) && nearlyEqual(x.d, y.d) &&
               nearlyEqual(x.tx, y.tx) && nearlyEqual(x.ty, y.ty);
    }

    class FirstMismatch {
    public:
        void check(bool same, const std::string &what) {
            if (!same && what_.empty()) what_ = what;
        }

        bool found() const { return !what_.empty(); }

        const std::string &what() const { return what_; }

    private:
        std::string what_;
    };

    inline void compareShape(const creact::PrimitiveNode &a, const creact::PrimitiveNode &b, FirstMismatch &m) {
        m.check(a.type == b.type, "primitive type differs");
        m.check(a.children.size() == b.children.size(), "child count differs");
        m.check(a.overflow == b.overflow, "overflow differs");
        m.check(a.pointerEventsNone == b.pointerEventsNone, "pointerEvents differs");
    }

    inline void compareLayout(const creact::PrimitiveNode::Layout &a, const creact::PrimitiveNode::Layout &b,
                              FirstMismatch &m) {
        m.check(nearlyEqual(a.x, b.x), "layout.x differs");
        m.check(nearlyEqual(a.y, b.y), "layout.y differs");
        m.check(nearlyEqual(a.w, b.w), "layout.w differs");
        m.check(nearlyEqual(a.h, b.h), "layout.h differs");
        m.check(nearlyEqual(a.padL, b.padL), "padL differs");
        m.check(nearlyEqual(a.padT, b.padT), "padT differs");
        m.check(nearlyEqual(a.padR, b.padR), "padR differs");
        m.check(nearlyEqual(a.padB, b.padB), "padB differs");
    }

    inline void compareBoxPaint(const creact::PrimitiveNode::Paint &a, const creact::PrimitiveNode::Paint &b,
                                FirstMismatch &m) {
        m.check(colorEq(a.background, b.background), "background differs");
        m.check(colorEq(a.borderColor, b.borderColor), "borderColor differs");
        m.check(colorEq(a.textColor, b.textColor), "textColor differs");
        m.check(nearlyEqual(a.borderWidth, b.borderWidth), "borderWidth differs");
        m.check(nearlyEqual(a.borderRadius, b.borderRadius), "borderRadius differs");
        m.check(nearlyEqual(a.borderRadiusTL, b.borderRadiusTL), "borderRadiusTL differs");
        m.check(nearlyEqual(a.borderRadiusTR, b.borderRadiusTR), "borderRadiusTR differs");
        m.check(nearlyEqual(a.borderRadiusBR, b.borderRadiusBR), "borderRadiusBR differs");
        m.check(nearlyEqual(a.borderRadiusBL, b.borderRadiusBL), "borderRadiusBL differs");
        m.check(nearlyEqual(a.opacity, b.opacity), "opacity differs");
    }

    inline void compareTextPaint(const creact::PrimitiveNode::Paint &a, const creact::PrimitiveNode::Paint &b,
                                 FirstMismatch &m) {
        m.check(a.fontFamily == b.fontFamily, "fontFamily differs");
        m.check(nearlyEqual(a.fontSize, b.fontSize), "fontSize differs");
        m.check(a.fontWeight == b.fontWeight, "fontWeight differs");
        m.check(a.textValue == b.textValue, "textValue differs");
        m.check(a.cursor == b.cursor, "cursor differs");
    }

    inline void compareTextInput(const creact::TextInputState &a, const creact::TextInputState &b, FirstMismatch &m) {
        m.check(a.placeholder == b.placeholder, "placeholder differs");
        m.check(a.caretPos == b.caretPos, "caretPos differs");
        m.check(a.focused == b.focused, "focused differs");
    }

    inline void compareMedia(const creact::MediaState &a, const creact::MediaState &b, FirstMismatch &m) {
        m.check(a.imageAsset == b.imageAsset, "imageAsset differs");
        m.check(colorEq(a.imageTint, b.imageTint), "imageTint differs");
        m.check(nearlyEqual(a.uvX, b.uvX) && nearlyEqual(a.uvY, b.uvY) && nearlyEqual(a.uvW, b.uvW) &&
                    nearlyEqual(a.uvH, b.uvH),
                "uv differs");
        m.check(nearlyEqual(a.sliceTop, b.sliceTop) && nearlyEqual(a.sliceRight, b.sliceRight) &&
                    nearlyEqual(a.sliceBottom, b.sliceBottom) && nearlyEqual(a.sliceLeft, b.sliceLeft),
                "slices differ");
        m.check(nearlyEqual(a.assetW, b.assetW) && nearlyEqual(a.assetH, b.assetH), "assetSize differs");
    }

    inline void compareEffects(const creact::PrimitiveNode::Paint &a, const creact::PrimitiveNode::Paint &b,
                               FirstMismatch &m) {
        m.check(transformEq(a.transform, b.transform), "transform differs");
        for (int i = 0; i < creact::kMaxShadows; ++i) {
            m.check(shadowEq(a.decor().boxShadow[i], b.decor().boxShadow[i]), "boxShadow differs");
            m.check(shadowEq(a.textShadow()[i], b.textShadow()[i]), "textShadow differs");
        }
        m.check(shadowEq(a.decor().filterDropShadow, b.decor().filterDropShadow), "filter drop-shadow differs");
        m.check(gradientEq(a.decor().backgroundGradient, b.decor().backgroundGradient), "gradient differs");
    }

    inline bool propValueEq(const creact::PropValue &a, const creact::PropValue &b) {
        if (const auto *d = std::get_if<double>(&a)) return *d == std::get<double>(b);

        if (const auto *s = std::get_if<std::string>(&a)) return *s == std::get<std::string>(b);

        if (const auto *flag = std::get_if<bool>(&a)) return *flag == std::get<bool>(b);

        if (const auto *col = std::get_if<creact::Color>(&a)) return colorEq(*col, std::get<creact::Color>(b));

        return true;
    }

    inline void compareProps(const creact::PropMap &a, const creact::PropMap &b, FirstMismatch &m) {
        m.check(a.entries.size() == b.entries.size(), "prop count differs");
        for (size_t i = 0; i < a.entries.size() && !m.found(); ++i) {
            const auto &ea = a.entries[i];
            const auto &eb = b.entries[i];
            m.check(ea.first == eb.first, "prop key or order differs: " + ea.first + " vs " + eb.first);
            m.check(ea.second.index() == eb.second.index(), "prop value type differs for " + ea.first);
            if (!m.found()) m.check(propValueEq(ea.second, eb.second), "prop value differs for " + ea.first);
        }
    }

    inline std::string nodeMismatch(const creact::PrimitiveNode *a, const creact::PrimitiveNode *b) {
        if (!a || !b) return "one tree has a node the other does not";

        FirstMismatch m;
        compareShape(*a, *b, m);
        compareLayout(a->layout, b->layout, m);
        compareBoxPaint(a->paint, b->paint, m);
        compareTextPaint(a->paint, b->paint, m);
        compareTextInput(a->input(), b->input(), m);
        compareMedia(a->media(), b->media(), m);
        compareEffects(a->paint, b->paint, m);
        if (!m.found()) compareProps(a->props, b->props, m);

        return m.what();
    }

    inline void compareTrees(const creact::PrimitiveNode *a, const creact::PrimitiveNode *b, const std::string &path,
                             Diff *out) {
        const std::string what = nodeMismatch(a, b);
        if (!what.empty()) {
            *out = Diff{false, what, path};

            return;
        }

        for (size_t i = 0; i < a->children.size() && out->same; ++i) {
            compareTrees(a->children[i], b->children[i], path + "/" + std::to_string(i), out);
        }
    }

    inline Diff diffTrees(const creact::PrimitiveNode *a, const creact::PrimitiveNode *b) {
        Diff d;
        compareTrees(a, b, "", &d);

        return d;
    }
}

#endif
