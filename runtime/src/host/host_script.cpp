#include "host/host_script.h"

#include "assets/asset_names.h"
#include "diagnostics/bench_probes.h"
#include "diagnostics/boot_timing.h"
#include "diagnostics/log.h"
#include "host/host_assets.h"

#include <optional>
#include <string>
#include <utility>

namespace creact {
    HostScript::HostScript(const Host::CreateInfo &info, const HostAssets &assets, const HostViewport &viewport)
        : info_(info), assets_(assets), viewport_(viewport) {
    }

    bool HostScript::create(IPrimitiveDriver *driver, IWebPlatform *platform, std::string *error) {
        CREACT_BOOT_PHASE("js.runtime_create");
        JSRuntime::Options jsOpts;
        jsOpts.driver = driver;
        jsOpts.router = info_.router;
        jsOpts.platform = platform;
        if (info_.jsMemoryLimitBytes != 0) jsOpts.memoryLimit = info_.jsMemoryLimitBytes;
        js_ = std::make_unique<JSRuntime>(std::move(jsOpts));

        return js_->init(error);
    }

    void HostScript::shutdownRuntime() {
        if (js_) js_->shutdown();
    }

    void HostScript::resetRuntime() {
        js_.reset();
    }

    void HostScript::pushViewport() {
        if (!js_) return;

        const std::string script = "globalThis.__cr_viewport = " + viewport_.toJSON() +
                                   ";"
                                   "if (globalThis.__cr_invalidateViewport) globalThis.__cr_invalidateViewport();";
        std::string err;
        if (!js_->evalBundle(script, "<creact-viewport>", &err)) {
            CREACT_LOG_WARN("viewport push failed: %s", err.c_str());
        }
    }

    bool HostScript::evalPreludeAndBundle(std::string *error) {
        CREACT_BOOT_PHASE("js.prelude_and_bundle");
        CREACT_BENCH_STAGE(Bundle);
        evalPreludes();
        if (evalPrecompiledBundle()) return true;

        return evalSourceBundle(error);
    }

    void HostScript::evalPreludes() {
        evalGlobal("__cr_styles", assets_.stylesJSON());
        evalGlobal("__cr_vars", assets_.varsJSON());
        evalGlobal("__cr_styles_mq", assets_.mqJSON());
        evalGlobal("__cr_viewport", viewport_.toJSON());
        evalGlobal("__cr_keyframes", assets_.keyframesJSON());
    }

    void HostScript::evalGlobal(const char *name, const std::string &json) {
        if (json.empty()) return;

        const std::string prelude = std::string("globalThis.") + name + " = " + json + ";";
        const std::string label = std::string("<") + name + "-prelude>";
        std::string err;
        if (!js_->evalBundle(prelude, label.c_str(), &err)) {
            CREACT_LOG_WARN("%s prelude eval failed: %s", name, err.c_str());
        }
    }

    bool HostScript::evalPrecompiledBundle() {
        const std::string &path = info_.bundleBytecodePath;
        if (path.empty()) return false;

        std::string err;
        if (js_->evalBytecodeFile(path, &err)) {
            CREACT_LOG_INFO("bundle loaded from precompiled image %s", path.c_str());

            return true;
        }

        CREACT_LOG_WARN("precompiled bundle %s unusable (%s), falling back to source", path.c_str(), err.c_str());

        return false;
    }

    bool HostScript::evalSourceBundle(std::string *error) {
        const std::string bundlePath = info_.assetsRoot + "/" + asset_names::kBundle;
        std::optional<std::string> bundle;
        {
            CREACT_BOOT_PHASE("bundle.file_read");
            bundle = assets_.read(asset_names::kBundle);
            if (!bundle) {
                if (error) *error = "couldn't open " + bundlePath;

                return false;
            }
        }

        std::string evalErr;
        JSRuntime::BundleLoadPath took = JSRuntime::BundleLoadPath::Source;
        if (!js_->evalBundleCached(*bundle, bundlePath.c_str(), info_.bundleCachePath, &evalErr, &took)) {
            if (error) *error = "bundle eval failed: " + evalErr;

            return false;
        }

        CREACT_LOG_INFO("bundle loaded from %s (%zu bytes of source)",
                        took == JSRuntime::BundleLoadPath::Cache ? "bytecode cache" : "source", bundle->size());

        return true;
    }
}
