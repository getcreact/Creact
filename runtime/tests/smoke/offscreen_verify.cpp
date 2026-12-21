#include "offscreen_verify.h"

#include "log.h"
#include "scale.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

namespace creact::smoke {
    namespace {
        constexpr size_t kPixels = size_t(kLogicalWidth) * size_t(kLogicalHeight);
        constexpr double kMinContentRatio = 0.01;

        struct CompareResult {
            bool ok = false;
            double diffRatio = 0.0;
            int maxDelta = 0;
            std::string error;
        };

        double nonUniformRatio(const std::vector<uint8_t> &rgba) {
            const uint8_t r0 = rgba[0], g0 = rgba[1], b0 = rgba[2];
            size_t differing = 0;
            for (size_t i = 0; i < kPixels; ++i) {
                if (rgba[i * 4 + 0] != r0 || rgba[i * 4 + 1] != g0 || rgba[i * 4 + 2] != b0) ++differing;
            }

            return double(differing) / double(kPixels);
        }

        int worstChannelDelta(const uint8_t *a, const uint8_t *b) {
            int worst = 0;
            for (int c = 0; c < 4; ++c) {
                const int d = std::abs(int(a[c]) - int(b[c]));
                if (d > worst) worst = d;
            }

            return worst;
        }

        CompareResult comparePixels(const uint8_t *base, const std::vector<uint8_t> &actual, int channelTolerance,
                                    double maxDiffRatio) {
            CompareResult r;
            size_t differing = 0;
            for (size_t i = 0; i < kPixels; ++i) {
                const int worst = worstChannelDelta(&actual[i * 4], &base[i * 4]);
                if (worst > r.maxDelta) r.maxDelta = worst;

                if (worst > channelTolerance) ++differing;
            }
            r.diffRatio = double(differing) / double(kPixels);
            r.ok = r.diffRatio <= maxDiffRatio;

            return r;
        }

        using StbImage = std::unique_ptr<uint8_t, decltype(&stbi_image_free)>;

        CompareResult comparePng(const char *baselinePath, const std::vector<uint8_t> &actual, int channelTolerance,
                                 double maxDiffRatio) {
            int bw = 0, bh = 0, bch = 0;
            const StbImage base{stbi_load(baselinePath, &bw, &bh, &bch, 4), &stbi_image_free};
            CompareResult r;
            if (!base) {
                r.error = std::string("could not read baseline: ") + baselinePath;

                return r;
            }

            if (bw != kLogicalWidth || bh != kLogicalHeight) {
                char buf[160];
                std::snprintf(buf, sizeof(buf), "baseline is %dx%d, capture is %dx%d", bw, bh, kLogicalWidth,
                              kLogicalHeight);
                r.error = buf;

                return r;
            }

            return comparePixels(base.get(), actual, channelTolerance, maxDiffRatio);
        }

        bool checkContent(const std::vector<uint8_t> &rgba) {
            const double ratio = nonUniformRatio(rgba);
            if (ratio < kMinContentRatio) {
                logf("[smoke] FAIL: capture is essentially blank (%.4f%% of pixels differ from the corner "
                     "colour). The scene rendered nothing.\n",
                     ratio * 100.0);

                return false;
            }

            logf("[smoke] content check: %.2f%% non-uniform\n", ratio * 100.0);

            return true;
        }

        bool checkBaseline(const PixelChecks &o, const std::vector<uint8_t> &rgba) {
            const CompareResult cmp = comparePng(o.baselinePath, rgba, o.tolerance, o.maxDiffRatio);
            if (!cmp.error.empty()) {
                logf("[smoke] FAIL compare: %s\n", cmp.error.c_str());

                return false;
            }

            if (!cmp.ok) {
                logf("[smoke] FAIL compare vs %s: %.4f%% of pixels differ (budget %.4f%%), max channel delta %d\n",
                     o.baselinePath, cmp.diffRatio * 100.0, o.maxDiffRatio * 100.0, cmp.maxDelta);

                return false;
            }

            logf("[smoke] PASS compare vs %s: %.4f%% differ, max channel delta %d\n", o.baselinePath,
                 cmp.diffRatio * 100.0, cmp.maxDelta);

            return true;
        }
    }

    int verifyCapture(const PixelChecks &checks, const std::vector<uint8_t> &rgba) {
        int exitCode = 0;
        if (checks.requireContent && !checkContent(rgba)) exitCode = 1;

        if (checks.baselinePath && !checkBaseline(checks, rgba)) exitCode = 1;

        return exitCode;
    }
}
