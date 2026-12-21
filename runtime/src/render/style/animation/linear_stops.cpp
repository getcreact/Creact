#include "render/style/animation/linear_stops.h"

#include "render/style/css_scan.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        struct RawStop {
            double output = 0;
            std::optional<double> input;
        };

        struct StopInputs {
            std::optional<double> start;
            std::optional<double> end;
        };

        std::optional<double> parsePercentage(CssScanner &c) {
            const char *save = c.p;
            double v = 0;
            if (c.parseNumber(&v) && !c.eof() && *c.p == '%') {
                ++c.p;

                return v / 100.0;
            }

            c.p = save;

            return std::nullopt;
        }

        StopInputs parseStopInputs(CssScanner &c) {
            StopInputs inputs;
            inputs.start = parsePercentage(c);
            if (inputs.start) inputs.end = parsePercentage(c);

            return inputs;
        }

        bool parseRawStop(CssScanner &c, std::vector<RawStop> &stops) {
            StopInputs inputs = parseStopInputs(c);
            double output = 0;
            if (!c.parseNumber(&output)) return false;

            if (!inputs.start) inputs = parseStopInputs(c);

            stops.push_back({output, inputs.start});
            if (inputs.end) stops.push_back({output, inputs.end});

            return true;
        }

        std::optional<std::vector<RawStop>> parseRawStops(CssScanner &c) {
            std::vector<RawStop> stops;
            do {
                if (!parseRawStop(c, stops)) return std::nullopt;
            } while (c.eat(','));

            if (!c.eat(')')) return std::nullopt;

            return stops;
        }

        void fillEndInputs(std::vector<RawStop> &raw) {
            raw.front().input = raw.front().input.value_or(0.0);
            if (!raw.back().input) raw.back().input = std::max(1.0, *raw.front().input);
        }

        void clampInputsMonotonic(std::vector<RawStop> &raw) {
            double largest = *raw.front().input;
            for (RawStop &s: raw) {
                if (!s.input) continue;

                largest = std::max(*s.input, largest);
                s.input = largest;
            }
        }

        size_t nextWithInput(const std::vector<RawStop> &raw, size_t i) {
            while (!raw[i].input) ++i;

            return i;
        }

        void spreadMissingInputs(std::vector<RawStop> &raw) {
            for (size_t i = 1; i < raw.size(); ++i) {
                if (raw[i].input) continue;

                const size_t j = nextWithInput(raw, i);
                const double from = *raw[i - 1].input;
                const double to = *raw[j].input;
                const double gaps = double(j - i + 1);
                for (size_t k = i; k < j; ++k) raw[k].input = from + (to - from) * double(k - i + 1) / gaps;
            }
        }

        std::vector<LinearStop> normalizedStops(std::vector<RawStop> raw) {
            fillEndInputs(raw);
            clampInputsMonotonic(raw);
            spreadMissingInputs(raw);

            std::vector<LinearStop> stops;
            stops.reserve(raw.size());
            for (const RawStop &s: raw) stops.push_back({*s.input, s.output});

            return stops;
        }
    }

    std::optional<std::vector<LinearStop>> parseLinearStops(CssScanner &c) {
        std::optional<std::vector<RawStop>> raw = parseRawStops(c);
        if (!raw || raw->size() < 2) return std::nullopt;

        return normalizedStops(std::move(*raw));
    }
}
