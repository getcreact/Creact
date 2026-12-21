#ifndef CREACT_CORE_MATH_H
#define CREACT_CORE_MATH_H

namespace creact {
    inline float lerp(float a, float b, float t) {
        return a + (b - a) * t;
    }

    inline float lerpNonNegative(float a, float b, float t) {
        const float v = lerp(a, b, t);

        return v > 0.0f ? v : 0.0f;
    }

    inline float clamp01(float v) {
        if (!(v > 0.0f)) return 0.0f;

        return v < 1.0f ? v : 1.0f;
    }

    inline float ratioOrOne(float numerator, float denominator) {
        return denominator > 0.0f ? numerator / denominator : 1.0f;
    }

    inline float positiveOrOne(float scale) {
        return scale > 0.0f ? scale : 1.0f;
    }

    inline int scaledPixels(int logical, float scale) {
        return int(float(logical) * scale + 0.5f);
    }

    inline int requestedOrScaled(int requested, int logical, float scale) {
        return requested > 0 ? requested : scaledPixels(logical, scale);
    }
}

#endif
