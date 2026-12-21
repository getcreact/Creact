#include <doctest/doctest.h>

#include "engine_test_support.h"
#include "memory_host.h"
#include "string_search.h"

#include "assets/asset_names.h"

#include <string>

namespace creact::test {
    namespace asset_names = creact::asset_names;

    namespace {
        constexpr const char *kFieldValueUtf8 = "h\xC3\xA9"
                                                "llo \xF0\x9F\x98\x80";

        class NodeDriver : public NullDriver {
        public:
            creact::PrimitiveNode box;
            creact::PrimitiveNode field;

            NodeDriver() {
                box.type = creact::PrimitiveType::Box;
                field.type = creact::PrimitiveType::TextInput;
                field.paint.textValue = kFieldValueUtf8;
            }

            creact::PrimitiveNode *nodeForHandle(uint32_t handle) override {
                return handle == 1 ? &box : handle == 2 ? &field : nullptr;
            }
        };

        struct NodeFixture {
            NodeDriver driver;
            creact::JSRuntime rt;

            NodeFixture() : rt(options(&driver)) {
                std::string err;
                REQUIRE_MESSAGE(rt.init(&err), err);
            }

            static creact::JSRuntime::Options options(NodeDriver *d) {
                creact::JSRuntime::Options o;
                o.driver = d;

                return o;
            }

            bool holds(const std::string &expression) {
                std::string err;
                const bool ok = rt.evalBundle("if (!(" + expression + ")) throw new Error('failed');", "<test>", &err);
                if (!ok) MESSAGE(expression << ": " << err);

                return ok;
            }
        };

        constexpr const char *kSel = "JSON.stringify(__cr_native.getTextSelection(2))";

        constexpr const char *kDomBundle =
            "var root = __cr_engine.createPrimitive('box', '{\"width\":320,\"height\":240}');"
            "__cr_engine.setRoot(root);"
            "var field = __cr_engine.createPrimitive('textinput',"
            "  JSON.stringify({value: 'h\\u00e9llo \\ud83d\\ude00', width: 100, height: 20}));"
            "__cr_engine.appendChild(root, field);"
            "globalThis.layouts = 0;"
            "__cr_native.setLayoutListener(function () { layouts++; });"
            "__cr_native.subscribe(function (cmd) {"
            "  if (cmd !== 'report') { (0, eval)(cmd); return; }"
            "  __cr_native.dispatch(JSON.stringify({"
            "    layouts: layouts,"
            "    value: __cr_native.getTextValue(field),"
            "    sel: __cr_native.getTextSelection(field),"
            "    boxValue: __cr_native.getTextValue(root),"
            "    boxSel: __cr_native.getTextSelection(root)"
            "  }));"
            "});";

        std::string report(creact::Host &host, RecordingRouter &router) {
            host.pushEvent("report");
            settle(host);

            return router.last();
        }

        void tickFrames(creact::Host &host, int frames) {
            for (int i = 0; i < frames; ++i) host.tick(1.0f / 60.0f);
        }

        int layoutCount(creact::Host &host, RecordingRouter &router) {
            const std::string state = report(host, router);
            const std::string key = "\"layouts\":";
            const size_t at = state.find(key);
            REQUIRE(at != std::string::npos);

            return std::stoi(state.substr(at + key.size()));
        }
    }

    TEST_CASE("dom bindings: getTextValue and getTextSelection read a text input, null for other nodes") {
        NodeFixture f;

        CHECK(f.holds("__cr_native.getTextValue(1) === null && __cr_native.getTextSelection(1) === null"));
        CHECK(f.holds("__cr_native.getTextValue(9) === null"));
        CHECK(f.holds(
            "__cr_native.getTextValue(2) === 'h' + String.fromCharCode(0xe9) + 'llo ' + String.fromCharCode(0xd83d, 0xde00)"));
        CHECK(f.holds(std::string(kSel) + " === '{\"start\":0,\"end\":0,\"backward\":false}'"));
    }

