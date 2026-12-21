#ifndef CREACT_TESTS_UNIT_ROUTER_HARNESS_H
#define CREACT_TESTS_UNIT_ROUTER_HARNESS_H

#include <doctest/doctest.h>

#include "engine/js_runtime.h"
#include "event_builders.h"
#include "input/router.h"
#include "layout_fixture.h"
#include "null_driver.h"

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    struct PropsRecorder : NullDriver {
        struct Call {
            uint32_t handle;
            std::string json;
        };

        std::vector<Call> setPropsCalls;
        std::function<void(uint32_t, const std::string &)> onEvent;

        void setProps(uint32_t handle, const char *json, size_t len) override {
            setPropsCalls.push_back({handle, std::string(json, len)});
            if (onEvent) onEvent(handle, setPropsCalls.back().json);
        }
    };

    struct RouterTree : LayoutTree {
        std::vector<std::unique_ptr<creact::PrimitiveNode>> graveyard;
        creact::PrimitiveNode poison;

        RouterTree() : LayoutTree(1) { poison.handle = 0xDEAD; }

        void destroy(creact::PrimitiveNode *n, creact::InputRouter &router) {
            if (n->parent) layout.removeChild(n->parent, n);

            router.onNodeDestroyed(n);
            layout.detach(n);
            n->parent = &poison;
            graveyard.push_back(release(n));
        }
    };

    constexpr const char *kRecorder = R"JS(
__cr_input.subscribe(function (h, json) {
    var e = JSON.parse(json);
    if (e.path) {
        for (var i = 0; i < e.path.length; i++) __cr_engine.setProps(e.path[i], json);
    } else {
        __cr_engine.setProps(h, json);
    }
    return false;
});
)JS";

    struct RouterHarness {
        RouterTree tree;
        PropsRecorder driver;
        std::unique_ptr<creact::JSRuntime> js;
        std::unique_ptr<creact::InputRouter> router;
        float width = 400.0f;
        float height = 300.0f;

        explicit RouterHarness(std::function<double()> clockMs = {}) {
            creact::JSRuntime::Options opts;
            opts.driver = &driver;
            opts.clockMs = std::move(clockMs);
            js = std::make_unique<creact::JSRuntime>(std::move(opts));
            std::string err;
            REQUIRE(js->init(&err));
            REQUIRE(js->evalBundle(kRecorder, "<recorder>", &err));
            router = std::make_unique<creact::InputRouter>(js.get());
            router->setTreeRoot(tree.root);
        }

        ~RouterHarness() {
            router.reset();
            js->shutdown();
        }

        bool send(const creact_event &ev) {
            return router->handleEvent(ev, int(width), int(height), int(width), int(height));
        }

        void tick() { router->tick(1.0f / 60.0f, width, height); }

        void clear() { driver.setPropsCalls.clear(); }

        static std::string typeNeedle(const char *type) { return std::string("\"type\":\"") + type + "\""; }

        int countAll(const char *type) const {
            const std::string needle = typeNeedle(type);
            int n = 0;
            for (const auto &c: driver.setPropsCalls) {
                if (c.json.find(needle) != std::string::npos) ++n;
            }

            return n;
        }

        int count(uint32_t handle, const char *type) const {
            const std::string needle = typeNeedle(type);
            int n = 0;
            for (const auto &c: driver.setPropsCalls) {
                if (c.handle == handle && c.json.find(needle) != std::string::npos) ++n;
            }

            return n;
        }

        bool saw(uint32_t handle, const char *type) const { return count(handle, type) > 0; }

        bool sawAnything(uint32_t handle) const {
            for (const auto &c: driver.setPropsCalls) {
                if (c.handle == handle) return true;
            }

            return false;
        }

        std::vector<std::string> typesFor(uint32_t handle) const {
            std::vector<std::string> out;
            for (const auto &c: driver.setPropsCalls) {
                if (c.handle != handle) continue;

                const size_t start = c.json.find("\"type\":\"") + 8;
                out.push_back(c.json.substr(start, c.json.find('"', start) - start));
            }

            return out;
        }

        std::string lastJson(uint32_t handle, const char *type) const {
            const std::string needle = typeNeedle(type);
            for (auto it = driver.setPropsCalls.rbegin(); it != driver.setPropsCalls.rend(); ++it) {
                if (it->handle == handle && it->json.find(needle) != std::string::npos) return it->json;
            }

            return {};
        }
    };

    inline bool isEventFor(uint32_t handle, const std::string &json, uint32_t wantHandle, const char *type) {
        return handle == wantHandle && json.find(RouterHarness::typeNeedle(type)) != std::string::npos;
    }
}

#endif
