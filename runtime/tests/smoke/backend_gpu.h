#ifndef CREACT_SMOKE_BACKEND_GPU_H
#define CREACT_SMOKE_BACKEND_GPU_H

#include "backend_types.h"

#include <string>

namespace creact::smoke {
    bool gpuAvailable(const SmokeBackend &b, std::string *why);

    bool gpuCreateWindow(const SmokeBackend &, BackendContext &ctx, const char *title, int w, int h);

    bool gpuAttach(const SmokeBackend &b, BackendContext &ctx);

    bool gpuBeginFrame(const SmokeBackend &, BackendContext &ctx, FrameContext &frame);

    void gpuEndFrame(const SmokeBackend &, BackendContext &, FrameContext &frame);

    void gpuDestroy(const SmokeBackend &, BackendContext &ctx);
}

#endif
