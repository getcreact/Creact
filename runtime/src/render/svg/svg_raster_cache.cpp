#include "render/svg/svg_raster_cache.h"

#include "diagnostics/log.h"
#include "render/affine.h"
#include "render/generated_images.h"
#include "render/svg/svg_current_color.h"
#include "render/top_layer.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace creact {
    namespace {
        float quantizedScale(float s) {
            if (!(s > 0.0f) || !std::isfinite(s) || std::fabs(s - 1.0f) < 1e-3f) return 1.0f;

            return std::clamp(std::exp2(std::round(std::log2(s) * 4.0f) / 4.0f), 1.0f / 16.0f, 8.0f);
        }

        uint32_t pixels(float logical, float scale) {
            const float v = logical * scale;
            if (!(v >= 0.5f)) return 0;

            return static_cast<uint32_t>(std::lround(std::min(v, 1048576.0f)));
        }
    }

    SvgPixelSize svgPixelSize(float logicalW, float logicalH, float scaleX, float scaleY) {
        SvgPixelSize size{pixels(logicalW, scaleX), pixels(logicalH, scaleY)};
        if (size.empty()) return {};

        const uint32_t longest = std::max(size.width, size.height);
        if (longest <= kMaxSvgRasterSide) return size;

        const double k = double(kMaxSvgRasterSide) / double(longest);
        size.width = std::max<uint32_t>(1, static_cast<uint32_t>(std::lround(size.width * k)));
        size.height = std::max<uint32_t>(1, static_cast<uint32_t>(std::lround(size.height * k)));

        return size;
    }

    SvgTransformScale svgTransformScale(const PrimitiveNode *node) {
        Affine2D m;
        for (const PrimitiveNode *n = node; n; n = n->parent) {
            const TransformMatrix2x3 &t = n->paint.transform;
            if (!t.isIdentity()) m = Affine2D{t.a, t.b, t.c, t.d, 0.0f, 0.0f} * m;

            if (inTopLayer(*n)) break;
        }

        return SvgTransformScale{quantizedScale(m.scaleX()), quantizedScale(m.scaleY())};
    }

    SvgRasterCache::~SvgRasterCache() {
        for (const Entry &e: entries_) {
            if (!e.asset.empty()) releaseGeneratedImage(e.asset);
        }
    }

    void SvgRasterCache::track(PrimitiveNode *node) {
        if (!node) return;

        for (const Entry &e: entries_) {
            if (e.node == node) return;
        }

        Entry e;
        e.node = node;
        entries_.push_back(std::move(e));
    }

    void SvgRasterCache::forget(PrimitiveNode *node) {
        auto it = std::find_if(entries_.begin(), entries_.end(), [&](const Entry &e) { return e.node == node; });
        if (it == entries_.end()) return;

        if (!it->asset.empty()) {
            releaseGeneratedImage(it->asset);
            released_.push_back(std::move(it->asset));
        }

        if (node->hasMedia()) node->editMedia().svg.asset.clear();
        entries_.erase(it);
    }

    void SvgRasterCache::update(float scaleX, float scaleY, const InvalidateTexture &invalidate) {
        if (invalidate) {
            for (const std::string &asset: released_) invalidate(asset);
        }
        released_.clear();

        for (Entry &e: entries_) {
            const SvgTransformScale transform = svgTransformScale(e.node);
            const SvgPixelSize size = svgPixelSize(e.node->layout.w, e.node->layout.h, scaleX * transform.x,
                                                   scaleY * transform.y);
            if (size.empty() || upToDate(e, size)) continue;

            refresh(e, size, invalidate);
        }
    }

    bool SvgRasterCache::upToDate(const Entry &e, SvgPixelSize size) const {
        const MediaState::SvgContent &svg = e.node->media().svg;
        if (!e.attempted || e.revision != svg.revision) return false;
        if (svg.markup.empty()) return true;
        if (e.size != size) return false;

        return !e.themed || e.color == e.node->paint.textColor;
    }

    void SvgRasterCache::refresh(Entry &e, SvgPixelSize size, const InvalidateTexture &invalidate) {
        PrimitiveNode &n = *e.node;
        const std::string &markup = n.media().svg.markup;
        e.attempted = true;
        e.revision = n.media().svg.revision;
        e.size = size;
        e.color = n.paint.textColor;
        e.themed = usesCurrentColor(markup);
        if (markup.empty()) {
            drop(e, invalidate);

            return;
        }

        ++rasterizations_;
        std::optional<std::vector<uint32_t>> rgba = e.themed ? rasterize(withCurrentColor(markup, e.color), size)
                                                             : rasterize(markup, size);
        if (!rgba) {
            drop(e, invalidate);

            return;
        }

        const bool replacing = !e.asset.empty();
        if (!replacing) e.asset = newGeneratedImageName("svg");
        publishGeneratedImage(e.asset, size.width, size.height, std::move(*rgba));
        n.editMedia().svg.asset = e.asset;
        if (replacing && invalidate) invalidate(e.asset);
    }

    std::optional<std::vector<uint32_t>> SvgRasterCache::rasterize(const std::string &markup, SvgPixelSize size) const {
        if (rasterizer_) return rasterizer_(markup, size.width, size.height);

        diag::warnOnce("svg-raster-missing",
                       "creact: <svg> draws nothing because this host did not install the svg-raster module "
                       "(link creact_module_svg_raster and add creact::svgRaster() to its modules)");

        return std::nullopt;
    }

    void SvgRasterCache::drop(Entry &e, const InvalidateTexture &invalidate) {
        if (e.node->hasMedia()) e.node->editMedia().svg.asset.clear();
        if (e.asset.empty()) return;

        releaseGeneratedImage(e.asset);
        if (invalidate) invalidate(e.asset);
        e.asset.clear();
    }
}
