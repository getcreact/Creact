#ifndef CREACT_TEXT_EDIT_WORD_BOUNDARIES_H
#define CREACT_TEXT_EDIT_WORD_BOUNDARIES_H

#include "text_edit/text_boundaries.h"

#include <cstddef>
#include <string_view>

namespace creact::text_edit {
    size_t nextWordStart(std::string_view s, size_t byte);

    size_t nextWordEnd(std::string_view s, size_t byte);

    size_t prevWordStart(std::string_view s, size_t byte);

    ByteRange wordAt(std::string_view s, size_t byte);
}

#endif
