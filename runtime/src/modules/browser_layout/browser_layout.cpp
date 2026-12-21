#include "creact/modules/browser_layout.h"

#include "layout/layout.h"
#include "modules/module.h"

namespace {
    void installBrowserLayout(creact::ModuleHooks &hooks) {
        hooks.layout.useBrowserLayout();
    }

    constexpr creact_module kBrowserLayout{"browser-layout", &installBrowserLayout};
}

const creact_module *creact_module_browser_layout() {
    return &kBrowserLayout;
}
