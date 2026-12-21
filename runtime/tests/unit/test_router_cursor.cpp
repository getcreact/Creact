#include "event_builders.h"
#include "router_harness.h"

#include "input/router.h"

#include "creact/creact_event.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        struct CursorWatch {
            creact_cursor seen;
            InputRouter router{nullptr};

            CursorWatch(PrimitiveNode *root, creact_cursor initial) : seen(initial) {
                router.setCursorSink([this](creact_cursor cursor) { seen = cursor; });
                router.setTreeRoot(root);
            }

            creact_cursor hoverCentreOf(const PrimitiveNode *node) {
                const creact_event move = pointerMove(node->layout.x + node->layout.w * 0.5f,
                                                      node->layout.y + node->layout.h * 0.5f);
                router.handleEvent(move, 400, 600, 400, 600);
                router.tick(1.0f / 60.0f, 400.0f, 600.0f);

                return seen;
            }
        };
    }

    TEST_CASE("router cursor: the cursor resolves from the hit node's ancestors, user-agent defaults included") {
        RouterTree f;
        PrimitiveNode *plain = f.add(f.root, R"({"width":100,"height":100})");
        PrimitiveNode *button = f.add(f.root, R"({"width":100,"height":100,"cursor":"pointer"})");
        PrimitiveNode *label = f.add(button, R"({"width":80,"height":20,"text":"go"})", PrimitiveType::Text);
        PrimitiveNode *field = f.add(f.root, R"({"width":100,"height":30})", PrimitiveType::TextInput);
        PrimitiveNode *blocked = f.add(f.root, R"({"width":100,"height":30,"cursor":"not-allowed"})",
                                       PrimitiveType::TextInput);
        f.settle(400.0f, 600.0f);
        CursorWatch watch(f.root, CREACT_CURSOR_DEFAULT);

        CHECK(watch.hoverCentreOf(plain) == CREACT_CURSOR_DEFAULT);
        CHECK(watch.hoverCentreOf(label) == CREACT_CURSOR_POINTER);
        CHECK(watch.hoverCentreOf(field) == CREACT_CURSOR_TEXT);
        CHECK(watch.hoverCentreOf(blocked) == CREACT_CURSOR_NOT_ALLOWED);
    }

    TEST_CASE("router cursor: buttons show the pointer by default, disabled ones the arrow, explicit cursors win") {
        RouterTree f;
        PrimitiveNode *button = f.add(f.root, R"({"width":100,"height":100,"role":"button"})");
        PrimitiveNode *label = f.add(button, R"({"width":80,"height":20,"text":"go"})", PrimitiveType::Text);
        PrimitiveNode *disabled = f.add(f.root, R"({"width":100,"height":100,"role":"button","disabled":true})");
        PrimitiveNode *styled = f.add(f.root, R"({"width":100,"height":100,"role":"button","cursor":"grab"})");
        PrimitiveNode *row = f.add(f.root, R"({"width":100,"height":100,"role":"button"})");
        PrimitiveNode *disabledInRow = f.add(row, R"({"width":50,"height":50,"role":"button","disabled":true})");
        f.settle(400.0f, 600.0f);
        CursorWatch watch(f.root, CREACT_CURSOR_NONE);

        CHECK(watch.hoverCentreOf(label) == CREACT_CURSOR_POINTER);
        CHECK(watch.hoverCentreOf(disabled) == CREACT_CURSOR_DEFAULT);
        CHECK(watch.hoverCentreOf(styled) == CREACT_CURSOR_GRAB);
        CHECK(watch.hoverCentreOf(disabledInRow) == CREACT_CURSOR_DEFAULT);
    }
}
