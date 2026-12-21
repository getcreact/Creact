#ifndef CREACT_TESTS_UNIT_STRING_SEARCH_H
#define CREACT_TESTS_UNIT_STRING_SEARCH_H

#include <string_view>

namespace creact::test {
    inline bool contains(std::string_view text, std::string_view part) {
        return text.find(part) != std::string_view::npos;
    }
}

#endif
