#include <doctest/doctest.h>

#include "render/primitive_node.h"
#include "text_edit/input_hints.h"

#include <initializer_list>
#include <string>
#include <utility>

namespace creact::test {
    using namespace creact::text_edit;

    namespace {
        InputHints hintsWith(std::initializer_list<std::pair<const char *, PropValue>> props, bool multiline = false) {
            PrimitiveNode n;
            n.type = PrimitiveType::TextInput;
            n.editInput().multiline = multiline;
            for (const auto &p: props) n.props.set(p.first, p.second);

            return inputHintsFor(n);
        }
    }

    TEST_CASE("input hints: a plain field is text with sentence caps and autocorrect") {
        const InputHints h = hintsWith({});
        CHECK(h.mode == InputMode::Text);
        CHECK(h.capitalize == AutoCapitalize::Sentences);
        CHECK(h.autocorrect);
        CHECK_FALSE(h.multiline);
        CHECK_FALSE(h.secure);
        CHECK(h.enterKey == EnterKeyHint::Default);
        CHECK(hintsWith({}, true).multiline);
    }

    TEST_CASE("input hints: type picks the keyboard and turns off caps and autocorrect where they hurt") {
        CHECK(hintsWith({{"type", std::string("number")}}).mode == InputMode::Decimal);
        CHECK(hintsWith({{"type", std::string("tel")}}).mode == InputMode::Tel);
        CHECK(hintsWith({{"type", std::string("url")}}).mode == InputMode::Url);
        CHECK(hintsWith({{"type", std::string("search")}}).mode == InputMode::Search);

        const InputHints email = hintsWith({{"type", std::string("email")}});
        CHECK(email.mode == InputMode::Email);
        CHECK(email.capitalize == AutoCapitalize::None);
        CHECK_FALSE(email.autocorrect);

        const InputHints password = hintsWith({{"type", std::string("password")}});
        CHECK(password.secure);
        CHECK_FALSE(password.autocorrect);
        CHECK(password.capitalize == AutoCapitalize::None);
    }

    TEST_CASE("input hints: inputMode wins over type, and the explicit props win over defaults") {
        CHECK(hintsWith({{"type", std::string("text")}, {"inputMode", std::string("numeric")}}).mode ==
              InputMode::Numeric);
        CHECK(hintsWith({{"inputMode", std::string("none")}}).mode == InputMode::None);
        CHECK(hintsWith({{"inputMode", std::string("bogus")}, {"type", std::string("email")}}).mode ==
              InputMode::Email);

        CHECK(hintsWith({{"autoCapitalize", std::string("words")}}).capitalize == AutoCapitalize::Words);
        CHECK(hintsWith({{"autoCapitalize", std::string("characters")}}).capitalize == AutoCapitalize::Characters);
        CHECK(hintsWith({{"autoCapitalize", std::string("off")}}).capitalize == AutoCapitalize::None);
        CHECK(hintsWith({{"type", std::string("email")}, {"autoCapitalize", std::string("on")}}).capitalize ==
              AutoCapitalize::Sentences);

        CHECK_FALSE(hintsWith({{"autoCorrect", std::string("off")}}).autocorrect);
        CHECK_FALSE(hintsWith({{"spellCheck", false}}).autocorrect);
        CHECK(hintsWith({{"type", std::string("email")}, {"spellCheck", true}}).autocorrect);
        CHECK(hintsWith({{"autoCorrect", std::string("on")}, {"spellCheck", false}}).autocorrect);

        CHECK(hintsWith({{"enterKeyHint", std::string("send")}}).enterKey == EnterKeyHint::Send);
        CHECK(hintsWith({{"enterKeyHint", std::string("next")}}).enterKey == EnterKeyHint::Next);
    }
}
