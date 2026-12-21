#ifndef CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_REPORT_H
#define CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_REPORT_H

namespace creact {
    struct PipelineStatus {
        bool box = false;
        bool text = false;
        bool image = false;
        bool blur = false;
        bool effects = false;
    };

    void reportPipelineStatus(const char *blobExtension, const char *assetsRoot, const PipelineStatus &status);
}

#endif
