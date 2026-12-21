#ifndef CREACT_BENCH_STATS_H
#define CREACT_BENCH_STATS_H

#include <vector>

namespace creact::bench {
    struct Summary {
        double median = 0.0;
        double p95 = 0.0;
    };

    double percentile(std::vector<double> samples, double fraction);

    Summary summarize(const std::vector<double> &samples);
}

#endif
