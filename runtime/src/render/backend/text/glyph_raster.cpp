#include "render/backend/text/glyph_raster.h"

#include "render/backend/text/glyph.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace creact::glyphraster {
    namespace {
        struct Offset {
            float dx = 0.0f;
            float dy = 0.0f;
        };

        std::vector<Offset> strokeOffsets(const Pen &pen) {
            if (pen.outset <= 0.0f) return {Offset{pen.shiftX, 0.0f}};

            return {
                Offset{pen.shiftX - pen.outset, 0.0f}, Offset{pen.shiftX + pen.outset, 0.0f},
                Offset{pen.shiftX, -pen.outset}, Offset{pen.shiftX, pen.outset}
            };
        }

        Box offsetBox(const Pen &pen, const Offset &offset) {
            Box box;
            stbtt_GetGlyphBitmapBoxSubpixel(pen.info, pen.glyphIndex, pen.scale, pen.scale, offset.dx, offset.dy,
                                            &box.x0, &box.y0, &box.x1, &box.y1);

            return box;
        }

        Box unite(const Box &a, const Box &b) {
            return Box{std::min(a.x0, b.x0), std::min(a.y0, b.y0), std::max(a.x1, b.x1), std::max(a.y1, b.y1)};
        }

        void clearBox(uint8_t *dst, int stride, int w, int h) {
            for (int row = 0; row < h; ++row) std::memset(dst + size_t(row) * size_t(stride), 0, size_t(w));
        }

        void maxBlend(const uint8_t *src, const Box &srcBox, uint8_t *dst, int dstStride, const Box &dstBox) {
            const int w = srcBox.w();
            for (int row = 0; row < srcBox.h(); ++row) {
                const int dstRow = row + srcBox.y0 - dstBox.y0;
                if (dstRow < 0 || dstRow >= dstBox.h()) continue;

                uint8_t *d = dst + size_t(dstRow) * size_t(dstStride);
                const uint8_t *s = src + size_t(row) * size_t(w);
                for (int col = 0; col < w; ++col) {
                    const int dstCol = col + srcBox.x0 - dstBox.x0;
                    if (dstCol >= 0 && dstCol < dstBox.w()) d[dstCol] = std::max(d[dstCol], s[col]);
                }
            }
        }

        void stampOffset(const Pen &pen, const Offset &offset, const Box &box, uint8_t *dst, int dstStride,
                         std::vector<uint8_t> &scratch) {
            const Box stamp = offsetBox(pen, offset);
            if (stamp.w() <= 0 || stamp.h() <= 0) return;

            scratch.resize(std::max(scratch.size(), size_t(stamp.w()) * size_t(stamp.h())));
            stbtt_MakeGlyphBitmapSubpixel(pen.info, scratch.data(), stamp.w(), stamp.h(), stamp.w(), pen.scale,
                                          pen.scale, offset.dx, offset.dy, pen.glyphIndex);
            maxBlend(scratch.data(), stamp, dst, dstStride, box);
        }

        Box uprightBox(const Pen &pen) {
            Box united;
            bool any = false;
            for (const Offset &offset: strokeOffsets(pen)) {
                const Box box = offsetBox(pen, offset);
                if (box.w() <= 0 || box.h() <= 0) continue;

                united = any ? unite(united, box) : box;
                any = true;
            }

            return united;
        }

        void rasterizeUpright(const Pen &pen, const Box &box, uint8_t *dst, int dstStride,
                              std::vector<uint8_t> &scratch) {
            clearBox(dst, dstStride, box.w(), box.h());
            const std::vector<Offset> offsets = strokeOffsets(pen);
            if (offsets.size() == 1) {
                stbtt_MakeGlyphBitmapSubpixel(pen.info, dst, box.w(), box.h(), dstStride, pen.scale, pen.scale,
                                              offsets[0].dx, offsets[0].dy, pen.glyphIndex);

                return;
            }

            for (const Offset &offset: offsets) stampOffset(pen, offset, box, dst, dstStride, scratch);
        }

        float rowShift(float skew, int y) {
            return -skew * (float(y) + 0.5f);
        }

        Box shearedBox(const Box &upright, float skew) {
            const float top = rowShift(skew, upright.y0);
            const float bottom = rowShift(skew, upright.y1 - 1);
            Box out = upright;
            out.x0 = upright.x0 + int(std::floor(std::min(top, bottom)));
            out.x1 = upright.x1 + int(std::floor(std::max(top, bottom))) + 1;

            return out;
        }

        void shear(const uint8_t *src, const Box &srcBox, float skew, uint8_t *dst, int dstStride, const Box &dstBox) {
            const int sw = srcBox.w();
            for (int row = 0; row < dstBox.h(); ++row) {
                const float shift = rowShift(skew, dstBox.y0 + row);
                const uint8_t *s = src + size_t(row) * size_t(sw);
                uint8_t *d = dst + size_t(row) * size_t(dstStride);
                for (int col = 0; col < dstBox.w(); ++col) {
                    const float t = float(col + dstBox.x0 - srcBox.x0) - shift;
                    const int i = int(std::floor(t));
                    const float a = t - float(i);
                    const float left = i >= 0 && i < sw ? float(s[i]) : 0.0f;
                    const float right = i + 1 >= 0 && i + 1 < sw ? float(s[i + 1]) : 0.0f;
                    d[col] = uint8_t(std::lround(left * (1.0f - a) + right * a));
                }
            }
        }
    }

    bool isHeavy(int weight) {
        return weight >= kSynthBoldWeight;
    }

    float synthBoldOutset(float pixelSize, bool synth) {
        if (!synth || pixelSize <= 0.0f) return 0.0f;

        const float t = std::clamp((pixelSize - 9.0f) / (36.0f - 9.0f), 0.0f, 1.0f);
        const float ratio = (1.0f / 24.0f) + t * ((1.0f / 32.0f) - (1.0f / 24.0f));

        return 0.5f * pixelSize * ratio;
    }

    float phaseShift(int phase) {
        return float(phase) / float(kSubpixelPhases);
    }

    Box glyphBox(const Pen &pen) {
        const Box upright = uprightBox(pen);
        if (pen.skew == 0.0f || upright.w() <= 0 || upright.h() <= 0) return upright;

        return shearedBox(upright, pen.skew);
    }

    void rasterize(const Pen &pen, const Box &box, uint8_t *dst, int dstStride, std::vector<uint8_t> &scratch) {
        if (box.w() <= 0 || box.h() <= 0) return;

        if (pen.skew == 0.0f) {
            rasterizeUpright(pen, box, dst, dstStride, scratch);

            return;
        }

        const Box upright = uprightBox(pen);
        std::vector<uint8_t> unsheared(size_t(upright.w()) * size_t(upright.h()), 0);
        rasterizeUpright(pen, upright, unsheared.data(), upright.w(), scratch);
        shear(unsheared.data(), upright, pen.skew, dst, dstStride, box);
    }
}
