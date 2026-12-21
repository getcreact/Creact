#include <doctest/doctest.h>

#include "string_search.h"
#include "text_editing_fixture.h"

#include <atomic>
#include <thread>

namespace creact::test {
    TEST_CASE("text editing: copy, cut and paste go through the clipboard sink") {
        TextEditingHarness f;
        f.type("hello");
        f.key("A", CREACT_KMOD_CTRL);
        f.key("C", CREACT_KMOD_CTRL);
        REQUIRE(f.clipboard.writes.size() == 1);
        CHECK(f.clipboard.writes[0] == "hello");

        f.key("X", CREACT_KMOD_CTRL);
        CHECK(f.value().empty());
        CHECK(f.clipboard.writes.size() == 2);

        f.clipboard.contents = "pasted";
        f.key("V", CREACT_KMOD_CTRL);
        CHECK(f.value() == "pasted");
        CHECK(contains(f.lastChange(), R"("value":"pasted")"));
    }

    TEST_CASE("text editing: a paste is a textInput too, and preventing it keeps the field as it was") {
        TextEditingHarness f;
        f.clipboard.contents = "pasted";
        f.key("V", CREACT_KMOD_CTRL);
        CHECK(f.h.count(f.field->handle, "textInput") == 1);
        CHECK(contains(f.h.lastJson(f.field->handle, "textInput"), R"("text":"pasted")"));
        CHECK(f.value() == "pasted");

        TextEditingHarness g;
        g.preventOn("textInput");
        g.clipboard.contents = "pasted";
        g.key("V", CREACT_KMOD_CTRL);
        CHECK(g.value().empty());
    }

    TEST_CASE("text editing: a clipboard answer that comes later is pasted on the next tick, if focus stayed") {
        TextEditingHarness f;
        f.clipboard.async = true;
        f.clipboard.contents = "later";
        f.key("V", CREACT_KMOD_CTRL);
        CHECK(f.value().empty());
        REQUIRE(f.clipboard.pending);
        f.clipboard.pending("later", true);
        CHECK(f.value().empty());
        f.h.tick();
        CHECK(f.value() == "later");

        f.key("V", CREACT_KMOD_CTRL);
        f.h.router->setFocus(nullptr);
        f.clipboard.pending("dropped", true);
        f.h.tick();
        CHECK(f.value() == "later");
    }

    TEST_CASE("text editing: a clipboard answer from another thread is pasted on a tick of the host thread") {
        TextEditingHarness f;
        f.clipboard.async = true;
        f.key("V", CREACT_KMOD_CTRL);
        REQUIRE(f.clipboard.pending);

        std::atomic<bool> answered = false;
        std::thread worker([&answered, done = std::move(f.clipboard.pending)] {
            done("threaded", true);
            answered = true;
        });
        while (!answered) f.h.tick();
        worker.join();
        f.h.tick();
        CHECK(f.value() == "threaded");
    }

    TEST_CASE("text editing: a secure field never puts its value on the clipboard") {
        TextEditingHarness f(R"(,"secure":true)");
        f.type("hunter2");
        f.key("A", CREACT_KMOD_CTRL);
        f.key("C", CREACT_KMOD_CTRL);
        f.key("X", CREACT_KMOD_CTRL);
        CHECK(f.clipboard.writes.empty());
        CHECK(f.value() == "hunter2");
        CHECK(contains(f.lastChange(), R"("value":"hunter2")"));
    }

    TEST_CASE("text editing: a selection is offered as the primary selection, a drag only once on release") {
        TextEditingHarness f;
        FakeClipboard primary;
        f.h.router->setPrimarySelection(primary.sink());
        f.type("hello world");
        CHECK(primary.writes.empty());

        f.key("ArrowLeft", CREACT_KMOD_SHIFT);
        REQUIRE(primary.writes.size() == 1);
        CHECK(primary.writes[0] == "d");

        f.clock += 1000.0;
        f.press(8.0f, 12.0f);
        f.drag(24.0f);
        f.drag(40.0f);
        CHECK(primary.writes.size() == 1);
        f.release(40.0f, 12.0f);
        REQUIRE(primary.writes.size() == 2);
        CHECK(primary.writes[1] == "ello");
        CHECK(f.clipboard.writes.empty());
    }

    TEST_CASE("text editing: a middle click pastes the primary selection where it lands") {
        TextEditingHarness f;
        FakeClipboard primary;
        f.h.router->setPrimarySelection(primary.sink());
        f.type("held");
        primary.contents = "X";
        f.middleClick(17.0f);
        CHECK(f.value() == "heXld");
        CHECK(contains(f.h.lastJson(f.field->handle, "textInput"), R"("text":"X")"));
        CHECK(primary.reads == 1);
        CHECK(f.clipboard.reads == 0);
    }

    TEST_CASE("text editing: without a primary selection sink a middle click pastes nothing") {
        TextEditingHarness f;
        f.type("held");
        f.clipboard.contents = "X";
        f.middleClick(17.0f);
        CHECK(f.value() == "held");
        CHECK(f.clipboard.reads == 0);
    }

    TEST_CASE("text editing: a secure field never offers its selection as the primary selection") {
        TextEditingHarness f(R"(,"secure":true)");
        FakeClipboard primary;
        f.h.router->setPrimarySelection(primary.sink());
        f.type("hunter2");
        f.key("A", CREACT_KMOD_CTRL);
        f.key("ArrowLeft", CREACT_KMOD_SHIFT);
        CHECK(primary.writes.empty());
    }
}
