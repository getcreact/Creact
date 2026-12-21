#ifndef CREACT_TEXT_EDIT_TEXT_BOUNDARIES_H
#define CREACT_TEXT_EDIT_TEXT_BOUNDARIES_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace creact::text_edit {
    struct ByteRange {
        size_t begin = 0;
        size_t end = 0;
    };

    uint32_t codepointAt(std::string_view s, size_t byte);

    size_t snapToBoundary(std::string_view s, size_t byte);

    size_t nextBoundary(std::string_view s, size_t byte);

    size_t prevBoundary(std::string_view s, size_t byte);

    size_t clusterCount(std::string_view s, size_t byte);

    size_t byteForCluster(std::string_view s, size_t index);

    int utf16Units(std::string_view s, size_t byte);

    size_t utf16PrefixBytes(std::string_view s, int units);

    size_t byteForUtf16(std::string_view s, int units);

    size_t lineStart(std::string_view s, size_t byte);

    size_t lineEnd(std::string_view s, size_t byte);

    std::string stripControls(std::string_view s, bool keepNewlines, bool keepTabs);

    std::string normalizeNewlines(std::string_view s);
}

#endif
