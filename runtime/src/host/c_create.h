#ifndef CREACT_HOST_C_CREATE_H
#define CREACT_HOST_C_CREATE_H

#include "creact/creact.h"

namespace creact {
    creact_host *createFromCInfo(const creact_host_create_info *info) noexcept;
}

#endif
