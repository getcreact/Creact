#ifndef CREACT_RENDER_BACKEND_SDLGPU_LAZY_PIPELINE_STATE_H
#define CREACT_RENDER_BACKEND_SDLGPU_LAZY_PIPELINE_STATE_H

#include <cstdint>

namespace creact {
    class LazyPipelineState {
    public:
        void shadersLoaded(bool loaded) { stage_ = loaded ? Stage::ShadersLoaded : Stage::Off; }

        bool available() const { return stage_ == Stage::ShadersLoaded || stage_ == Stage::Built; }

        bool built() const { return stage_ == Stage::Built; }

        template<class Build>
        bool ensureBuilt(Build &&build) {
            if (stage_ == Stage::ShadersLoaded) stage_ = build() ? Stage::Built : Stage::Failed;

            return built();
        }

        void reset() { stage_ = Stage::Off; }

    private:
        enum class Stage : uint8_t { Off, ShadersLoaded, Built, Failed };

        Stage stage_ = Stage::Off;
    };
}

#endif
