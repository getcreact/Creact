#ifndef CREACT_INPUT_ROUTER_POINTER_FIELDS_H
#define CREACT_INPUT_ROUTER_POINTER_FIELDS_H

#include "input/router/event_json.h"
#include "input/router/pointer_sample.h"

namespace creact {
    PointerFields pointerFieldsOf(const PointerSample &p);

    PointerFields pressFieldsOf(const PointerSample &p, bool down);
}

#endif
