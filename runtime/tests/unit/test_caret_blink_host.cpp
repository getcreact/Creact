#include <doctest/doctest.h>

#include "memory_host.h"
#include "module_fixture.h"

#include "assets/asset_names.h"
#include "host/host_tree.h"

#include <cstdint>
#include <limits>
#include <string>

namespace creact::test {
    namespace {
        constexpr float kInfinity = std::numeric_limits<float>::infinity();
    }

    TEST_CASE("caret blink host: text inputs are tracked from create to destroy") {
        creact::HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const uint32_t box = tree.createPrimitive("box", "", 0);
        const uint32_t input = tree.createPrimitive("textinput", "", 0);
        tree.setRoot(box);
        tree.appendChild(box, input);
        CHECK(tree.trackers().caretBlink().trackedCount() == 1);

        tree.destroyPrimitive(box);
        CHECK(tree.trackers().caretBlink().trackedCount() == 0);
        tree.destroyAll();
    }

    TEST_CASE("caret blink host: a focused input sets the deadline to the next toggle, an unfocused one leaves it infinite") {
        const auto deadlineFor = [](const char *focused, int caretBlinkMs) {
            const std::string bundle = std::string("var h = __cr_engine.createPrimitive('textinput', "
                                                   "'{\"width\":100,\"height\":20,\"value\":\"ab\",\"caretPos\":2,"
                                                   "\"focused\":") +
                                       focused + "}');__cr_engine.setRoot(h);";
            MemoryAssets assets({{creact::asset_names::kBundle, bundle}});
            RecordingRouter router;
            creact::Host::CreateInfo info = hostInfo(&assets, &router);
            info.conventions.caretBlinkMs = caretBlinkMs;
            creact::Host host(info);
            REQUIRE(host.ok());

            settle(host);

            return host.nextDeadlineSeconds();
        };

        const float blinking = deadlineFor("true", 530);
        CHECK(blinking > 0.0f);
        CHECK(blinking <= 0.53f);
        CHECK(deadlineFor("false", 530) == kInfinity);
        CHECK(deadlineFor("true", -1) == kInfinity);
    }

    TEST_CASE("caret blink host: image loads track only images, the caret only text inputs") {
        creact::HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const uint32_t box = tree.createPrimitive("box", "", 0);
        const uint32_t text = tree.createPrimitive("text", "", 0);
        const uint32_t image = tree.createPrimitive("image", "", 0);
        const uint32_t input = tree.createPrimitive("textinput", "", 0);
        CHECK(tree.trackers().imageLoads().trackedCount() == 1);
        CHECK(tree.trackers().caretBlink().trackedCount() == 1);

        tree.destroyPrimitive(box);
        tree.destroyPrimitive(text);
        CHECK(tree.trackers().imageLoads().trackedCount() == 1);
        CHECK(tree.trackers().caretBlink().trackedCount() == 1);

        tree.destroyPrimitive(image);
        CHECK(tree.trackers().imageLoads().trackedCount() == 0);
        CHECK(tree.trackers().caretBlink().trackedCount() == 1);

        tree.destroyPrimitive(input);
        CHECK(tree.trackers().caretBlink().trackedCount() == 0);
        tree.destroyAll();
    }
}
