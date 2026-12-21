#include "render/gif/gif_timeline.h"

#include "render/gif/gif_scan.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace creact {
    GifTimeline::GifTimeline(const std::vector<uint32_t> &delaysMs, uint32_t plays) : plays_(plays) {
        ends_.reserve(delaysMs.size());
        double end = 0.0;
        for (const uint32_t delay: delaysMs) {
            end += double(std::max<uint32_t>(delay, 1));
            ends_.push_back(end);
        }
    }

    GifTimelineStop GifTimeline::at(double elapsedMs) const {
        GifTimelineStop stop;
        if (ends_.empty()) return stop;

        const double loop = loopMs();
        const double elapsed = elapsedMs > 0.0 ? elapsedMs : 0.0;
        const double loops = std::floor(elapsed / loop);
        const size_t last = ends_.size() - 1;
        if (plays_ != kGifPlaysForever && loops >= double(plays_)) {
            stop.frame = last;
            stop.loop = plays_ - 1;

            return stop;
        }

        const double within = elapsed - loops * loop;
        const auto it = std::upper_bound(ends_.begin(), ends_.end(), within);
        stop.frame = std::min(static_cast<size_t>(it - ends_.begin()), last);
        stop.loop = static_cast<uint32_t>(std::min(loops, double(std::numeric_limits<uint32_t>::max())));
        const bool finalFrame = plays_ != kGifPlaysForever && stop.loop + 1 >= plays_ && stop.frame == last;
        if (!finalFrame) stop.untilMs = loops * loop + ends_[stop.frame];

        return stop;
    }

    double GifTimeline::startOf(size_t frame, uint32_t loop) const {
        if (ends_.empty()) return 0.0;

        const size_t f = std::min(frame, ends_.size() - 1);

        return double(loop) * loopMs() + (f == 0 ? 0.0 : ends_[f - 1]);
    }
}
