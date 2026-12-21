#include "render/backend/renderer.h"

#include <utility>

namespace creact {
    namespace {
#if defined(CREACT_BACKEND_OPENGL) || defined(CREACT_BACKEND_SDL3GPU)
        constexpr bool kHasBuiltinBackend = true;
#else
        constexpr bool kHasBuiltinBackend = false;
#endif

        bool wantsExternalBackend(const Renderer::Options &opts) {
            return opts.backend == Renderer::Backend::External || !kHasBuiltinBackend;
        }

        std::unique_ptr<IRendererBackend> createExternalBackend(RendererOptions opts) {
            const RendererBackendFactory factory = externalRendererBackend();
            if (!factory) return nullptr;

            return factory(std::move(opts));
        }

        std::unique_ptr<IRendererBackend> createBuiltinBackend([[maybe_unused]] const Renderer::Options &opts,
                                                               [[maybe_unused]] RendererOptions rendererOpts) {
#if defined(CREACT_BACKEND_OPENGL) && defined(CREACT_BACKEND_SDL3GPU)
            if (opts.backend == Renderer::Backend::OpenGL) {
                return createRendererGL(std::move(rendererOpts));
            }

            return createRendererSDL3(std::move(rendererOpts));
#elif defined(CREACT_BACKEND_OPENGL)
            return createRendererGL(std::move(rendererOpts));
#elif defined(CREACT_BACKEND_SDL3GPU)
            return createRendererSDL3(std::move(rendererOpts));
#else
            return nullptr;
#endif
        }

        std::unique_ptr<IRendererBackend> createBackend(const Renderer::Options &opts) {
            RendererOptions rendererOpts = opts;
            if (wantsExternalBackend(opts)) return createExternalBackend(std::move(rendererOpts));

            return createBuiltinBackend(opts, std::move(rendererOpts));
        }

        Renderer::Backend resolveBuiltinBackendKind([[maybe_unused]] const Renderer::Options &opts) {
#if defined(CREACT_BACKEND_OPENGL) && defined(CREACT_BACKEND_SDL3GPU)
            if (opts.backend == Renderer::Backend::OpenGL) return Renderer::Backend::OpenGL;

            return Renderer::Backend::SDL3GPU;
#elif defined(CREACT_BACKEND_OPENGL)
            return Renderer::Backend::OpenGL;
#elif defined(CREACT_BACKEND_SDL3GPU)
            return Renderer::Backend::SDL3GPU;
#else
            return Renderer::Backend::Auto;
#endif
        }

        Renderer::Backend resolveBackendKind(const Renderer::Options &opts) {
            if (wantsExternalBackend(opts)) return Renderer::Backend::External;

            return resolveBuiltinBackendKind(opts);
        }
    }

    Renderer::Renderer(Options opts)
        : backend_(createBackend(opts)),
          backendKind_(resolveBackendKind(opts)),
          adoptedDevice_(opts.nativeDevice != nullptr) {
    }

    Renderer::~Renderer() = default;

    bool Renderer::init(std::string *error) {
        if (!backend_ && backendKind_ == Backend::External) {
            if (error) {
                *error = "creact: no external renderer backend is registered. Register one with "
                         "registerExternalRendererBackend() before creating the host.";
            }

            return false;
        }

        return backend_ && backend_->init(error);
    }

    void Renderer::shutdown() {
        if (backend_) backend_->shutdown();
    }

    void Renderer::invalidateTexture(const std::string &asset) {
        if (backend_) backend_->invalidateTexture(asset);
    }

    void Renderer::resize(int logicalWidth, int logicalHeight, float deviceScale) {
        if (backend_) backend_->resize(logicalWidth, logicalHeight, deviceScale);
    }

    void Renderer::prepare(PrimitiveNode *root, int framebufferW, int framebufferH) {
        if (backend_) backend_->prepare(root, framebufferW, framebufferH);
    }

    bool Renderer::renderFrame(PrimitiveNode *root, int framebufferW, int framebufferH) {
        if (!backend_) return false;

        FrameTarget target;
        target.width = framebufferW;
        target.height = framebufferH;

        return backend_->submit(root, target);
    }

    bool Renderer::renderInto(PrimitiveNode *root, void *commandBuffer, void *colorTarget, int framebufferW,
                              int framebufferH) {
        if (!backend_) return false;

        FrameTarget target;
        target.commandBuffer = commandBuffer;
        target.colorTarget = colorTarget;
        target.width = framebufferW;
        target.height = framebufferH;

        return backend_->submit(root, target);
    }

    bool Renderer::wantsAnotherFrame() const {
        return backend_ && backend_->wantsAnotherFrame();
    }

    void Renderer::setSystemFontFamilies(const SystemFontFamilies &families) {
        if (backend_) backend_->setSystemFontFamilies(families);
    }

    MeasureGlyphSource *Renderer::measureGlyphs() {
        return backend_ ? backend_->measureGlyphs() : nullptr;
    }

    const char *Renderer::entryPointMismatch(void *commandBuffer, void *colorTarget) const {
        if (!backend_) return nullptr;

        switch (backendKind_) {
            case Backend::SDL3GPU:
                if (!commandBuffer || !colorTarget) {
                    return "creact: renderFrame() draws nothing on the SDL3 GPU backend. "
                           "Call renderInto(commandBuffer, colorTarget, w, h) with the "
                           "SDL_GPUCommandBuffer and the swapchain SDL_GPUTexture you acquired "
                           "for this frame (creact_host_render_into from C).";
                }

                return nullptr;
            case Backend::OpenGL:
                if (commandBuffer || colorTarget) {
                    return "creact: renderInto() draws nothing on the OpenGL backend, and the command "
                           "buffer and color target you passed are discarded. Call "
                           "renderFrame(w, h) with the framebuffer size instead "
                           "(creact_host_render_frame from C).";
                }

                return nullptr;
            case Backend::External: {
                FrameTarget target;
                target.commandBuffer = commandBuffer;
                target.colorTarget = colorTarget;

                return backend_->entryPointMismatch(target, adoptedDevice_);
            }
            case Backend::Auto: return nullptr;
        }

        return nullptr;
    }

    void Renderer::surfaceLost() {
        if (backend_) backend_->surfaceLost();
    }

    bool Renderer::surfaceRestored(void *nativeWindow, std::string *error) {
        if (!backend_) {
            if (error) *error = "Renderer::surfaceRestored: no backend";

            return false;
        }

        return backend_->surfaceRestored(nativeWindow, error);
    }
}
