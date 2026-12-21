#include "host/c_create.h"

#include "creact/creact.hpp"

#include "host/c_adapters.h"
#include "host/c_boundary.h"
#include "host/c_conventions.h"
#include "host/host_factory.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        struct CCreateParts {
            std::unique_ptr<IBridgeRouter> router;
            std::unique_ptr<IAssetSource> assets;
            PlatformConventions conventions;
            std::vector<Module> modules;
            std::vector<Module> availableModules;
            std::string conventionProblems;
        };

        void copyResolvers(const creact_host_create_info &c, Host::CreateInfo &cxx) {
            if (auto fn = c.resolve_native_texture) {
                void *user = c.resolve_native_texture_user;
                cxx.resolveNativeTexture = [fn, user](const std::string &asset) { return fn(user, asset.c_str()); };
            }

            if (auto fn = c.resolve_gl_texture) {
                void *user = c.resolve_gl_texture_user;
                cxx.resolveGLTexture = [fn, user](const std::string &asset) { return fn(user, asset.c_str()); };
            }

            if (auto fn = c.resolve_button) {
                void *user = c.resolve_button_user;
                cxx.resolveButton = [fn, user](creact_button_role role) { return fn(user, role); };
            }
        }

        bool copyModules(const creact_module *const *list, size_t count, std::string_view field,
                         std::string_view countField, std::vector<Module> &out, std::string *error) {
            if (count == 0) return true;

            const std::string prefix = "creact_host_create_info." + std::string(field);
            if (!list) {
                if (error) *error = prefix + " is null but " + std::string(countField) + " is " + std::to_string(count);

                return false;
            }

            for (size_t i = 0; i < count; ++i) {
                if (!list[i]) {
                    if (error) *error = prefix + "[" + std::to_string(i) + "] is null";

                    return false;
                }

                out.emplace_back(list[i]);
            }

            return true;
        }

        bool knownBackend(int32_t backend, std::string *error) {
            if (backend >= CREACT_RENDER_BACKEND_AUTO && backend <= CREACT_RENDER_BACKEND_EXTERNAL) return true;

            if (error) {
                *error = "creact_host_create_info.backend is " + std::to_string(backend) +
                         ", which is not a creact_render_backend";
            }

            return false;
        }

        bool adaptRouter(const creact_bridge_router *in, CCreateParts &parts, std::string *error) {
            if (!in) return true;

            const std::optional<creact_bridge_router> router = copyVersionedStruct(in, "creact_bridge_router", error);
            if (!router) return false;

            parts.router = std::make_unique<CRouterAdapter>(*router);

            return true;
        }

        bool adaptAssetSource(const creact_asset_source *in, CCreateParts &parts, std::string *error) {
            if (!in) return true;

            const std::optional<creact_asset_source> source = copyVersionedStruct(in, "creact_asset_source", error);
            if (!source) return false;

            parts.assets = std::make_unique<CAssetSourceAdapter>(*source);

            return true;
        }

        bool adaptConventions(const creact_platform_conventions *in, CCreateParts &parts, std::string *error) {
            if (!in) return true;

            std::optional<PlatformConventions> conventions = convertPlatformConventions(in, &parts.conventionProblems,
                                                                                        error);
            if (!conventions) return false;

            parts.conventions = std::move(*conventions);

            return true;
        }

        bool adaptParts(const creact_host_create_info &c, CCreateParts &parts, std::string *error) {
            return knownBackend(c.backend, error) &&
                   copyModules(c.modules, c.module_count, "modules", "module_count", parts.modules, error) &&
                   copyModules(c.available_modules, c.available_module_count, "available_modules",
                               "available_module_count", parts.availableModules, error) &&
                   adaptRouter(c.router, parts, error) && adaptAssetSource(c.asset_source, parts, error) &&
                   adaptConventions(c.conventions, parts, error);
        }

        Host::CreateInfo toCxx(const creact_host_create_info &c, CCreateParts &parts) {
            Host::CreateInfo cxx;
            cxx.nativeWindow = c.native_window;
            cxx.nativeDevice = c.native_device;
            cxx.nativeQueue = c.native_queue;
            cxx.backend = static_cast<creact_render_backend>(c.backend);
            cxx.logicalWidth = c.logical_width;
            cxx.logicalHeight = c.logical_height;
            cxx.deviceScale = c.device_scale;
            cxx.assetsRoot = orEmpty(c.assets_root);
            cxx.enableHotReload = c.enable_hot_reload;
            cxx.bundleCachePath = orEmpty(c.bundle_cache_path);
            cxx.bundleBytecodePath = orEmpty(c.bundle_bytecode_path);
            cxx.jsMemoryLimitBytes = static_cast<size_t>(c.js_memory_limit_bytes);
            cxx.conventions = std::move(parts.conventions);
            cxx.storageDir = orEmpty(c.storage_dir);
            cxx.windowFocused = !c.window_unfocused;
            cxx.windowHidden = c.window_hidden;
            cxx.modules = std::move(parts.modules);
            cxx.availableModules = std::move(parts.availableModules);
            cxx.nativeDeviceFlags = c.native_device_flags;
            copyResolvers(c, cxx);

            return cxx;
        }

        creact_host *create(const creact_host_create_info *in) {
            if (!in) {
                recordCreateFailure("creact_host_create_info is null");

                return nullptr;
            }

            std::string error;
            CCreateParts parts;
            const std::optional<creact_host_create_info> info = copyVersionedStruct(in, "creact_host_create_info",
                                                                                    &error);
            if (!info || !adaptParts(*info, parts, &error)) {
                recordCreateFailure(error);

                return nullptr;
            }

            return createHost(toCxx(*info, parts), std::move(parts.router), std::move(parts.assets),
                              parts.conventionProblems, ModuleSpelling::C);
        }
    }

    creact_host *createFromCInfo(const creact_host_create_info *info) noexcept {
        return guardedCreate([&] { return create(info); });
    }
}
