#include "creact/modules/svg_raster.h"

#include "modules/module.h"
#include "modules/svg_raster/thorvg_rasterizer.h"
#include "render/svg/svg_raster_cache.h"

namespace {
    void installSvgRaster(creact::ModuleHooks &hooks) {
        hooks.svgRasters.setRasterizer(&creact::rasterizeSvg);
    }

    constexpr creact_module kSvgRaster{"svg-raster", &installSvgRaster};
}

const creact_module *creact_module_svg_raster() {
    return &kSvgRaster;
}
