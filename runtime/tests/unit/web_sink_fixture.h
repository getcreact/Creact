#ifndef CREACT_TESTS_UNIT_WEB_SINK_FIXTURE_H
#define CREACT_TESTS_UNIT_WEB_SINK_FIXTURE_H

#include "c_host_fixture.h"

#include "assets/asset_names.h"
#include "creact/creact.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace creact::test {
    inline constexpr const char *kEvalBundle = "__cr_native.subscribe(function (e) { var r;"
                                               " try { r = (0, eval)(e); } catch (x) { r = 'error: ' + x; }"
                                               " __cr_native.dispatch(String(r)); });";

    struct EvalHost {
        std::vector<std::string> dispatched;

        static bool read(void *, const char *relPath, uint8_t **out, size_t *len) {
            if (std::strcmp(relPath, creact::asset_names::kBundle) != 0) return false;

            *out = reinterpret_cast<uint8_t *>(const_cast<char *>(kEvalBundle));
            *len = std::strlen(kEvalBundle);

            return true;
        }

        static bool exists(void *, const char *relPath) {
            return std::strcmp(relPath, creact::asset_names::kBundle) == 0;
        }

        static void dispatch(void *user, const char *json, size_t len) {
            static_cast<EvalHost *>(user)->dispatched.emplace_back(json, len);
        }

        creact_asset_source source{};
        creact_bridge_router router{};

        creact_host_create_info info() {
            source.struct_size = sizeof(source);
            source.read = &read;
            source.exists = &exists;
            router.struct_size = sizeof(router);
            router.user = this;
            router.dispatch = &dispatch;

            creact_host_create_info ci{};
            ci.struct_size = sizeof(ci);
            ci.logical_width = 320;
            ci.logical_height = 240;
            ci.device_scale = 1.0f;
            ci.asset_source = &source;
            ci.router = &router;

            return ci;
        }

        std::string eval(creact_host *host, const std::string &js) {
            dispatched.clear();
            creact_host_push_event(host, js.c_str(), js.size());
            settle(host);

            return dispatched.empty() ? std::string("<nothing>") : dispatched.front();
        }

        std::string last() const { return dispatched.empty() ? std::string("<nothing>") : dispatched.back(); }
    };
}

#endif
