#ifndef CREACT_LAYOUT_TEXT_CASE_H
#define CREACT_LAYOUT_TEXT_CASE_H

#include <cstdint>
#include <string>

namespace creact::text_case {
    uint32_t toUpper(uint32_t cp);

    uint32_t toLower(uint32_t cp);

    void appendUpper(uint32_t cp, std::string &out);
}

#endif
