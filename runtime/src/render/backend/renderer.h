#ifndef CREACT_RENDER_BACKEND_RENDERER_H
#define CREACT_RENDER_BACKEND_RENDERER_H

#include "render/backend/text/system_fonts.h"
#include "render/primitive_node.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace creact {
    class IAssetSource;
    class MeasureGlyphSource;

    struct FrameTarget {
        void *commandBuffer = nullptr;
        void *colorTarget = nullptr;
        int width = 0;
        int height = 0;
    };

    struct RendererOptions {
        void *nativeWindow = nullptr;
        void *nativeDevice = nullptr;
        void *nativeQueue = nullptr;
        uint32_t nativeDeviceFlags = 0;
        std::string assetsRoot;
        IAssetSource *assetSource = nullptr;
        std::function<void *(const std::string &)> resolveTexture;
        std::function<uintptr_t(const std::string &)> resolveGLTexture;
        SystemFontFamilies systemFonts;
    };

    class IRendererBackend {
    public:
        virtual ~IRendererBackend() = default;

        virtual bool init(std::string *error) = 0;

        virtual void shutdown() = 0;

        virtual void invalidateTexture(const std::string &asset) = 0;

        virtual void resize(int logicalWidth, int logicalHeight, float deviceScale) = 0;

        virtual void prepare(PrimitiveNode *root, int framebufferW, int framebufferH) = 0;

        virtual bool submit(PrimitiveNode *root, const FrameTarget &target) = 0;

        virtual void surfaceLost() = 0;

        virtual bool surfaceRestored(void *nativeWindow, std::string *error) = 0;

        virtual bool wantsAnotherFrame() const = 0;

        virtual void setSystemFontFamilies(const SystemFontFamilies &families) = 0;

        virtual MeasureGlyphSource *measureGlyphs() = 0;

        virtual const char *entryPointMismatch(const FrameTarget &, bool) const { return nullptr; }
    };

    using RendererBackendFactory = std::unique_ptr<IRendererBackend> (*)(RendererOptions opts);

    void registerExternalRendererBackend(RendererBackendFactory factory);

    RendererBackendFactory externalRendererBackend();

    std::unique_ptr<IRendererBackend> createRendererSDL3(RendererOptions opts);

    std::unique_ptr<IRendererBackend> createRendererGL(RendererOptions opts);

    class Renderer {
    public:
        enum class Backend {
            Auto,
            SDL3GPU,
            OpenGL,
            External,
        };

        struct Options : RendererOptions {
            Backend backend = Backend::Auto;
        };

        explicit Renderer(Options opts);

        ~Renderer();

        Renderer(const Renderer &) = delete;

        Renderer &operator=(const Renderer &) = delete;

        bool init(std::string *error);

        void shutdown();

        void invalidateTexture(const std::string &asset);

        void resize(int logicalWidth, int logicalHeight, float deviceScale);

        void prepare(PrimitiveNode *root, int framebufferW, int framebufferH);

        bool renderFrame(PrimitiveNode *root, int framebufferW, int framebufferH);

        bool renderInto(PrimitiveNode *root, void *commandBuffer, void *colorTarget, int framebufferW,
                        int framebufferH);

        Backend activeBackend() const { return backendKind_; }

        const char *entryPointMismatch(void *commandBuffer, void *colorTarget) const;

        void surfaceLost();

        bool surfaceRestored(void *nativeWindow, std::string *error);

        bool wantsAnotherFrame() const;

        void setSystemFontFamilies(const SystemFontFamilies &families);

        MeasureGlyphSource *measureGlyphs();

    private:
        std::unique_ptr<IRendererBackend> backend_;
        Backend backendKind_ = Backend::Auto;
        bool adoptedDevice_ = false;
    };
}

#endif
