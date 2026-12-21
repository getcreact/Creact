#include <doctest/doctest.h>

#include "c_host_fixture.h"

#include "creact/creact.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace creact::test {
    namespace {
        bool lastErrorMentions(const char *text) {
            return std::string(creact_host_last_error(nullptr)).find(text) != std::string::npos;
        }
    }

    TEST_CASE("c api create: a missing struct_size or one below the first released layout is rejected") {
        creact_host_create_info ci = brokenCHostInfo();
        ci.struct_size = 0;
        CHECK(creact_host_create(&ci) == nullptr);
        CHECK(lastErrorMentions("struct_size"));

        ci.struct_size = offsetof(creact_host_create_info, window_hidden);
        CHECK(creact_host_create(&ci) == nullptr);

        CHECK(creact_host_create(nullptr) == nullptr);
        CHECK(lastErrorMentions("null"));
    }

    TEST_CASE("c api create: a larger struct is accepted only when the unknown tail is zero") {
        struct Grown {
            creact_host_create_info info;
            uint64_t newerField;
        };

        Grown grown{};
        grown.info = brokenCHostInfo();
        grown.info.struct_size = sizeof(Grown);

        creact_host *host = creact_host_create(&grown.info);
        CHECK(host != nullptr);
        CHECK(std::string(creact_host_last_error(nullptr)).empty());
        creact_host_destroy(host);

        grown.newerField = 1;
        CHECK(creact_host_create(&grown.info) == nullptr);
        CHECK(lastErrorMentions("newer headers"));
    }

    TEST_CASE("c api create: a backend outside creact_render_backend is rejected") {
        creact_host_create_info ci = brokenCHostInfo();
        ci.backend = 4;
        CHECK(creact_host_create(&ci) == nullptr);
        CHECK(lastErrorMentions("creact_host_create_info.backend is 4"));

        ci.backend = -1;
        CHECK(creact_host_create(&ci) == nullptr);
        CHECK(lastErrorMentions("backend is -1"));
    }

    TEST_CASE("c api create: a null module entry and a module count without a list are rejected") {
        const creact_module *const withNull[] = {creact_module_browser_layout(), nullptr};
        creact_host_create_info ci = brokenCHostInfo();
        ci.modules = withNull;
        ci.module_count = 2;
        CHECK(creact_host_create(&ci) == nullptr);
        CHECK(lastErrorMentions("creact_host_create_info.modules[1] is null"));

        ci = brokenCHostInfo();
        ci.available_modules = nullptr;
        ci.available_module_count = 3;
        CHECK(creact_host_create(&ci) == nullptr);
        CHECK(lastErrorMentions("creact_host_create_info.available_modules is null but available_module_count is 3"));
    }

    TEST_CASE("c api create: creact_module_name names a module and tolerates null") {
        CHECK(std::string(creact_module_name(creact_module_browser_layout())) == "browser-layout");
        CHECK(std::string(creact_module_name(nullptr)).empty());
    }

    TEST_CASE("c api create: the router and asset source struct_size are validated too") {
        creact_bridge_router router{};
        creact_asset_source assets{};
        creact_host_create_info ci = brokenCHostInfo();

        ci.router = &router;
        CHECK(creact_host_create(&ci) == nullptr);
        CHECK(lastErrorMentions("creact_bridge_router"));

        router.struct_size = sizeof(router);
        ci.asset_source = &assets;
        CHECK(creact_host_create(&ci) == nullptr);
        CHECK(lastErrorMentions("creact_asset_source"));

        assets.struct_size = sizeof(assets);
        creact_host *host = creact_host_create(&ci);
        CHECK(host != nullptr);
        creact_host_destroy(host);
    }
}
