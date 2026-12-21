#include "dom_events_fixture.h"
#include "string_search.h"

#include "text_edit/text_editor.h"

#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("dom events: window listeners hear resize, orientation, focus, blur and visibility changes") {
        RouterHarness h;
        h.tree.settle();
        h.tick();
        h.clear();

        h.width = 500.0f;
        h.tick();
        CHECK(contains(h.lastJson(h.tree.root->handle, "resize"), "\"window\":true"));
        CHECK(contains(h.lastJson(h.tree.root->handle, "resize"), "\"width\":500.00"));
        CHECK_FALSE(h.saw(h.tree.root->handle, "orientationchange"));

        h.width = 200.0f;
        h.tick();
        CHECK(h.saw(h.tree.root->handle, "orientationchange"));

        h.send(bareEvent(CREACT_EVENT_WINDOW_FOCUS_LOST));
        h.send(bareEvent(CREACT_EVENT_WINDOW_FOCUS_GAINED));
        CHECK(h.count(h.tree.root->handle, "blur") == 1);
        CHECK(h.count(h.tree.root->handle, "focus") == 1);

        h.send(bareEvent(CREACT_EVENT_APP_BACKGROUND));
        CHECK(contains(h.lastJson(h.tree.root->handle, "visibilitychange"), "\"hidden\":true"));
        h.send(bareEvent(CREACT_EVENT_WINDOW_OCCLUDED));
        CHECK(h.count(h.tree.root->handle, "visibilitychange") == 1);
        h.send(bareEvent(CREACT_EVENT_APP_FOREGROUND));
        CHECK(contains(h.lastJson(h.tree.root->handle, "visibilitychange"), "\"hidden\":false"));
    }

    TEST_CASE("dom events: a prevented copy leaves the clipboard alone and a prevented cut keeps the text") {
        RouterHarness h;
        PrimitiveNode *field = h.tree.add(
            h.tree.root, R"({"position":"absolute","left":0,"top":0,"width":200,"height":30,"value":"hello"})",
            PrimitiveType::TextInput);
        h.tree.settle();
        std::vector<std::string> written;
        ClipboardSink sink;
        sink.write = [&written](const char *t) {
            written.emplace_back(t);
            return true;
        };
        h.router->setClipboard(sink);
        h.router->setKeymap(creact::text_edit::Keymap::Standard);
        h.router->setFocus(field);
        preventWhere(h, "cut");
        preventWhere(h, "copy");

        press(h, "A", CREACT_KMOD_CTRL);
        press(h, "C", CREACT_KMOD_CTRL);
        CHECK(h.saw(field->handle, "copy"));
        CHECK(contains(h.lastJson(field->handle, "copy"), "\"text\":\"hello\""));
        CHECK(written.empty());

        press(h, "X", CREACT_KMOD_CTRL);
        CHECK(h.saw(field->handle, "cut"));
        CHECK(field->paint.textValue == "hello");
        CHECK(written.empty());
    }
}