    TEST_CASE("dom bindings: setTextSelection takes UTF-16 offsets, clamps, orders and keeps the direction") {
        NodeFixture f;
        const uint32_t revision = f.driver.field.editInput().edit.revision;

        CHECK(f.holds("(__cr_native.setTextSelection(2, 1, 8), true)"));
        CHECK(f.holds(std::string(kSel) + " === '{\"start\":1,\"end\":8,\"backward\":false}'"));
        CHECK(f.driver.field.editInput().edit.anchor == 1);
        CHECK(f.driver.field.editInput().edit.focus == f.driver.field.paint.textValue.size());
        CHECK(f.driver.field.editInput().edit.revision != revision);
        CHECK(f.driver.field.dirtyPaint);

        CHECK(f.holds("(__cr_native.setTextSelection(2, 99, 2, true), true)"));
        CHECK(f.holds(std::string(kSel) + " === '{\"start\":2,\"end\":8,\"backward\":true}'"));

        CHECK(f.holds("(__cr_native.setTextSelection(2, 7, 7), true)"));
        CHECK(f.holds(std::string(kSel) + " === '{\"start\":6,\"end\":6,\"backward\":false}'"));

        CHECK(f.holds("(__cr_native.setTextSelection(1, 0, 1), true)"));
        CHECK(f.driver.box.editInput().edit.focus == 0);
    }

    TEST_CASE("dom bindings: notifyLayout calls the listener on change or request, once per request") {
        NodeFixture f;
        REQUIRE(f.holds("(globalThis.calls = 0, __cr_native.setLayoutListener(() => { calls++; }), true)"));

        f.rt.notifyLayout(false);
        CHECK(f.holds("calls === 0"));
        f.rt.notifyLayout(true);
        CHECK(f.holds("calls === 1"));

        REQUIRE(f.holds("(__cr_native.requestLayoutNotify(), true)"));
        f.rt.notifyLayout(false);
        f.rt.notifyLayout(false);
        CHECK(f.holds("calls === 2"));

        REQUIRE(f.holds("(__cr_native.setLayoutListener(() => { throw new Error('observer broke'); }), true)"));
        f.rt.notifyLayout(true);
        REQUIRE(f.holds("(__cr_native.setLayoutListener(() => { calls++; }), true)"));
        f.rt.notifyLayout(true);
        CHECK(f.holds("calls === 3"));

        REQUIRE(f.holds("(__cr_native.setLayoutListener(null), true)"));
        f.rt.notifyLayout(true);
        CHECK(f.holds("calls === 3"));
    }

    TEST_CASE("dom bindings: the layout listener runs after frames that laid out, and on request") {
        MemoryAssets assets({{asset_names::kBundle, kDomBundle}});
        RecordingRouter router;
        creact::Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());
        settle(host);
        settle(host);

        const auto layouts = [&] { return layoutCount(host, router); };

        const int afterBoot = layouts();
        CHECK(afterBoot >= 1);

        tickFrames(host, 5);
        const int idle = layouts();
        tickFrames(host, 5);
        CHECK(layouts() == idle);

        host.pushEvent("__cr_engine.setProps(field, JSON.stringify({width: 140}))");
        settle(host);
        settle(host);
        CHECK(layouts() > idle);

        tickFrames(host, 3);
        const int before = layouts();
        host.pushEvent("__cr_native.requestLayoutNotify()");
        tickFrames(host, 3);
        CHECK(layouts() == before + 1);

        host.pushEvent("__cr_native.setLayoutListener(null); __cr_native.requestLayoutNotify();");
        settle(host);
        CHECK(layouts() == before + 1);
    }

    TEST_CASE("dom bindings: a text input in a real host tree reports its value and selection, a box reports null") {
        MemoryAssets assets({{asset_names::kBundle, kDomBundle}});
        RecordingRouter router;
        creact::Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());
        settle(host);

        const std::string state = report(host, router);

        CHECK(contains(state, std::string("\"value\":\"") + kFieldValueUtf8 + "\""));
        CHECK(contains(state, "\"sel\":{\"start\":0,\"end\":0,\"backward\":false}"));
        CHECK(contains(state, "\"boxValue\":null,\"boxSel\":null"));
    }
}
