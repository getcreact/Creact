#include "scene_runner.h"

#include "memory_probe.h"

#include <creact/creact.hpp>
#include <creact/modules/browser_layout.hpp>
#include <creact/modules/svg_raster.hpp>

#include <chrono>
#include <utility>
#include <vector>

namespace creact::bench {
    namespace {
        using Clock = std::chrono::steady_clock;

        constexpr float kTickSeconds = 1.0f / 60.0f;
        constexpr int kMaxBootFrames = 600;
        constexpr int kWheelFramesPerDirection = 90;
        constexpr const char *kBundleFile = "app.bundle.js";

        double msSince(Clock::time_point start, Clock::time_point end = Clock::now()) {
            return std::chrono::duration<double, std::milli>(end - start).count();
        }

        int64_t nodeCount() {
            return gauges()[static_cast<size_t>(Gauge::Nodes)].count;
        }

        int64_t fileBytes(const std::filesystem::path &file) {
            std::error_code ec;
            const auto size = std::filesystem::file_size(file, ec);

            return ec ? 0 : int64_t(size);
        }

        creact::Host::CreateInfo createInfo(const std::filesystem::path &sceneDir, SDL_GPUDevice *device) {
            creact::Host::CreateInfo info;
            info.nativeDevice = device;
            info.logicalWidth = kTargetWidth;
            info.logicalHeight = kTargetHeight;
            info.deviceScale = 1.0f;
            info.assetsRoot = sceneDir.string();
            info.modules = {creact::browserLayout(), creact::svgRaster()};

            return info;
        }

        creact_event wheelEvent(int frame) {
            const bool down = (frame / kWheelFramesPerDirection) % 2 == 0;
            creact_event event{};
            event.type = CREACT_EVENT_SCROLL;
            event.data.scroll.x = kTargetWidth / 2.0f;
            event.data.scroll.y = kTargetHeight / 2.0f;
            event.data.scroll.delta_y = down ? -1.0f : 1.0f;

            return event;
        }

        void feedInput(creact::Host &host, const Scene &scene, int frame) {
            if (scene.input == SceneInput::Wheel) host.handleEvent(wheelEvent(frame));
        }

        std::optional<FrameSample> renderFrame(creact::Host &host, OffscreenGpu &gpu, const Scene &scene, int frame) {
            takeStageTimes();
            const auto start = Clock::now();
            feedInput(host, scene, frame);
            host.tick(kTickSeconds);
            SDL_GPUCommandBuffer *cmd = gpu.beginFrame();
            if (!cmd) return std::nullopt;

            host.renderInto(cmd, gpu.target(), kTargetWidth, kTargetHeight);
            const auto submitStart = Clock::now();
            if (!gpu.submitAndWait(cmd)) return std::nullopt;

            const auto end = Clock::now();

            return frameSample(takeStageTimes(), msSince(submitStart, end), msSince(start, end));
        }

        bool renderUntilContent(creact::Host &host, OffscreenGpu &gpu, const Scene &scene, int64_t nodesBefore) {
            for (int frame = 0; frame < kMaxBootFrames; ++frame) {
                if (!renderFrame(host, gpu, scene, frame)) return false;

                if (nodeCount() > nodesBefore) return true;
            }

            return false;
        }

        bool renderFrames(creact::Host &host, OffscreenGpu &gpu, const Scene &scene, int count,
                          std::vector<FrameSample> &samples) {
            for (int frame = 0; frame < count; ++frame) {
                const std::optional<FrameSample> sample = renderFrame(host, gpu, scene, frame);
                if (!sample) return false;

                samples.push_back(*sample);
            }

            return true;
        }

        std::string failure(const Scene &scene, const std::string &why) {
            return "scene " + std::string(scene.name) + ": " + why;
        }
    }

    MemorySnapshot memorySnapshot() {
        MemorySnapshot snapshot;
        snapshot.gpu = gpuMemory();
        snapshot.process = processMemory();
        snapshot.jsHeap = jsHeap();
        snapshot.gauges = gauges();

        return snapshot;
    }

    std::optional<SceneRun> runScene(OffscreenGpu &gpu, const RunSettings &settings, const Scene &scene,
                                     std::string *error) {
        const std::filesystem::path sceneDir = settings.scenesRoot / scene.name;
        SceneRun run;
        run.startup.bundleBytes = fileBytes(sceneDir / kBundleFile);
        if (run.startup.bundleBytes == 0) {
            if (error) *error = failure(scene, "no " + std::string(kBundleFile) + " under " + sceneDir.string());

            return std::nullopt;
        }

        takeStageTimes();
        const int64_t nodesBefore = nodeCount();
        const auto created = Clock::now();
        creact::Host host(createInfo(sceneDir, gpu.device()));
        run.startup.bundleEvalMs = takeStageTimes()[static_cast<size_t>(Stage::Bundle)];
        if (!host.ok()) {
            if (error) *error = failure(scene, host.lastError() ? host.lastError() : "host failed to start");

            return std::nullopt;
        }

        host.setOpen(true);
        if (!renderUntilContent(host, gpu, scene, nodesBefore)) {
            if (error) *error = failure(scene, "no content after " + std::to_string(kMaxBootFrames) + " frames");

            return std::nullopt;
        }

        run.startup.hostToFirstFrameMs = msSince(created);
        run.startup.processToFirstFrameMs = processUptimeMs();
        run.afterFirstFrame = memorySnapshot();

        std::vector<FrameSample> warmup;
        std::vector<FrameSample> samples;
        if (!renderFrames(host, gpu, scene, settings.warmupFrames, warmup) ||
            !renderFrames(host, gpu, scene, settings.measuredFrames, samples)) {
            if (error) *error = failure(scene, "GPU submit failed");

            return std::nullopt;
        }

        run.result = summarizeScene(std::string(scene.name), samples, memorySnapshot());

        return run;
    }
}
