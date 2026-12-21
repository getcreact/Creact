#include "host/host_impl.h"

#include "assets/asset_names.h"
#include "diagnostics/boot_timing.h"

#include <string>
#include <utility>

namespace creact {
    HostImpl::HostImpl(Host::CreateInfo info)
        : info_(std::move(info)),
          router_(info_.router),
          assetSource_(info_.assetsRoot, info_.assetSource),
          viewport_(info_),
          assets_(info_.assetsRoot, assetSource_),
          frame_(info_, surface_, errors_),
          script_(info_, assets_, viewport_),
          input_(info_, surface_),
          webPlatform_(info_, input_) {
        info_.router = &router_;
        info_.assetSource = &assetSource_;
        requestedConventions_ = info_.conventions;
        info_.conventions = resolveRequestedConventions("CreateInfo::conventions");
    }

    HostImpl::~HostImpl() {
        shutdown();
    }

    bool HostImpl::initialize() {
        std::string err;
        if (init(&err)) return true;

        errors_.record(err.empty() ? std::string("creact::Host init failed") : "creact::Host init failed: " + err);

        return false;
    }

    void HostImpl::adoptRouter(std::unique_ptr<IBridgeRouter> router) {
        if (router) router_.adopt(std::move(router));
    }

    void HostImpl::adoptAssetSource(std::unique_ptr<IAssetSource> source) {
        if (!source) return;

        assetSource_.setSource(source.get());
        adoptedAssetSource_ = std::move(source);
    }

    void HostImpl::recordFailure(std::string message) {
        errors_.record(std::move(message));
    }

    bool HostImpl::init(std::string *error) {
        diag::markMilestone("boot.host_init_enter");
        loadAssetTables();
        if (!installModules(error)) return false;

        tree_.layout().setConventions(&info_.conventions);
        applyConventionEffects();
        if (!frame_.initRenderer(error)) return false;

        tree_.layout().setMeasureGlyphSource(frame_.measureGlyphs());

        if (!mountScript(error)) return false;

        if (info_.enableHotReload) reload_.wireWatcher(info_.assetsRoot);

        initialized_ = true;
        diag::markMilestone("boot.host_init_done");

        return true;
    }

    void HostImpl::shutdown() {
        frame_.reportHeadlessShutdown();
        script_.shutdownRuntime();
        input_.reset();
        tree_.setInput(nullptr);
        tree_.layout().setMeasureGlyphSource(nullptr);
        frame_.resetRenderer();
        tree_.destroyAll();
        script_.resetRuntime();
    }

    void HostImpl::loadAssetTables() {
        CREACT_BOOT_PHASE("assets.style_tables");
        std::string stylesError;
        recordMalformedTable(assets_.loadStyleTable(&stylesError), asset_names::kStyles, stylesError);
        tree_.layout().setStyleTable(&assets_.styleTable());

        std::string keyframesError;
        recordMalformedTable(assets_.loadKeyframeTable(&keyframesError), asset_names::kKeyframes, keyframesError);
        tree_.layout().setKeyframeTable(&assets_.keyframeTable());

        assets_.loadVarsJSON();
        assets_.loadMqJSON();
    }

    bool HostImpl::installModules(std::string *error) {
        ModuleHooks hooks{tree_.layout(), tree_.trackers().svgRasters()};

        return modules_.install(info_, assets_, hooks, errors_, error);
    }

    void HostImpl::recordMalformedTable(TableLoad load, const char *name, const std::string &parseError) {
        if (load == TableLoad::Malformed) errors_.record(std::string(name) + " parse failed: " + parseError);
    }

    bool HostImpl::mountScript(std::string *error) {
        if (!script_.create(&tree_, &webPlatform_, error)) return false;

        input_.create(script_.runtime());
        tree_.setInput(input_.router());
        tree_.createRoot();

        return script_.evalPreludeAndBundle(error);
    }

    void HostImpl::unmountScript() {
        script_.shutdownRuntime();
        script_.resetRuntime();
        input_.reset();
        tree_.setInput(nullptr);
        tree_.destroyAll();
    }

    bool HostImpl::rebuild() {
        unmountScript();
        loadAssetTables();
        modules_.checkReloadedManifest(assets_, errors_);

        std::string err;
        if (mountScript(&err)) return true;

        errors_.record("hot reload failed: " + err);

        return false;
    }

    void HostImpl::runPendingReload() {
        if (info_.enableHotReload) reload_.pollWatcher();

        if (!reload_.takePending()) return;

        reload_.perform([this] { return rebuild(); });
        frame_.requestRedraw();
    }

    void HostImpl::pushEvent(std::string_view json) {
        const bool firstWaiting = pushedEvents_.push(json);
        frame_.requestRedraw();
        if (firstWaiting) webPlatform_.wake();
    }

    void HostImpl::setOpen(bool open) {
        if (open && !open_) frame_.requestRedraw();

        open_ = open;
    }

    void HostImpl::requestReload() {
        reload_.request();
        frame_.requestRedraw();
    }

    bool HostImpl::surfaceRestored(void *nativeWindow) {
        if (nativeWindow) info_.nativeWindow = nativeWindow;

        input_.invalidatePointerDensity();
        frame_.requestRedraw();

        return frame_.restoreSurface(tree_.layout());
    }

    void HostImpl::invalidateTexture(const std::string &asset) {
        tree_.trackers().gifs().reload(asset);
        tree_.trackers().imageLoads().reload(asset);
        frame_.invalidateTexture(asset);
    }

    void HostImpl::setCursorSink(std::function<void(creact_cursor)> sink) {
        input_.setCursorSink(std::move(sink));
    }

    void HostImpl::setClipboard(ClipboardSink sink) {
        input_.setClipboard(std::move(sink));
    }

    void HostImpl::setPrimarySelection(ClipboardSink sink) {
        input_.setPrimarySelection(std::move(sink));
    }

    void HostImpl::setTextInputSink(std::function<void(bool, float, float, float, float, float)> sink) {
        input_.setTextInputSink(std::move(sink));
    }
}
