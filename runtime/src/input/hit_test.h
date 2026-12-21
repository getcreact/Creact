#ifndef CREACT_INPUT_HIT_TEST_H
#define CREACT_INPUT_HIT_TEST_H

namespace creact {
    class HitBoundsCache;
    struct PrimitiveNode;

    struct HitResult {
        PrimitiveNode *node = nullptr;
        float localX = 0.0f;
        float localY = 0.0f;
    };

    PrimitiveNode *hitTest(PrimitiveNode *root, float x, float y, HitBoundsCache *bounds = nullptr);

    HitResult hitTestWithLocalPoint(PrimitiveNode *root, float x, float y);
}

#endif
