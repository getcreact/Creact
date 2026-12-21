#ifndef CREACT_SMOKE_OFFSCREEN_VERIFY_H
#define CREACT_SMOKE_OFFSCREEN_VERIFY_H

#include <cstdint>
#include <vector>

namespace creact::smoke {
    struct PixelChecks {
        const char *baselinePath = nullptr;
        int tolerance = 2;
        double maxDiffRatio = 0.002;
        bool requireContent = false;
    };

    int verifyCapture(const PixelChecks &checks, const std::vector<uint8_t> &rgba);
}

#endif
