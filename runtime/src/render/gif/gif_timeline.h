#ifndef CREACT_RENDER_GIF_GIF_TIMELINE_H
#define CREACT_RENDER_GIF_GIF_TIMELINE_H

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace creact {
    struct GifTimelineStop {
        size_t frame = 0;
        uint32_t loop = 0;
        double untilMs = std::numeric_limits<double>::infinity();

        bool final() const { return untilMs == std::numeric_limits<double>::infinity(); }
    };

    class GifTimeline {
    public:
        GifTimeline() = default;

        GifTimeline(const std::vector<uint32_t> &delaysMs, uint32_t plays);

        GifTimelineStop at(double elapsedMs) const;

        double startOf(size_t frame, uint32_t loop) const;

        double loopMs() const { return ends_.empty() ? 0.0 : ends_.back(); }

        size_t frameCount() const { return ends_.size(); }

    private:
        std::vector<double> ends_;
        uint32_t plays_ = 0;
    };
}

#endif
