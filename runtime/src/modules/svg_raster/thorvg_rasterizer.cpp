#include "modules/svg_raster/thorvg_rasterizer.h"

#include "diagnostics/log.h"
#include "render/svg/svg_markup.h"
#include "render/svg/svg_rasterizer.h"

#if CREACT_ENABLE_SVG
#include <thorvg.h>

#include <algorithm>
#include <memory>
#endif

namespace creact {
#if CREACT_ENABLE_SVG
    namespace {
        bool startEngine() {
            const bool started = tvg::Initializer::init(0) == tvg::Result::Success;
            if (!started) CREACT_LOG_ERROR("creact: the SVG rasterizer (ThorVG) failed to initialize");

            return started;
        }

        bool engineReady() {
            static const bool ready = startEngine();

            return ready;
        }

        void fitPicture(tvg::Picture &picture, const SvgFit &fit, float width, float height) {
            float iw = 0.0f;
            float ih = 0.0f;
            picture.size(&iw, &ih);
            if (fit.stretch || !(iw > 0.0f) || !(ih > 0.0f)) {
                picture.size(width, height);

                return;
            }

            const float sx = width / iw;
            const float sy = height / ih;
            const float s = fit.slice ? std::max(sx, sy) : std::min(sx, sy);
            picture.size(iw * s, ih * s);
            picture.translate((width - iw * s) * fit.alignX, (height - ih * s) * fit.alignY);
        }

        bool drawPicture(tvg::SwCanvas &canvas, const std::string &markup, uint32_t width, uint32_t height) {
            tvg::Picture *picture = tvg::Picture::gen();
            if (!picture) return false;

            if (picture->load(markup.data(), uint32_t(markup.size()), "svg", nullptr, true) != tvg::Result::Success) {
                tvg::Paint::rel(picture);

                return false;
            }

            fitPicture(*picture, svgFit(markup), float(width), float(height));
            if (canvas.add(picture) != tvg::Result::Success) {
                tvg::Paint::rel(picture);

                return false;
            }

            return canvas.draw(true) == tvg::Result::Success && canvas.sync() == tvg::Result::Success;
        }
    }

    bool svgRasterizerAvailable() {
        return engineReady();
    }

    std::optional<std::vector<uint32_t>> rasterizeSvg(const std::string &markup, uint32_t width, uint32_t height) {
        if (markup.empty() || width == 0 || height == 0 || width > kMaxSvgRasterSide || height > kMaxSvgRasterSide) {
            return std::nullopt;
        }

        if (!engineReady()) return std::nullopt;

        std::vector<uint32_t> rgba(size_t(width) * height, 0u);
        std::unique_ptr<tvg::SwCanvas> canvas(tvg::SwCanvas::gen());
        if (!canvas ||
            canvas->target(rgba.data(), width, width, height, tvg::ColorSpace::ABGR8888S) != tvg::Result::Success) {
            return std::nullopt;
        }

        if (!drawPicture(*canvas, markup, width, height)) return std::nullopt;

        return rgba;
    }
#else
    bool svgRasterizerAvailable() {
        return false;
    }

    std::optional<std::vector<uint32_t>> rasterizeSvg(const std::string &, uint32_t, uint32_t) {
        diag::warnOnce("svg-off",
                       "creact: <svg> draws nothing because creact_module_svg_raster was built with CREACT_SVG off");

        return std::nullopt;
    }
#endif
}
