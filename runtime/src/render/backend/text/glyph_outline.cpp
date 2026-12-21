#include "render/backend/text/glyph_outline.h"

#include <algorithm>
#include <cmath>
#include <memory>

namespace creact {
    namespace {
        constexpr float kFlatteningStep = 2.0f;
        constexpr int kMaxCurveSegments = 64;

        struct ShapeDeleter {
            const stbtt_fontinfo *info;

            void operator()(stbtt_vertex *vertices) const { stbtt_FreeShape(info, vertices); }
        };

        float distance(Point2D a, Point2D b) {
            return std::hypot(b.x - a.x, b.y - a.y);
        }

        int segmentsFor(float controlLength) {
            if (!std::isfinite(controlLength)) return 1;

            return std::clamp(int(std::ceil(controlLength / kFlatteningStep)), 1, kMaxCurveSegments);
        }

        Point2D quadraticAt(Point2D p0, Point2D c, Point2D p1, float t) {
            const float u = 1.0f - t;

            return Point2D{
                u * u * p0.x + 2.0f * u * t * c.x + t * t * p1.x, u * u * p0.y + 2.0f * u * t * c.y + t * t * p1.y
            };
        }

        Point2D cubicAt(Point2D p0, Point2D c0, Point2D c1, Point2D p1, float t) {
            const float u = 1.0f - t;
            const float a = u * u * u, b = 3.0f * u * u * t, c = 3.0f * u * t * t, d = t * t * t;

            return Point2D{a * p0.x + b * c0.x + c * c1.x + d * p1.x, a * p0.y + b * c0.y + c * c1.y + d * p1.y};
        }

        class OutlineBuilder {
        public:
            explicit OutlineBuilder(const Affine2D &transform) : transform_(transform) {}

            void add(const stbtt_vertex &v);

            std::vector<Polyline> finish();

        private:
            Point2D mapped(float x, float y) const { return transform_.apply(x, y); }

            void quadratic(Point2D c, Point2D end);

            void cubic(Point2D c0, Point2D c1, Point2D end);

            void startContour(Point2D at);

            Affine2D transform_;
            std::vector<Polyline> contours_;
            Polyline current_;
        };

        void OutlineBuilder::startContour(Point2D at) {
            if (current_.size() > 1) contours_.push_back(std::move(current_));
            current_.assign(1, at);
        }

        void OutlineBuilder::quadratic(Point2D c, Point2D end) {
            const Point2D start = current_.back();
            const int n = segmentsFor(distance(start, c) + distance(c, end));
            for (int i = 1; i <= n; ++i) current_.push_back(quadraticAt(start, c, end, float(i) / float(n)));
        }

        void OutlineBuilder::cubic(Point2D c0, Point2D c1, Point2D end) {
            const Point2D start = current_.back();
            const int n = segmentsFor(distance(start, c0) + distance(c0, c1) + distance(c1, end));
            for (int i = 1; i <= n; ++i) current_.push_back(cubicAt(start, c0, c1, end, float(i) / float(n)));
        }

        void OutlineBuilder::add(const stbtt_vertex &v) {
            const Point2D end = mapped(v.x, v.y);
            if (v.type == STBTT_vmove || current_.empty()) {
                startContour(end);

                return;
            }

            if (v.type == STBTT_vcurve) quadratic(mapped(v.cx, v.cy), end);
            else if (v.type == STBTT_vcubic) cubic(mapped(v.cx, v.cy), mapped(v.cx1, v.cy1), end);
            else current_.push_back(end);
        }

        std::vector<Polyline> OutlineBuilder::finish() {
            if (current_.size() > 1) contours_.push_back(std::move(current_));

            return std::move(contours_);
        }
    }

    std::vector<Polyline> glyphOutline(const stbtt_fontinfo &info, int glyph, const Affine2D &transform) {
        stbtt_vertex *raw = nullptr;
        const int count = stbtt_GetGlyphShape(&info, glyph, &raw);
        const std::unique_ptr<stbtt_vertex, ShapeDeleter> vertices(raw, ShapeDeleter{&info});
        OutlineBuilder builder(transform);
        for (int i = 0; i < count; ++i) builder.add(vertices.get()[i]);

        return builder.finish();
    }

    std::optional<AffineBounds> outlineBounds(std::span<const Polyline> contours) {
        std::optional<AffineBounds> bounds;
        for (const Polyline &contour: contours) {
            for (const Point2D &p: contour) bounds = bounds ? unite(*bounds, pointBounds(p)) : pointBounds(p);
        }

        return bounds;
    }
}
