#include <doctest/doctest.h>

#include "c_host_fixture.h"
#include "memory_host.h"

#include "assets/asset_names.h"
#include "creact/creact.h"
#include "creact/creact.hpp"

#include <string>

namespace creact::test {
    namespace {
        std::string focusedFieldBundle(const char *fieldProps) {
            return std::string("var root = __cr_engine.createPrimitive('box', '{}');") +
                   "var field = __cr_engine.createPrimitive('textinput', '" + fieldProps + "');" +
                   "__cr_engine.appendChild(root, field);"
                   "__cr_engine.setRoot(root);"
                   "__cr_native.setFocus(field);";
        }

        struct FocusedFieldHost {
            MemoryAssets assets;
            RecordingRouter router;
            creact::Host host;

            explicit FocusedFieldHost(const char *fieldProps)
                : assets({{creact::asset_names::kBundle, focusedFieldBundle(fieldProps)}}),
                  host(hostInfo(&assets, &router)) {
                REQUIRE(host.ok());
                settle(host);
            }

            creact_text_input_hints hints() const {
                creact_text_input_hints out{};
                out.struct_size = sizeof(out);
                out.input_mode = 99;
                REQUIRE(creact_host_get_text_input_hints(host.raw(), &out));

                return out;
            }
        };
    }

    TEST_CASE("text input hints C API: the getter answers defaults without a focused field") {
        creact_text_input_hints hints{};
        hints.input_mode = 99;
        CHECK_FALSE(creact_host_get_text_input_hints(nullptr, &hints));
        CHECK(hints.input_mode == 99);

        hints.struct_size = sizeof(hints);
        CHECK_FALSE(creact_host_get_text_input_hints(nullptr, &hints));
        CHECK(hints.input_mode == CREACT_INPUT_MODE_TEXT);
        CHECK(hints.autocapitalize == CREACT_AUTOCAPITALIZE_SENTENCES);
        CHECK(hints.autocorrect);
        CHECK_FALSE(creact_host_get_text_input_hints(nullptr, nullptr));

        creact_host_create_info ci = brokenCHostInfo();
        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);
        hints.struct_size = sizeof(hints);
        hints.input_mode = 99;
        CHECK_FALSE(creact_host_get_text_input_hints(guard.host, &hints));
        CHECK(hints.input_mode == CREACT_INPUT_MODE_TEXT);
        CHECK(hints.enter_key_hint == CREACT_ENTER_KEY_DEFAULT);
        CHECK(hints.autocapitalize == CREACT_AUTOCAPITALIZE_SENTENCES);
        CHECK(hints.autocorrect);
    }

    TEST_CASE("text input hints C API: the getter reports the focused field's hints") {
        FocusedFieldHost email(R"({"type":"email","enterKeyHint":"go"})");
        const creact_text_input_hints hints = email.hints();
        CHECK(hints.input_mode == CREACT_INPUT_MODE_EMAIL);
        CHECK(hints.enter_key_hint == CREACT_ENTER_KEY_GO);
        CHECK(hints.autocapitalize == CREACT_AUTOCAPITALIZE_NONE);
        CHECK_FALSE(hints.autocorrect);
        CHECK_FALSE(hints.multiline);
        CHECK_FALSE(hints.secure);

        FocusedFieldHost password(R"({"type":"password"})");
        CHECK(password.hints().secure);
        CHECK_FALSE(password.hints().autocorrect);
    }
}
