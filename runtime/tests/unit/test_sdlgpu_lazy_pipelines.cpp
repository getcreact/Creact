#include <doctest/doctest.h>

#include "engine_test_support.h"
#include "headless_gpu_device.h"
#include "skipped_cases.h"

#include "assets/asset_names.h"
#include "render/backend/sdlgpu/shader_loader.h"
#include "render/backend/sdlgpu/surface_pipelines.h"

#include <filesystem>
#include <string>

#ifndef CREACT_SHADERS_BUILD_DIR
#define CREACT_SHADERS_BUILD_DIR ""
#endif

namespace creact::test {
    namespace {
        constexpr uint32_t kTargetFormat = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;

        std::string compiledAssetsRoot(SDL_GPUDevice *device) {
            const std::filesystem::path shaders(CREACT_SHADERS_BUILD_DIR);
            const char *extension = shaderBlobExtension(device);
            if (!extension || shaders.filename() != asset_names::kShadersDir) return std::string();

            std::error_code ec;
            const bool built = std::filesystem::exists(shaders / (std::string("box.vert.") + extension), ec);

            return built ? shaders.parent_path().string() : std::string();
        }

        PipelineSource sourceAt(SDL_GPUDevice *device, const std::string &root) {
            return PipelineSource{device, kTargetFormat, root.c_str(), nullptr};
        }

        bool uploadOneText(SDL_GPUDevice *device, InstancedPipeline &pipeline) {
            SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
            if (!cmd) return false;

            const TextInstance instance{};
            pipeline.uploadInstances(cmd, &instance, 1);

            return SDL_SubmitGPUCommandBuffer(cmd);
        }
    }

#define REQUIRE_GPU(gpu) \
    HeadlessGpuDevice gpu; \
    if (!gpu.device()) CREACT_SKIP_CASE(Other, "no SDL GPU device available")

#define REQUIRE_COMPILED_SHADERS(root, gpu) \
    const std::string root = compiledAssetsRoot(gpu.device()); \
    if (root.empty()) CREACT_SKIP_CASE(Other, "no compiled shaders for this GPU's blob format")

    TEST_CASE("SDL GPU pipelines: a wrong assets root still fails creation and names the missing shaders") {
        REQUIRE_GPU(gpu);
        LogCapture log;
        SurfacePipelines pipes;
        std::string error;

        CHECK_FALSE(pipes.create(sourceAt(gpu.device(), "creact-no-such-assets-root"), &error));
        CHECK(error == "BoxPipeline init failed");
        CHECK(log.contains("host is not created"));
        CHECK(log.contains("box.vert."));
    }

    TEST_CASE("SDL GPU pipelines: the box pipeline is built at creation, text and image on first use") {
        REQUIRE_GPU(gpu);
        REQUIRE_COMPILED_SHADERS(root, gpu);
        SurfacePipelines pipes;
        REQUIRE(pipes.create(sourceAt(gpu.device(), root), nullptr));
        CHECK(pipes.box.ready());
        CHECK(pipes.text.available());
        CHECK_FALSE(pipes.text.ready());
        CHECK(pipes.image.available());
        CHECK_FALSE(pipes.image.ready());

        CHECK(uploadOneText(gpu.device(), pipes.text));
        CHECK(pipes.text.ready());
        CHECK_FALSE(pipes.image.ready());
        pipes.release();
    }

    TEST_CASE("SDL GPU pipelines: shadow pipelines are built on the first frame that needs them") {
        REQUIRE_GPU(gpu);
        REQUIRE_COMPILED_SHADERS(root, gpu);
        LogCapture log;
        SurfacePipelines pipes;
        REQUIRE(pipes.create(sourceAt(gpu.device(), root), nullptr));
        CHECK_FALSE(log.contains("no blur pipeline"));
        CHECK(pipes.blur.available());
        CHECK_FALSE(pipes.blur.ready());

        CHECK(pipes.ensureShadowsReady(true, false));
        CHECK(pipes.blur.ready());
        CHECK(pipes.textShadow.ready());
        CHECK_FALSE(pipes.imageShadow.ready());
        pipes.release();
    }

    TEST_CASE("SDL GPU pipelines: the effect pipeline is built on first use") {
        REQUIRE_GPU(gpu);
        REQUIRE_COMPILED_SHADERS(root, gpu);
        SurfacePipelines pipes;
        REQUIRE(pipes.create(sourceAt(gpu.device(), root), nullptr));
        CHECK(pipes.effects.available());
        CHECK_FALSE(pipes.effects.ready());

        CHECK(pipes.effectsReady());
        CHECK(pipes.effects.ready());
        pipes.release();
    }
}
