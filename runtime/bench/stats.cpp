#include "stats.h"

#include <algorithm>
#include <cmath>

namespace creact::bench {
    double percentile(std::vector<double> samples, double fraction) {
        if (samples.empty()) return 0.0;

        std::sort(samples.begin(), samples.end());
        const double rank = std::clamp(fraction, 0.0, 1.0) * double(samples.size() - 1);
        const size_t below = size_t(std::floor(rank));
        const size_t above = std::min(below + 1, samples.size() - 1);
        const double weight = rank - double(below);

        return samples[below] + (samples[above] - samples[below]) * weight;
    }

    Summary summarize(const std::vector<double> &samples) {
        return Summary{percentile(samples, 0.5), percentile(samples, 0.95)};
    }
}
