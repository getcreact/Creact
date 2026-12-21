#ifndef CREACT_SMOKE_BUNDLE_FILES_H
#define CREACT_SMOKE_BUNDLE_FILES_H

#include <SDL3/SDL.h>

#include <string>

namespace creact::smoke {
    bool bundlePresent(const std::string &assetsRoot);

    bool shaderBlobsPresent(SDL_GPUDevice *device, const std::string &assetsRoot);
}

#endif
