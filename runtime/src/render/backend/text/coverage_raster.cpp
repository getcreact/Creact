#include "render/backend/text/coverage_raster.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        class AreaAccumulator {
        public:
            AreaAccumulator(int width, int height)
                : width_(width), height_(height), cells_(size_t(width) * size_t(height) + size_t(width) + 2, 0.0f) {}

            void line(Point2D from, Point2D to);

            std::vector<float> coverage() const;

        private:
            void row(int y, float x, float xNext, float dy);

            void spanCells(size_t start, float x0, float x1, float d);

            int width_;
            int height_;
            std::vector<float> cells_;
        };

        void AreaAccumulator::line(Point2D from, Point2D to) {
            if (from.y == to.y || !std::isfinite(from.x + from.y + to.x + to.y)) return;

            const float dir = from.y < to.y ? 1.0f : -1.0f;
            if (dir < 0.0f) std::swap(from, to);

            const float dxdy = (to.x - from.x) / (to.y - from.y);
            const int first = std::max(0, int(std::floor(from.y)));
            const int last = std::min(height_, int(std::ceil(to.y)));
            for (int y = first; y < last; ++y) {
                const float top = std::max(float(y), from.y);
                const float bottom = std::min(float(y + 1), to.y);
                const float x = from.x + (top - from.y) * dxdy;
                row(y, x, from.x + (bottom - from.y) * dxdy, (bottom - top) * dir);
            }
        }

        void AreaAccumulator::row(int y, float x, float xNext, float dy) {
            const float limit = float(width_);
            const float x0 = std::clamp(std::min(x, xNext), 0.0f, limit);
            const float x1 = std::clamp(std::max(x, xNext), 0.0f, limit);
            spanCells(size_t(y) * size_t(width_), x0, x1, dy);
        }

        void AreaAccumulator::spanCells(size_t start, float x0, float x1, float d) {
            const float x0floor = std::floor(x0);
            const int x0i = int(x0floor);
            const float x1ceil = std::ceil(x1);
            const int x1i = int(x1ceil);
            float *cell = cells_.data() + start;
            if (x1i <= x0i + 1) {
                const float xmf = 0.5f * (x0 + x1) - x0floor;
                cell[x0i] += d - d * xmf;
                cell[x0i + 1] += d * xmf;

                return;
            }

            const float s = 1.0f / (x1 - x0);
            const float x0f = x0 - x0floor;
            const float a0 = 0.5f * s * (1.0f - x0f) * (1.0f - x0f);
            const float x1f = x1 - x1ceil + 1.0f;
            const float am = 0.5f * s * x1f * x1f;
            cell[x0i] += d * a0;
            if (x1i == x0i + 2) {
                cell[x0i + 1] += d * (1.0f - a0 - am);
            } else {
                const float a1 = s * (1.5f - x0f);
                cell[x0i + 1] += d * (a1 - a0);
                for (int xi = x0i + 2; xi < x1i - 1; ++xi) cell[xi] += d * s;
                const float a2 = a1 + float(x1i - x0i - 3) * s;
                cell[x1i - 1] += d * (1.0f - a2 - am);
            }
            cell[x1i] += d * am;
        }

        std::vector<float> AreaAccumulator::coverage() const {
            std::vector<float> out(size_t(width_) * size_t(height_));
            float acc = 0.0f;
            for (size_t i = 0; i < out.size(); ++i) {
                acc += cells_[i];
                out[i] = std::min(1.0f, std::fabs(acc));
            }

            return out;
        }

        void closedContour(AreaAccumulator &area, const Polyline &contour) {
            for (size_t i = 0; i + 1 < contour.size(); ++i) area.line(contour[i], contour[i + 1]);
            if (contour.size() > 1) area.line(contour.back(), contour.front());
        }
    }

    std::vector<float> rasterizeCoverage(std::span<const Polyline> contours, int width, int height) {
        AreaAccumulator area(width, height);
        for (const Polyline &contour: contours) closedContour(area, contour);

        return area.coverage();
    }
}
