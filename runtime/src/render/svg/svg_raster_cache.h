#ifndef CREACT_RENDER_SVG_SVG_RASTER_CACHE_H
#define CREACT_RENDER_SVG_SVG_RASTER_CACHE_H

#include "render/primitive_node.h"
#include "render/svg/svg_rasterizer.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace creact {
    struct SvgPixelSize {
        uint32_t width = 0;
        uint32_t height = 0;

        bool empty() const { return width == 0 || height == 0; }

        bool operator==(const SvgPixelSize &) const = default;
    };

    SvgPixelSize svgPixelSize(float logicalW, float logicalH, float scaleX, float scaleY);

    struct SvgTransformScale {
        float x = 1.0f;
        float y = 1.0f;
    };

    SvgTransformScale svgTransformScale(const PrimitiveNode *node);

    class SvgRasterCache {
    public:
        using InvalidateTexture = std::function<void(const std::string &)>;

        SvgRasterCache() = default;

        ~SvgRasterCache();

        SvgRasterCache(const SvgRasterCache &) = delete;

        SvgRasterCache &operator=(const SvgRasterCache &) = delete;

        void setRasterizer(SvgRasterizer rasterizer) { rasterizer_ = rasterizer; }

        void track(PrimitiveNode *node);

        void forget(PrimitiveNode *node);

        void update(float scaleX, float scaleY, const InvalidateTexture &invalidate);

        size_t trackedCount() const { return entries_.size(); }

        size_t rasterizations() const { return rasterizations_; }

    private:
        struct Entry {
            PrimitiveNode *node = nullptr;
            std::string asset;
            bool attempted = false;
            bool themed = false;
            uint32_t revision = 0;
            SvgPixelSize size;
            Color color;
        };

        bool upToDate(const Entry &e, SvgPixelSize size) const;

        void refresh(Entry &e, SvgPixelSize size, const InvalidateTexture &invalidate);

        void drop(Entry &e, const InvalidateTexture &invalidate);

        std::optional<std::vector<uint32_t>> rasterize(const std::string &markup, SvgPixelSize size) const;

        std::vector<Entry> entries_;
        std::vector<std::string> released_;
        size_t rasterizations_ = 0;
        SvgRasterizer rasterizer_ = nullptr;
    };
}

#endif
