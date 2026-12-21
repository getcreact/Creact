#ifndef CREACT_MODULES_MODULE_HOOKS_H
#define CREACT_MODULES_MODULE_HOOKS_H

namespace creact {
    class Layout;
    class SvgRasterCache;

    struct ModuleHooks {
        Layout &layout;
        SvgRasterCache &svgRasters;
    };
}

#endif
