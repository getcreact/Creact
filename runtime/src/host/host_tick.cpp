#include "host/host_impl.h"

#include "diagnostics/bench_probes.h"
#include "diagnostics/boot_timing.h"
#include "engine/js_runtime.h"
#include "input/router.h"
#include "render/style/animator.h"

#include <algorithm>
#include <string>

namespace creact {
    namespace {
        void dispatchMotionEvents(Layout &layout, JSRuntime &runtime) {
            if (!layout.hasMotionEvents()) return;

            for (const MotionDispatch &event: layout.takeMotionEvents()) {
                if (!runtime.wantsInputEvent(event.type)) continue;

                for (const uint32_t handle: event.path) {
                    if (runtime.dispatchInputEvent(handle, event.json).stopped) break;
                }
            }
        }
    }

    void HostImpl::tick(float dt) {
        input_.refreshTextInputScale();
        runPendingReload();
        if (!script_.runtime() || !open_) return;

        pushedEvents_.deliverTo(*script_.runtime());
        tickScript(dt);
    }

    void HostImpl::tickScript(float dt) {
        {
            CREACT_BOOT_PHASE("js.tick");
            CREACT_BENCH_STAGE(Js);
            script_.runtime()->tick();
        }
        frame_.noteFirstCommit(tree_.root() && !tree_.root()->children.empty());

        tree_.trackers().imageLoads().update(info_.assetSource, tree_.layout());
        const FrameActivity activity = frame_.advance(tree_.layout(), tree_.root(), dt);
        dispatchMotionEvents(tree_.layout(), *script_.runtime());
        tree_.trackers().imageLoads().dispatch(
            [this](uint32_t handle, const std::string &json) { script_.runtime()->dispatchInputEvent(handle, json); });
        routeTick(dt, activity);
        script_.runtime()->notifyLayout(activity.any() || (frame_.renderer() && frame_.needsRedraw()));
        frame_.advanceGifs(tree_.trackers().gifs());
        frame_.advanceCaret(tree_.trackers().caretBlink());
        if (tree_.takeRedrawRequest()) frame_.requestRedraw();
        frame_.prepare(tree_.root(), tree_.trackers().svgRasters());
    }

    void HostImpl::routeTick(float dt, const FrameActivity &activity) {
        InputRouter *router = input_.router();
        if (!router) return;

        router->setTreeRoot(tree_.root());
        if (activity.layoutDirty || activity.animActive) router->invalidateGeometry();
        else if (activity.scrollActive) router->invalidateHover();

        router->tick(dt, static_cast<float>(info_.logicalWidth), static_cast<float>(info_.logicalHeight));
        if (router->takeVisualDirty()) frame_.requestRedraw();

        if (tree_.layout().isDirty()) frame_.requestRedraw();
    }

    void HostImpl::renderFrame(int swW, int swH) {
        frame_.renderFrame(tree_.root(), open_, swW, swH);
    }

    void HostImpl::renderInto(void *commandBuffer, void *colorTarget, int swW, int swH) {
        frame_.renderInto(tree_.root(), open_, commandBuffer, colorTarget, swW, swH);
    }

    float HostImpl::nextDeadlineSeconds() const {
        constexpr float kHotReloadPollSeconds = 0.25f;
        if (!initialized_ || reload_.pending()) return 0.0f;

        if (frame_.renderer() && frame_.needsRedraw()) return 0.0f;

        float seconds = kNoDeadlineSeconds;
        if (open_ && script_.runtime()) {
            if (frame_.animActive() || frame_.scrollActive() || !pushedEvents_.empty()) return 0.0f;
            const double now = nowMs();
            seconds = std::min(
                {script_.runtime()->nextDeadlineSeconds(), tree_.trackers().gifs().secondsUntilNextFrame(now),
                 tree_.trackers().caretBlink().secondsUntilNextToggle(now)});
        }

        if (info_.enableHotReload) seconds = std::min(seconds, kHotReloadPollSeconds);

        return seconds;
    }
}
