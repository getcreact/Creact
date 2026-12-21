#ifndef CREACT_TESTS_UNIT_C_HOST_FIXTURE_H
#define CREACT_TESTS_UNIT_C_HOST_FIXTURE_H

#include "assets/asset_names.h"

#include "creact/creact.h"
#include "creact/modules/browser_layout.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace creact::test {
    inline const creact_module *const *browserLayoutModules() {
        static const creact_module *const modules[] = {creact_module_browser_layout()};

        return modules;
    }

    inline creact_host_create_info brokenCHostInfo() {
        creact_host_create_info ci{};
        ci.struct_size = sizeof(ci);
        ci.backend = CREACT_RENDER_BACKEND_AUTO;
        ci.logical_width = 320;
        ci.logical_height = 240;
        ci.device_scale = 1.0f;
        ci.assets_root = "creact-unit-tests/no-such-assets-root";
        ci.modules = browserLayoutModules();
        ci.module_count = 1;

        return ci;
    }

    inline void settle(creact_host *host) {
        creact_host_tick(host, 1.0f / 60.0f);
    }

    struct HostGuard {
        creact_host *host;

        explicit HostGuard(const creact_host_create_info &ci) : host(creact_host_create(&ci)) {}

        ~HostGuard() { creact_host_destroy(host); }

        HostGuard(const HostGuard &) = delete;

        HostGuard &operator=(const HostGuard &) = delete;
    };

    struct CBundle {
        const char *bundle;
        std::string dispatched;
        const char *modulesManifest = nullptr;
    };

    inline const char *bundleFile(const CBundle &b, const char *relPath) {
        if (std::strcmp(relPath, creact::asset_names::kBundle) == 0) return b.bundle;

        if (std::strcmp(relPath, creact::asset_names::kModules) == 0) return b.modulesManifest;

        return nullptr;
    }

    inline bool readBundle(void *user, const char *relPath, uint8_t **out, size_t *len) {
        const char *file = bundleFile(*static_cast<CBundle *>(user), relPath);
        if (!file) return false;

        *out = reinterpret_cast<uint8_t *>(const_cast<char *>(file));
        *len = std::strlen(file);

        return true;
    }

    inline bool bundleExists(void *user, const char *relPath) {
        return bundleFile(*static_cast<CBundle *>(user), relPath) != nullptr;
    }

    inline void captureDispatch(void *user, const char *json, size_t len) {
        static_cast<CBundle *>(user)->dispatched.assign(json, len);
    }

    struct CBundleHostInfo {
        CBundle bundle;
        creact_asset_source source{};
        creact_bridge_router router{};
        creact_host_create_info info{};

        explicit CBundleHostInfo(const char *script) : bundle{script, {}} {
            source.struct_size = sizeof(source);
            source.user = &bundle;
            source.read = &readBundle;
            source.exists = &bundleExists;
            router.struct_size = sizeof(router);
            router.user = &bundle;
            router.dispatch = &captureDispatch;
            info.struct_size = sizeof(info);
            info.logical_width = 320;
            info.logical_height = 240;
            info.device_scale = 1.0f;
            info.asset_source = &source;
            info.router = &router;
            info.modules = browserLayoutModules();
            info.module_count = 1;
        }

        CBundleHostInfo(const CBundleHostInfo &) = delete;

        CBundleHostInfo &operator=(const CBundleHostInfo &) = delete;
    };
}

#endif
