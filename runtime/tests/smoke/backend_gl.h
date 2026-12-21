#ifndef CREACT_SMOKE_BACKEND_GL_H
#define CREACT_SMOKE_BACKEND_GL_H

#include "backend_types.h"

#include <string>

namespace creact::smoke {
    bool glAvailable(const SmokeBackend &, std::string *why);

    bool glCreateWindow(const SmokeBackend &, BackendContext &ctx, const char *title, int w, int h);

    bool glAttach(const SmokeBackend &, BackendContext &ctx);

    bool glBeginFrame(const SmokeBackend &, BackendContext &ctx, FrameContext &frame);

    void glEndFrame(const SmokeBackend &, BackendContext &ctx, FrameContext &);

    void glDestroy(const SmokeBackend &, BackendContext &ctx);
}

#endif
