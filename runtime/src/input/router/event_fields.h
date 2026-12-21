#ifndef CREACT_INPUT_ROUTER_EVENT_FIELDS_H
#define CREACT_INPUT_ROUTER_EVENT_FIELDS_H

#include <cstdint>
#include <string>
#include <vector>

namespace creact {
    struct PrimitiveNode;

    using NodePath = std::vector<PrimitiveNode *>;

    enum class PointerKind : uint8_t { Mouse, Touch, None };

    struct PointerFields {
        float x = 0.0f;
        float y = 0.0f;
        int button = -1;
        uint32_t buttons = 0;
        int detail = -1;
        uint32_t pointerId = 0;
        PointerKind kind = PointerKind::Mouse;
        float pressure = 0.0f;
        uint16_t modifiers = 0;
        double timeMs = 0.0;
        PrimitiveNode *relatedTarget = nullptr;
        bool echo = false;
    };

    struct KeyFields {
        std::string key;
        std::string code;
        const char *legacyKey = "";
        const char *legacyCode = "";
        uint16_t modifiers = 0;
        bool down = true;
        bool repeat = false;
        double timeMs = 0.0;
    };
}

#endif
