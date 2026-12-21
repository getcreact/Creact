#ifndef CREACT_TESTS_UNIT_MODULE_FIXTURE_H
#define CREACT_TESTS_UNIT_MODULE_FIXTURE_H

#include "creact/modules/browser_layout.h"
#include "creact/modules/svg_raster.h"
#include "layout/layout.h"
#include "modules/module.h"
#include "render/svg/svg_raster_cache.h"

namespace creact::test {
    inline void installModule(const creact_module *module, creact::Layout &layout, creact::SvgRasterCache &svgRasters) {
        creact::ModuleHooks hooks{layout, svgRasters};
        module->install(hooks);
    }

    inline void installBrowserLayout(creact::Layout &layout) {
        creact::SvgRasterCache unusedSvgRasters;
        installModule(creact_module_browser_layout(), layout, unusedSvgRasters);
    }

    inline void installSvgRaster(creact::SvgRasterCache &svgRasters) {
        creact::Layout unusedLayout;
        installModule(creact_module_svg_raster(), unusedLayout, svgRasters);
    }
}

#endif
