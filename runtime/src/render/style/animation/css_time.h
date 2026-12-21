#ifndef CREACT_RENDER_STYLE_ANIMATION_CSS_TIME_H
#define CREACT_RENDER_STYLE_ANIMATION_CSS_TIME_H

#include <algorithm>
#include <string_view>

namespace creact {
    bool isTimeToken(std::string_view s);

    double parseTime(std::string_view s);

    template<class Spec>
    void assignTime(Spec &spec, int index, double ms) {
        if (index == 0) spec.durationMs = std::max(ms, 0.0);
        else if (index == 1) spec.delayMs = ms;
    }
}

#endif
