#ifndef CREACT_TEXT_EDIT_INPUT_HINTS_H
#define CREACT_TEXT_EDIT_INPUT_HINTS_H

#include <cstdint>

namespace creact {
    struct PrimitiveNode;
}

namespace creact::text_edit {
    enum class InputMode : uint8_t { Text, None, Decimal, Numeric, Tel, Search, Email, Url };

    enum class EnterKeyHint : uint8_t { Default, Enter, Done, Go, Next, Previous, Search, Send };

    enum class AutoCapitalize : uint8_t { None, Sentences, Words, Characters };

    struct InputHints {
        InputMode mode = InputMode::Text;
        EnterKeyHint enterKey = EnterKeyHint::Default;
        AutoCapitalize capitalize = AutoCapitalize::Sentences;
        bool autocorrect = true;
        bool multiline = false;
        bool secure = false;

        bool operator==(const InputHints &) const = default;
    };

    InputHints inputHintsFor(const PrimitiveNode &node);
}

#endif
