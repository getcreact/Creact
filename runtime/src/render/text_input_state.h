#ifndef CREACT_RENDER_TEXT_INPUT_STATE_H
#define CREACT_RENDER_TEXT_INPUT_STATE_H

#include "render/style/color.h"
#include "render/text_layout_cache.h"
#include "text_edit/text_edit_state.h"

#include <string>
#include <vector>

namespace creact {
    constexpr Color kDefaultPlaceholderColor{0.5f, 0.5f, 0.5f, 1.0f};
    constexpr Color kDefaultSelectionColor{0.2f, 0.565f, 1.0f, 0.4f};

    struct TextInputState {
        std::string placeholder;
        Color placeholderColor = kDefaultPlaceholderColor;
        Color selectionColor = kDefaultSelectionColor;
        int caretPos = 0;
        bool focused = false;
        bool secure = false;
        bool multiline = false;
        bool caretVisible = true;
        TextEditState edit;
        std::vector<TextLayoutCache> visibleLines;
    };

    inline const TextInputState kNoTextInput{};
}

#endif
