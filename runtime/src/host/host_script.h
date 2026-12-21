#ifndef CREACT_HOST_HOST_SCRIPT_H
#define CREACT_HOST_HOST_SCRIPT_H

#include "creact/creact.hpp"

#include "engine/js_runtime.h"
#include "host/host_viewport.h"

#include <memory>
#include <string>

namespace creact {
    class HostAssets;

    class HostScript {
    public:
        HostScript(const Host::CreateInfo &info, const HostAssets &assets, const HostViewport &viewport);

        bool create(IPrimitiveDriver *driver, IWebPlatform *platform, std::string *error);

        bool evalPreludeAndBundle(std::string *error);

        void pushViewport();

        void shutdownRuntime();

        void resetRuntime();

        JSRuntime *runtime() const { return js_.get(); }

    private:
        void evalPreludes();

        void evalGlobal(const char *name, const std::string &json);

        bool evalPrecompiledBundle();

        bool evalSourceBundle(std::string *error);

        const Host::CreateInfo &info_;
        const HostAssets &assets_;
        const HostViewport &viewport_;
        std::unique_ptr<JSRuntime> js_;
    };
}

#endif
