#ifndef CREACT_HOST_HOST_IMPL_H
#define CREACT_HOST_HOST_IMPL_H

#include "creact/creact.hpp"

#include "assets/asset_sources.h"
#include "host/host_assets.h"
#include "host/host_frame.h"
#include "host/host_input.h"
#include "host/host_modules.h"
#include "host/host_reload.h"
#include "host/host_script.h"
#include "host/host_surface.h"
#include "host/host_tree.h"
#include "host/host_viewport.h"
#include "host/host_web_platform.h"
#include "host/last_error.h"
#include "host/pushed_events.h"
#include "host/router_slot.h"

#include <functional>
#include <memory>
#include <string>
#include <string_view>

namespace creact {
    class HostImpl {
    public:
        explicit HostImpl(Host::CreateInfo info);

        ~HostImpl();

        HostImpl(const HostImpl &) = delete;

        HostImpl &operator=(const HostImpl &) = delete;

        bool initialize();

        void adoptRouter(std::unique_ptr<IBridgeRouter> router);

        void adoptAssetSource(std::unique_ptr<IAssetSource> source);

        bool ok() const { return initialized_; }

        const char *lastError() const { return errors_.message(); }

        void tick(float dt);

        void renderFrame(int swW, int swH);

        void renderInto(void *commandBuffer, void *colorTarget, int swW, int swH);

        bool handleEvent(const creact_event &ev);

        bool needsRedraw() const { return frame_.needsRedraw(); }

        void requestRedraw() { frame_.requestRedraw(); }

        float nextDeadlineSeconds() const;

        void resize(int w, int h, float scale);

        void setSafeArea(const SafeAreaInsets &insets);

        void setSoftKeyboardInset(float bottom);

        void setColorScheme(int32_t scheme);

        void setPlatformConventions(const PlatformConventions &conventions);

        void pushEvent(std::string_view json);

        void setOpen(bool open);

        bool isOpen() const { return open_; }

        void requestReload();

        uint32_t reloadCount() const { return reload_.count(); }

        void surfaceLost() { frame_.surfaceLost(); }

        bool surfaceRestored(void *nativeWindow);

        void setCursorSink(std::function<void(creact_cursor)> sink);

        void setTextInputSink(std::function<void(bool, float, float, float, float, float)> sink);

        const TextInputArea &textInputArea() const { return input_.textInputArea(); }

        void setClipboard(ClipboardSink sink);

        void setPrimarySelection(ClipboardSink sink);

        HostWebPlatform &webPlatform() { return webPlatform_; }

        void invalidateTexture(const std::string &asset);

        void recordFailure(std::string message);

        void setModuleSpelling(ModuleSpelling spelling) { modules_.setSpelling(spelling); }

    private:
        bool init(std::string *error);

        void shutdown();

        void loadAssetTables();

        bool installModules(std::string *error);

        void recordMalformedTable(TableLoad load, const char *name, const std::string &parseError);

        bool mountScript(std::string *error);

        void unmountScript();

        bool rebuild();

        void runPendingReload();

        void tickScript(float dt);

        void routeTick(float dt, const FrameActivity &activity);

        void applyLifecycle(const creact_event &ev);

        void notePixelDensityChange(const creact_event &ev);

        void markEventRedraw(const creact_event &ev);

        PlatformConventions resolveRequestedConventions(const char *problemSource);

        void applyConventions(PlatformConventions resolved);

        void applyConventionEffects();

        Host::CreateInfo info_;
        RouterSlot router_;
        AssetSourceRef assetSource_;
        std::unique_ptr<IAssetSource> adoptedAssetSource_;
        LastError errors_;
        HostViewport viewport_;
        HostAssets assets_;
        HostModules modules_;
        HostSurface surface_;
        HostTree tree_;
        HostFrame frame_;
        HostScript script_;
        HostInput input_;
        HostWebPlatform webPlatform_;
        HostReload reload_;
        PushedEvents pushedEvents_;
        PlatformConventions requestedConventions_;

        bool initialized_ = false;
        bool open_ = true;
    };
}

struct creact_host final : creact::HostImpl {
    using creact::HostImpl::HostImpl;
};

#endif
