#include "dom_events_fixture.h"
#include "string_search.h"

#include <string>

namespace creact::test {
    TEST_CASE("dom focus events: focus events say why focus moved and which node is on the other side") {
        Page p;
        p.h.router->setFocus(p.field);
        CHECK(contains(p.h.lastJson(p.field->handle, "focus"), "\"cause\":\"programmatic\""));

        p.h.clear();
        press(p.h, "Tab");
        const std::string blur = p.h.lastJson(p.field->handle, "blur");
        CHECK(contains(blur, "\"cause\":\"keyboard\""));
        CHECK(contains(blur, "\"relatedTarget\":" + std::to_string(p.button->handle)));
        const std::string focus = p.h.lastJson(p.button->handle, "focus");
        CHECK(contains(focus, "\"cause\":\"keyboard\""));
        CHECK(contains(focus, "\"relatedTarget\":" + std::to_string(p.field->handle)));
        CHECK(contains(focus, pathOf({p.button, p.h.tree.root})));

        p.h.clear();
        click(p.h, 10.0f, p.fieldY());
        CHECK(contains(p.h.lastJson(p.field->handle, "focus"), "\"cause\":\"pointer\""));
    }

    TEST_CASE("dom focus events: pressing a plain box does not focus it and blurs the focused field to nothing") {
        Page p;
        p.h.router->setFocus(p.field);
        p.h.clear();
        click(p.h, 10.0f, 10.0f);

        CHECK(p.h.saw(p.field->handle, "blur"));
        CHECK_FALSE(p.h.saw(p.inner->handle, "focus"));
        CHECK_FALSE(p.h.saw(p.outer->handle, "focus"));
    }

    TEST_CASE("dom focus events: a press inside a focusable node focuses that node") {
        Page p;
        PrimitiveNode *label = p.h.tree.add(p.button,
                                            R"({"position":"absolute","left":0,"top":0,"width":20,"height":10})");
        p.h.tree.settle();
        p.h.clear();
        click(p.h, label->layout.x + 2.0f, label->layout.y + 2.0f);

        CHECK(p.h.saw(p.button->handle, "focus"));
        CHECK_FALSE(p.h.saw(label->handle, "focus"));
    }

    TEST_CASE("dom focus events: a prevented press keeps focus where it was") {
        Page p;
        p.h.router->setFocus(p.field);
        preventWhere(p.h, "pointerDown");
        p.h.clear();
        click(p.h, 10.0f, p.buttonY());

        CHECK_FALSE(p.h.saw(p.field->handle, "blur"));
        CHECK_FALSE(p.h.saw(p.button->handle, "focus"));
    }
}
