#ifndef CREACT_MODULES_SVG_RASTER_HPP
#define CREACT_MODULES_SVG_RASTER_HPP

#include "creact/creact.hpp"
#include "creact/modules/svg_raster.h"

namespace creact {
    inline Module svgRaster() {
        return Module(creact_module_svg_raster());
    }
}

#endif
