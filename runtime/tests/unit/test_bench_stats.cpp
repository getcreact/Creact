#include <doctest/doctest.h>

#include "stats.h"

#include <vector>

namespace creact::test {
    using namespace creact::bench;

    TEST_CASE("bench stats: the percentile of no samples is zero") {
        CHECK(percentile({}, 0.5) == 0.0);
    }

    TEST_CASE("bench stats: the percentile of one sample is that sample") {
        CHECK(percentile({4.0}, 0.0) == 4.0);
        CHECK(percentile({4.0}, 0.95) == 4.0);
    }

    TEST_CASE("bench stats: the percentile sorts before ranking") {
        CHECK(percentile({9.0, 1.0, 5.0}, 0.0) == 1.0);
        CHECK(percentile({9.0, 1.0, 5.0}, 0.5) == 5.0);
        CHECK(percentile({9.0, 1.0, 5.0}, 1.0) == 9.0);
    }

    TEST_CASE("bench stats: the percentile interpolates between neighbours") {
        CHECK(percentile({1.0, 2.0, 3.0, 4.0}, 0.5) == doctest::Approx(2.5));
        CHECK(percentile({0.0, 10.0}, 0.95) == doctest::Approx(9.5));
    }

    TEST_CASE("bench stats: the percentile clamps the fraction") {
        CHECK(percentile({1.0, 2.0}, -1.0) == 1.0);
        CHECK(percentile({1.0, 2.0}, 2.0) == 2.0);
    }

    TEST_CASE("bench stats: a summary holds the median and the 95th percentile") {
        std::vector<double> samples;
        for (int i = 1; i <= 101; ++i) samples.push_back(double(i));

        const Summary summary = summarize(samples);

        CHECK(summary.median == doctest::Approx(51.0));
        CHECK(summary.p95 == doctest::Approx(96.0));
    }
}
