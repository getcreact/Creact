#ifndef CREACT_RENDER_BACKEND_SDLGPU_SURFACE_PIPELINES_H
#define CREACT_RENDER_BACKEND_SDLGPU_SURFACE_PIPELINES_H

#include "render/backend/sdlgpu/layer_targets.h"
#include "render/backend/sdlgpu/pipeline_blur.h"
#include "render/backend/sdlgpu/pipeline_effect.h"
#include "render/backend/sdlgpu/pipeline_instanced.h"
#include "render/backend/sdlgpu/pipeline_report.h"

#include <string>

namespace creact {
    struct SurfacePipelines {
        InstancedPipeline box{kBoxPipelineDesc};
        InstancedPipeline text{kTextPipelineDesc};
        InstancedPipeline textShadow{kTextPipelineDesc};
        InstancedPipeline image{kImagePipelineDesc};
        InstancedPipeline imageShadow{kImageShadowPipelineDesc};
        BlurPipeline blur;
        SdlGpuLayerTargets layers;
        EffectPipeline effects;
        SDL_GPUSampler *imageSampler = nullptr;
        SDL_GPUDevice *device = nullptr;

        bool create(const PipelineSource &source, std::string *error);

        void release();

        bool ensureShadowsReady(bool textShadows, bool imageShadows);

        bool effectsReady() { return effects.ensureBuilt(imageSampler); }

    private:
        PipelineStatus loadShaders(const PipelineSource &source);

        bool loadShadowShaders(const PipelineSource &source);
    };
}

#endif
