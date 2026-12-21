#ifndef CREACT_TESTS_UNIT_SHADER_FILES_H
#define CREACT_TESTS_UNIT_SHADER_FILES_H

#include "file_fixtures.h"

#include <algorithm>
#include <string>
#include <string_view>

namespace creact::test {
    inline std::string shaderSource(const std::string &relativePath) {
        std::string text = readFile(std::string(CREACT_SHADER_SOURCE_DIR) + "/" + relativePath);
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());

        return text;
    }

    inline size_t occurrences(std::string_view text, std::string_view needle) {
        size_t count = 0;
        for (size_t at = text.find(needle); at != std::string_view::npos; at = text.find(needle, at + needle.size())) {
            ++count;
        }

        return count;
    }
}

#endif
