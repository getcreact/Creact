#include <doctest/doctest.h>

#include "text_editing_fixture.h"

namespace creact::test {
    TEST_CASE("text editing: click places the caret, drag selects, Shift+click extends") {
        TextEditingHarness f;
        f.type("hello world");
        f.click(17.0f);
        CHECK(f.field->editInput().edit.focus == 2);
        CHECK_FALSE(f.field->editInput().edit.hasSelection());

        f.clock += 1000.0;
        f.press(8.0f, 12.0f);
        f.drag(40.0f);
        CHECK(f.field->editInput().edit.anchor == 1);
        CHECK(f.field->editInput().edit.focus == 5);
        f.release(40.0f, 12.0f);
        f.drag(80.0f);
        CHECK(f.field->editInput().edit.focus == 5);

        f.clock += 1000.0;
        f.click(80.0f, 12.0f, CREACT_KMOD_SHIFT);
        CHECK(f.field->editInput().edit.anchor == 1);
        CHECK(f.field->editInput().edit.focus == 10);
    }

    TEST_CASE("text editing: quick clicks in one spot count up to a word and then the whole field") {
        TextEditingHarness f;
        f.type("hello big world");
        f.click(52.0f);
        f.clock += 100.0;
        f.click(53.0f);
        CHECK(f.field->editInput().edit.anchor == 6);
        CHECK(f.field->editInput().edit.focus == 9);
        f.clock += 100.0;
        f.click(52.0f);
        CHECK(f.field->editInput().edit.anchor == 0);
        CHECK(f.field->editInput().edit.focus == 15);

        f.clock += 2000.0;
        f.click(52.0f);
        CHECK_FALSE(f.field->editInput().edit.hasSelection());
    }

    TEST_CASE("text editing: a pointerDown handler's preventDefault keeps the caret where it was") {
        TextEditingHarness f;
        f.type("abc");
        f.preventOn("pointerDown");
        f.click(0.0f);
        CHECK(f.field->editInput().edit.focus == 3);
    }

    TEST_CASE("text editing: Tab into a field selects its text, focus flags follow the router") {
        RouterHarness h;
        MeasureScope measure{h.tree.layout};
        PrimitiveNode *a = h.tree.add(h.tree.root, R"({"width":100,"height":20,"value":"first"})",
                                      PrimitiveType::TextInput);
        PrimitiveNode *b = h.tree.add(h.tree.root, R"({"width":100,"height":20,"value":"second"})",
                                      PrimitiveType::TextInput);
        h.tree.settle();
        h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "Tab", CREACT_KMOD_NONE));
        CHECK(a->editInput().edit.focused);
        CHECK(a->editInput().edit.anchor == 0);
        CHECK(a->editInput().edit.focus == 5);
        CHECK(h.saw(a->handle, "select"));

        h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "Tab", CREACT_KMOD_NONE));
        CHECK_FALSE(a->editInput().edit.focused);
        CHECK(b->editInput().edit.focused);
        CHECK(b->editInput().edit.focus == 6);
    }
}
