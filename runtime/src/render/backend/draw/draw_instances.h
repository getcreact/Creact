#ifndef CREACT_RENDER_BACKEND_DRAW_DRAW_INSTANCES_H
#define CREACT_RENDER_BACKEND_DRAW_DRAW_INSTANCES_H

#include <cstddef>
#include <cstdint>

namespace creact {
    constexpr size_t kInstanceAttributeBytes = 16;
    constexpr size_t kInstanceGradientStops = 4;

    struct BoxInstance {
        float x, y, w, h;
        float fillR, fillG, fillB, fillA;
        float bordR, bordG, bordB, bordA;
        float radius, borderWidth;
        float gradMode, gradStopCount;
        float gradDirX, gradDirY;
        float gradStop0, gradStop1, gradStop2, gradStop3;
        float gradCenterX, gradCenterY;
        float gradColor0[4];
        float gradColor1[4];
        float gradColor2[4];
        float gradColor3[4];
        float tfm00 = 1.0f, tfm01 = 0.0f, tfm10 = 0.0f, tfm11 = 1.0f;
        float tfmTx, tfmTy, tfmPad0, tfmPad1;
        float blur, blurPad0, blurPad1, blurPad2;
        float radTL, radTR, radBR, radBL;
    };

    constexpr float kGlyphPaintCoverage = 0.0f;
    constexpr float kGlyphPaintColorImage = 1.0f;
    constexpr float kGlyphPaintColorSilhouette = 2.0f;

    struct TextInstance {
        float x, y, w, h;
        float uvX, uvY, uvW, uvH;
        float r, g, b, a;
        float blur, paint, pad1, pad2;
        float tfm00 = 1.0f, tfm01 = 0.0f, tfm10 = 0.0f, tfm11 = 1.0f;
        float tfmTx, tfmTy, tfmPad0, tfmPad1;
    };

    struct ImageInstance {
        float x, y, w, h;
        float uvX, uvY, uvW, uvH;
        float r, g, b, a;
        float tfm00 = 1.0f, tfm01 = 0.0f, tfm10 = 0.0f, tfm11 = 1.0f;
        float tfmTx, tfmTy, premultiplied, tfmPad1;
    };

    template<typename Instance>
    constexpr uint32_t instanceAttributeCount() {
        return uint32_t(sizeof(Instance) / kInstanceAttributeBytes);
    }

    constexpr size_t attributeOffset(size_t attribute) {
        return attribute * kInstanceAttributeBytes;
    }

    static_assert(offsetof(BoxInstance, x) == attributeOffset(0));
    static_assert(offsetof(BoxInstance, fillR) == attributeOffset(1));
    static_assert(offsetof(BoxInstance, bordR) == attributeOffset(2));
    static_assert(offsetof(BoxInstance, radius) == attributeOffset(3));
    static_assert(offsetof(BoxInstance, gradMode) == attributeOffset(3) + 8);
    static_assert(offsetof(BoxInstance, gradDirX) == attributeOffset(4));
    static_assert(offsetof(BoxInstance, gradStop0) == attributeOffset(4) + 8);
    static_assert(offsetof(BoxInstance, gradStop2) == attributeOffset(5));
    static_assert(offsetof(BoxInstance, gradColor0) == attributeOffset(6));
    static_assert(offsetof(BoxInstance, gradColor1) == attributeOffset(7));
    static_assert(offsetof(BoxInstance, gradColor2) == attributeOffset(8));
    static_assert(offsetof(BoxInstance, gradColor3) == attributeOffset(9));
    static_assert(offsetof(BoxInstance, tfm00) == attributeOffset(10));
    static_assert(offsetof(BoxInstance, tfmTx) == attributeOffset(11));
    static_assert(offsetof(BoxInstance, blur) == attributeOffset(12));
    static_assert(offsetof(BoxInstance, radTL) == attributeOffset(13));
    static_assert(instanceAttributeCount<BoxInstance>() == 14);
    static_assert(sizeof(BoxInstance) == attributeOffset(14));

    static_assert(sizeof(BoxInstance::gradColor0) / sizeof(float) == 4);
    static_assert(offsetof(BoxInstance, gradColor3) - offsetof(BoxInstance, gradColor0) ==
                  (kInstanceGradientStops - 1) * sizeof(BoxInstance::gradColor0));

    static_assert(offsetof(TextInstance, x) == attributeOffset(0));
    static_assert(offsetof(TextInstance, uvX) == attributeOffset(1));
    static_assert(offsetof(TextInstance, r) == attributeOffset(2));
    static_assert(offsetof(TextInstance, blur) == attributeOffset(3));
    static_assert(offsetof(TextInstance, paint) == attributeOffset(3) + 4);
    static_assert(offsetof(TextInstance, tfm00) == attributeOffset(4));
    static_assert(offsetof(TextInstance, tfmTx) == attributeOffset(5));
    static_assert(instanceAttributeCount<TextInstance>() == 6);
    static_assert(sizeof(TextInstance) == attributeOffset(6));

    static_assert(offsetof(ImageInstance, x) == attributeOffset(0));
    static_assert(offsetof(ImageInstance, uvX) == attributeOffset(1));
    static_assert(offsetof(ImageInstance, r) == attributeOffset(2));
    static_assert(offsetof(ImageInstance, tfm00) == attributeOffset(3));
    static_assert(offsetof(ImageInstance, tfmTx) == attributeOffset(4));
    static_assert(instanceAttributeCount<ImageInstance>() == 5);
    static_assert(sizeof(ImageInstance) == attributeOffset(5));
}

#endif
