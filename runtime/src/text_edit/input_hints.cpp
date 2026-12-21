#include "text_edit/input_hints.h"

#include "text_edit/field_layout.h"
#include "text_edit/field_props.h"

#include <optional>
#include <span>
#include <string_view>
#include <utility>

namespace creact::text_edit {
    namespace {
        template<typename E>
        using KeywordValue = std::pair<std::string_view, E>;

        constexpr KeywordValue<InputMode> kModes[] = {
            {"text", InputMode::Text},       {"none", InputMode::None}, {"decimal", InputMode::Decimal},
            {"numeric", InputMode::Numeric}, {"tel", InputMode::Tel},   {"search", InputMode::Search},
            {"email", InputMode::Email},     {"url", InputMode::Url},
        };

        constexpr KeywordValue<InputMode> kTypeModes[] = {
            {"number", InputMode::Decimal}, {"email", InputMode::Email},   {"tel", InputMode::Tel},
            {"url", InputMode::Url},        {"search", InputMode::Search},
        };

        constexpr KeywordValue<EnterKeyHint> kEnterKeys[] = {
            {"enter", EnterKeyHint::Enter}, {"done", EnterKeyHint::Done},         {"go", EnterKeyHint::Go},
            {"next", EnterKeyHint::Next},   {"previous", EnterKeyHint::Previous}, {"search", EnterKeyHint::Search},
            {"send", EnterKeyHint::Send},
        };

        constexpr KeywordValue<AutoCapitalize> kCapitalize[] = {
            {"off", AutoCapitalize::None},     {"none", AutoCapitalize::None},
            {"on", AutoCapitalize::Sentences}, {"sentences", AutoCapitalize::Sentences},
            {"words", AutoCapitalize::Words},  {"characters", AutoCapitalize::Characters},
        };

        template<typename E>
        std::optional<E> keywordProp(const PrimitiveNode &node, const char *key,
                                     std::span<const KeywordValue<E>> table) {
            const std::string *s = stringProp(node, key);
            if (!s) return std::nullopt;

            for (const auto &[name, value]: table) {
                if (keywordEquals(*s, name)) return value;
            }

            return std::nullopt;
        }

        std::optional<bool> flagProp(const PrimitiveNode &node, const char *key) {
            const PropValue *v = node.props.find(key);
            if (!v) return std::nullopt;

            if (const bool *b = std::get_if<bool>(v)) return *b;

            if (const std::string *s = std::get_if<std::string>(v)) {
                if (keywordEquals(*s, "off") || keywordEquals(*s, "false")) return false;

                if (keywordEquals(*s, "on") || keywordEquals(*s, "true") || s->empty()) return true;
            }

            return std::nullopt;
        }

        bool wantsLiteralText(InputMode mode, bool secure) {
            return secure || mode == InputMode::Email || mode == InputMode::Url || mode == InputMode::Decimal ||
                   mode == InputMode::Numeric || mode == InputMode::Tel;
        }
    }

    InputHints inputHintsFor(const PrimitiveNode &node) {
        InputHints hints;
        hints.secure = isSecure(node);
        hints.multiline = isMultiline(node);
        hints.mode = keywordProp<InputMode>(node, "inputMode", kModes)
                         .value_or(keywordProp<InputMode>(node, "type", kTypeModes).value_or(InputMode::Text));
        hints.enterKey = keywordProp<EnterKeyHint>(node, "enterKeyHint", kEnterKeys).value_or(EnterKeyHint::Default);

        const bool plain = !wantsLiteralText(hints.mode, hints.secure);
        hints.capitalize = keywordProp<AutoCapitalize>(node, "autoCapitalize", kCapitalize)
                               .value_or(plain ? AutoCapitalize::Sentences : AutoCapitalize::None);

        std::optional<bool> correct = flagProp(node, "autoCorrect");
        if (!correct) correct = flagProp(node, "spellCheck");

        hints.autocorrect = !hints.secure && correct.value_or(plain);

        return hints;
    }
}
