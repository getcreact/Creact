#ifndef CREACT_MODULES_MODULE_H
#define CREACT_MODULES_MODULE_H

#include "creact/creact.h"
#include "modules/module_hooks.h"

struct creact_module {
    const char *name;
    void (*install)(creact::ModuleHooks &hooks);
};

#endif
