#ifndef CREACT_INPUT_ROUTER_KEY_NAMES_H
#define CREACT_INPUT_ROUTER_KEY_NAMES_H

#include <cstdint>
#include <string>

namespace creact {
    std::string w3cKey(const char *shellKey, uint16_t modifiers);

    std::string editorKeyName(const char *shellKey);
}

#endif
