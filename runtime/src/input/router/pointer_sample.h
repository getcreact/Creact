#ifndef CREACT_INPUT_ROUTER_POINTER_SAMPLE_H
#define CREACT_INPUT_ROUTER_POINTER_SAMPLE_H

#include <cstdint>

namespace creact {
    struct PointerSample {
        float x = 0.0f;
        float y = 0.0f;
        int button = -1;
        uint32_t id = 0;
        bool touch = false;
        uint16_t modifiers = 0;
        double timeMs = 0.0;
        uint32_t buttons = 0;
        int clicks = 0;
        float pressure = -1.0f;
    };
}

#endif
