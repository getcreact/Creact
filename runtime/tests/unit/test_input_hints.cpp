#include "render/primitive_node.h"
#include "text_edit/input_hints.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    namespace {
        PrimitiveNode field() {
            PrimitiveNode n;
            n.type = PrimitiveType::TextInput;

            return n;
        }

        InputHints hintsWith(const char *key, const std::string &value) {
            PrimitiveNode n = field();
            n.props.set(key, value);

            return inputHintsFor(n);
        }
    }

    TEST_CASE("input hints: keyword props match in any letter case") {
        CHECK(hintsWith("inputMode", "Numeric").mode == InputMode::Numeric);
        CHECK(hintsWith("type", "EMAIL").mode == InputMode::Email);
        CHECK(hintsWith("enterKeyHint", "Done").enterKey == EnterKeyHint::Done);
        CHECK(hintsWith("autoCapitalize", "Words").capitalize == AutoCapitalize::Words);
        CHECK_FALSE(hintsWith("spellCheck", "FALSE").autocorrect);
        CHECK_FALSE(hintsWith("autoCorrect", "Off").autocorrect);
        CHECK(hintsWith("type", "Password").secure);
    }

    TEST_CASE("input hints: an empty spellCheck counts as on") {
        PrimitiveNode n = field();
        n.props.set("inputMode", std::string("email"));
        n.props.set("spellCheck", std::string(""));
        CHECK(inputHintsFor(n).autocorrect);
    }

    TEST_CASE("input hints: autoCapitalize keywords pick their mode and an unknown enterKeyHint falls back to default") {
        CHECK(hintsWith("autoCapitalize", "none").capitalize == AutoCapitalize::None);
        CHECK(hintsWith("autoCapitalize", "sentences").capitalize == AutoCapitalize::Sentences);
        CHECK(hintsWith("enterKeyHint", "launch").enterKey == EnterKeyHint::Default);
    }

    TEST_CASE("input hints: decimal and tel modes turn caps and autocorrect off by default") {
        for (const char *mode: {"decimal", "tel"}) {
            const InputHints h = hintsWith("inputMode", mode);
            CHECK(h.capitalize == AutoCapitalize::None);
            CHECK_FALSE(h.autocorrect);
        }
    }

    TEST_CASE("input hints: a password with a numeric inputMode stays secure with the numeric keyboard") {
        PrimitiveNode n = field();
        n.props.set("type", std::string("password"));
        n.props.set("inputMode", std::string("numeric"));
        const InputHints h = inputHintsFor(n);
        CHECK(h.secure);
        CHECK(h.mode == InputMode::Numeric);
        CHECK_FALSE(h.autocorrect);
    }

    TEST_CASE("input hints: a secure field is never multi-line") {
        PrimitiveNode n = field();
        n.editInput().secure = true;
        n.editInput().multiline = true;
        const InputHints h = inputHintsFor(n);
        CHECK(h.secure);
        CHECK_FALSE(h.multiline);
    }
}
