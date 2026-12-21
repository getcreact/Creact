#include <doctest/doctest.h>

#include "render/backend/renderer.h"
#include "render/primitive_node.h"

#include <memory>
#include <string>

namespace creact::test {
    namespace {
        struct ProbeBackend final : IRendererBackend {
            static inline int created = 0;
            static inline std::string assetsRoot;

            bool init(std::string *) override { return true; }

            void shutdown() override {}

            void invalidateTexture(const std::string &) override {}

            void resize(int, int, float) override {}

            void prepare(PrimitiveNode *, int, int) override {}

            bool submit(PrimitiveNode *, const FrameTarget &target) override { return target.colorTarget != nullptr; }

            void surfaceLost() override {}

            bool surfaceRestored(void *, std::string *) override { return true; }

            bool wantsAnotherFrame() const override { return false; }

            void setSystemFontFamilies(const SystemFontFamilies &) override {}

            MeasureGlyphSource *measureGlyphs() override { return nullptr; }

            const char *entryPointMismatch(const FrameTarget &target, bool) const override {
                return target.colorTarget ? nullptr : "probe: pass a color target";
            }
        };

        std::unique_ptr<IRendererBackend> createProbe(RendererOptions opts) {
            ++ProbeBackend::created;
            ProbeBackend::assetsRoot = opts.assetsRoot;

            return std::make_unique<ProbeBackend>();
        }

        Renderer::Options externalOptions() {
            Renderer::Options opts;
            opts.backend = Renderer::Backend::External;
            opts.assetsRoot = "romfs:/";

            return opts;
        }

        struct RegistrationScope {
            explicit RegistrationScope(RendererBackendFactory factory) { registerExternalRendererBackend(factory); }

            ~RegistrationScope() { registerExternalRendererBackend(nullptr); }
        };
    }

    TEST_CASE("external backend: asking for one with none registered fails init with a reason") {
        RegistrationScope none(nullptr);
        Renderer renderer(externalOptions());

        std::string error;
        CHECK(renderer.activeBackend() == Renderer::Backend::External);
        CHECK_FALSE(renderer.init(&error));
        CHECK(error.find("no external renderer backend is registered") != std::string::npos);
    }

    TEST_CASE("external backend: a registered backend is built from the renderer options") {
        RegistrationScope probe(createProbe);
        ProbeBackend::created = 0;
        Renderer renderer(externalOptions());

        std::string error;
        CHECK(renderer.init(&error));
        CHECK(ProbeBackend::created == 1);
        CHECK(ProbeBackend::assetsRoot == "romfs:/");

        PrimitiveNode root;
        int colorTarget = 0;
        CHECK(renderer.renderInto(&root, nullptr, &colorTarget, 1280, 720));
        CHECK_FALSE(renderer.renderFrame(&root, 1280, 720));
    }

    TEST_CASE("external backend: the backend decides which render call is the wrong one") {
        RegistrationScope probe(createProbe);
        Renderer renderer(externalOptions());

        int colorTarget = 0;
        CHECK(std::string(renderer.entryPointMismatch(nullptr, nullptr)) == "probe: pass a color target");
        CHECK(renderer.entryPointMismatch(nullptr, &colorTarget) == nullptr);
    }

#if defined(CREACT_BACKEND_SDL3GPU) || defined(CREACT_BACKEND_OPENGL)

    TEST_CASE("external backend: a registered backend is not used unless asked for") {
        RegistrationScope probe(createProbe);
        ProbeBackend::created = 0;

        Renderer::Options opts;
        Renderer renderer(opts);

        CHECK(ProbeBackend::created == 0);
        CHECK(renderer.activeBackend() != Renderer::Backend::External);
    }

#endif
}
