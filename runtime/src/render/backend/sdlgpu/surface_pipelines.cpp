#include "render/backend/sdlgpu/surface_pipelines.h"

#include "render/backend/sdlgpu/pipeline_state.h"
#include "render/backend/sdlgpu/shader_loader.h"

#include <SDL3/SDL.h>

namespace creact {
    namespace {
        const char *firstMissing(const PipelineStatus &status) {
            if (!status.box) return "BoxPipeline";

            if (!status.text) return "TextPipeline";

            return status.image ? nullptr : "ImagePipeline";
        }

        bool fail(std::string *error, const std::string &message) {
            if (error) *error = message;

            return false;
        }
    }

    bool SurfacePipelines::create(const PipelineSource &source, std::string *error) {
        release();
        device = source.device;
        const PipelineStatus status = loadShaders(source);
        reportPipelineStatus(shaderBlobExtension(device), source.assetsRoot, status);
        if (const char *missing = firstMissing(status)) {
            release();

            return fail(error, std::string(missing) + " init failed");
        }

        if (!box.ensureBuilt()) {
            release();

            return fail(error, "BoxPipeline init failed");
        }

        imageSampler = createLinearClampSampler(device);
        if (!imageSampler) {
            release();

            return fail(error, std::string("image sampler creation failed: ") + SDL_GetError());
        }

        layers.attach(device, source.targetFormat);

        return true;
    }

    PipelineStatus SurfacePipelines::loadShaders(const PipelineSource &source) {
        PipelineStatus status;
        status.box = box.init(source);
        status.text = text.init(source);
        status.image = image.init(source);
        status.blur = loadShadowShaders(source);
        status.effects = effects.init(source);

        return status;
    }

    bool SurfacePipelines::loadShadowShaders(const PipelineSource &source) {
        if (!blur.init(source)) return false;

        PipelineSource offscreen = source;
        offscreen.targetFormat = BlurPipeline::kTargetFormat;

        return textShadow.init(offscreen) && imageShadow.init(offscreen);
    }

    void SurfacePipelines::release() {
        box.shutdown();
        text.shutdown();
        textShadow.shutdown();
        image.shutdown();
        imageShadow.shutdown();
        blur.shutdown();
        effects.shutdown();
        layers.release();
        if (device && imageSampler) SDL_ReleaseGPUSampler(device, imageSampler);

        imageSampler = nullptr;
    }

    bool SurfacePipelines::ensureShadowsReady(bool textShadows, bool imageShadows) {
        return blur.ensureBuilt() && (!textShadows || textShadow.ensureBuilt()) &&
               (!imageShadows || imageShadow.ensureBuilt());
    }
}
