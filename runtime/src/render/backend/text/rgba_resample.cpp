#include "render/backend/text/rgba_resample.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace creact {
    namespace {
        constexpr int kChannels = 4;

        using Pixel = std::array<float, kChannels>;

        struct Tap {
            int source = 0;
            float weight = 0.0f;
        };

        struct Footprint {
            size_t first = 0;
            size_t count = 0;
        };

        struct AxisFilter {
            std::vector<Tap> taps;
            std::vector<Footprint> footprints;
        };

        float tent(float distance, float radius) {
            return std::max(0.0f, 1.0f - std::abs(distance) / radius);
        }

        void addFootprint(AxisFilter &filter, int from, float center, float radius) {
            const size_t first = filter.taps.size();
            float total = 0.0f;
            for (int i = int(std::ceil(center - radius)); i <= int(std::floor(center + radius)); ++i) {
                const float weight = tent(float(i) - center, radius);
                if (weight <= 0.0f) continue;

                filter.taps.push_back(Tap{std::clamp(i, 0, from - 1), weight});
                total += weight;
            }

            for (size_t t = first; t < filter.taps.size(); ++t) filter.taps[t].weight /= total;
            filter.footprints.push_back(Footprint{first, filter.taps.size() - first});
        }

        AxisFilter axisFilter(int from, int to) {
            const float step = float(from) / float(to);
            const float radius = std::max(1.0f, step);
            AxisFilter filter;
            filter.footprints.reserve(size_t(to));
            for (int x = 0; x < to; ++x) addFootprint(filter, from, (float(x) + 0.5f) * step - 0.5f, radius);

            return filter;
        }

        Pixel premultipliedAt(std::span<const uint8_t> straight, size_t pixel) {
            const uint8_t *p = straight.data() + pixel * kChannels;
            const float alpha = float(p[3]) / 255.0f;

            return Pixel{float(p[0]) * alpha, float(p[1]) * alpha, float(p[2]) * alpha, float(p[3])};
        }

        void accumulate(Pixel &into, const Pixel &from, float weight) {
            for (int c = 0; c < kChannels; ++c) into[c] += from[c] * weight;
        }

        std::vector<Pixel> resampleRows(std::span<const uint8_t> straight, RgbaSize from, int toWidth) {
            const AxisFilter filter = axisFilter(from.width, toWidth);
            std::vector<Pixel> rows(size_t(toWidth) * size_t(from.height), Pixel{});
            for (int y = 0; y < from.height; ++y) {
                for (int x = 0; x < toWidth; ++x) {
                    const Footprint &f = filter.footprints[size_t(x)];
                    Pixel &out = rows[size_t(y) * size_t(toWidth) + size_t(x)];
                    for (size_t t = f.first; t < f.first + f.count; ++t) {
                        const size_t source = size_t(y) * size_t(from.width) + size_t(filter.taps[t].source);
                        accumulate(out, premultipliedAt(straight, source), filter.taps[t].weight);
                    }
                }
            }

            return rows;
        }

        uint8_t toByte(float value) {
            return uint8_t(std::clamp(std::lround(value), 0l, 255l));
        }
    }

    std::vector<uint8_t> resampleToPremultiplied(std::span<const uint8_t> straight, RgbaSize from, RgbaSize to) {
        const std::vector<Pixel> rows = resampleRows(straight, from, to.width);
        const AxisFilter filter = axisFilter(from.height, to.height);
        std::vector<uint8_t> out(size_t(to.width) * size_t(to.height) * kChannels, 0);
        for (int y = 0; y < to.height; ++y) {
            const Footprint &f = filter.footprints[size_t(y)];
            for (int x = 0; x < to.width; ++x) {
                Pixel sum{};
                for (size_t t = f.first; t < f.first + f.count; ++t) {
                    accumulate(sum, rows[size_t(filter.taps[t].source) * size_t(to.width) + size_t(x)],
                               filter.taps[t].weight);
                }

                uint8_t *dst = out.data() + (size_t(y) * size_t(to.width) + size_t(x)) * kChannels;
                for (int c = 0; c < kChannels; ++c) dst[c] = toByte(sum[c]);
            }
        }

        return out;
    }
}
