#include <doctest/doctest.h>

#include "measure_scope.h"
#include "router_harness.h"

#include "text_edit/input_hints.h"
#include "text_edit/text_editor.h"

#include <string>
#include <vector>

namespace creact::test {
    namespace {
        struct FocusedTextInput {
            RouterHarness h;
            MeasureScope measure{h.tree.layout};
            std::vector<TextInputArea> areas;
            PrimitiveNode *field = nullptr;

            explicit FocusedTextInput(const std::string &props) {
                h.router->setKeymap(creact::text_edit::Keymap::Standard);
                h.router->setTextInputSink([this](const TextInputArea &a) { areas.push_back(a); });
                field = h.tree.add(h.tree.root, "{\"fontSize\":16" + props + "}", PrimitiveType::TextInput);
                h.tree.settle();
                h.router->setFocus(field);
                h.tick();
                h.clear();
            }

            void key(const char *name, uint16_t mods = CREACT_KMOD_NONE) {
                h.send(keyEvent(CREACT_EVENT_KEY_DOWN, name, mods));
            }
        };
    }

    TEST_CASE("text input features: a textarea without a height is rows lines tall") {
        FocusedTextInput two(R"(,"width":200,"multiline":true)");
        CHECK(two.field->layout.h == doctest::Approx(32.0f));

        FocusedTextInput four(R"(,"width":200,"multiline":true,"rows":4)");
        CHECK(four.field->layout.h == doctest::Approx(64.0f));

        FocusedTextInput input(R"(,"width":200)");
        CHECK(input.field->layout.h == doctest::Approx(16.0f));
    }

    TEST_CASE("text input features: an explicit height wins over rows, and a single-line input ignores rows") {
        FocusedTextInput sized(R"(,"width":200,"multiline":true,"rows":4,"height":50)");
        CHECK(sized.field->layout.h == doctest::Approx(50.0f));

        FocusedTextInput input(R"(,"width":200,"rows":4)");
        CHECK(input.field->layout.h == doctest::Approx(16.0f));
    }

    TEST_CASE("text input features: the text-input sink carries the field's keyboard hints") {
        FocusedTextInput e(R"(,"width":200,"height":24,"type":"email","enterKeyHint":"go")");
        REQUIRE_FALSE(e.areas.empty());
        const TextInputArea &a = e.areas.back();
        CHECK(a.active);
        CHECK(a.hints.mode == text_edit::InputMode::Email);
        CHECK(a.hints.enterKey == text_edit::EnterKeyHint::Go);
        CHECK_FALSE(a.hints.autocorrect);
    }

    TEST_CASE("text input features: the sink reports an inactive area when focus leaves the field") {
        FocusedTextInput e(R"(,"width":200,"height":24,"type":"email")");
        REQUIRE_FALSE(e.areas.empty());
        REQUIRE(e.areas.back().active);
        e.h.router->setFocus(nullptr);
        CHECK_FALSE(e.areas.back().active);
    }

    TEST_CASE("text input features: moving focus to another field reports that field's hints") {
        FocusedTextInput e(R"(,"width":200,"height":24,"type":"email","enterKeyHint":"go")");
        PrimitiveNode *notes = e.h.tree.add(
            e.h.tree.root, R"({"fontSize":16,"width":200,"height":48,"multiline":true})", PrimitiveType::TextInput);
        e.h.tree.settle();
        const size_t reports = e.areas.size();
        e.h.router->setFocus(notes);
        REQUIRE(e.areas.size() > reports);
        const TextInputArea &a = e.areas.back();
        CHECK(a.active);
        CHECK(a.hints.mode == text_edit::InputMode::Text);
        CHECK(a.hints.enterKey == text_edit::EnterKeyHint::Default);
        CHECK(a.hints.multiline);
        CHECK(a.hints.autocorrect);
        CHECK(a.y == doctest::Approx(notes->layout.y));
    }

    TEST_CASE("text input features: a multi-line field's IME rect is the caret's line") {
        FocusedTextInput e(R"(,"width":200,"height":100,"multiline":true,"value":"ab\ncd")");
        e.key("End", CREACT_KMOD_CTRL);
        e.h.tick();
        REQUIRE_FALSE(e.areas.empty());
        const TextInputArea a = e.areas.back();
        CHECK(a.x == doctest::Approx(e.field->layout.x));
        CHECK(a.w == doctest::Approx(e.field->layout.w));
        CHECK(a.y == doctest::Approx(e.field->layout.y + 16.0f));
        CHECK(a.h == doctest::Approx(16.0f));
        CHECK(a.caret == doctest::Approx(16.0f));
        CHECK(a.hints.multiline);

        e.key("Home", CREACT_KMOD_CTRL);
        e.h.tick();
        const TextInputArea first = e.areas.back();
        CHECK(first.y == doctest::Approx(e.field->layout.y));
        CHECK(first.h == doctest::Approx(16.0f));
        CHECK(first.caret == doctest::Approx(0.0f));
    }
}
