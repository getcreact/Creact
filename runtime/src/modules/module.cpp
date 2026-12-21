#include "modules/module.h"

#include "creact/creact.hpp"

const char *creact_module_name(const creact_module *module) {
    return module ? module->name : "";
}

namespace creact {
    std::string_view Module::name() const {
        return creact_module_name(raw_);
    }
}
