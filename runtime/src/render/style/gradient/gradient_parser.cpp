#include "render/style/gradient/gradient_parser.h"

#include "core/ascii.h"
#include "diagnostics/log.h"
#include "render/style/css_parts.h"
#include "render/style/css_scan.h"
#include "render/style/gradient/gradient_prefix.h"
#include "render/style/gradient/gradient_stops.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace creact {
    namespace {
        bool endsChunk(char ch, int depth) {
            return depth == 0 && (ch == ')' || ch == ',');
        }

        std::string_view readChunk(CssScanner &c) {
            c.skipWS();
            const char *start = c.p;
            int depth = 0;
            for (; !c.eof() && !endsChunk(*c.p, depth); ++c.p) {
                if (*c.p == '(') ++depth;
                else if (*c.p == ')') --depth;
            }

            return trimAscii({start, static_cast<size_t>(c.p - start)});
        }

        std::optional<std::vector<std::string_view>> readArguments(CssScanner &c) {
            if (!c.eat('(')) return std::nullopt;

            std::vector<std::string_view> chunks;
            do {
                const std::string_view chunk = readChunk(c);
                if (chunk.empty()) return std::nullopt;

                chunks.push_back(chunk);
            } while (c.eat(','));

            if (!c.eat(')')) return std::nullopt;

            return chunks;
        }

        std::optional<GradientMode> readMode(CssScanner &c) {
            if (c.matchI("linear-gradient")) return GradientMode::Linear;

            if (c.matchI("radial-gradient")) return GradientMode::Radial;

            if (c.matchI("conic-gradient")) return GradientMode::Conic;

            return std::nullopt;
        }

        GradientSpec defaultSpecFor(GradientMode mode, bool repeating) {
            const bool linear = mode == GradientMode::Linear;
            GradientSpec spec;
            spec.mode = mode;
            spec.repeating = repeating;
            spec.angleDeg = linear ? 180.0f : 0.0f;

            return spec;
        }

        bool anyPxOffset(const std::vector<GradientStop> &stops) {
            return std::ranges::any_of(stops, [](const GradientStop &s) { return s.offsetPx != 0.0f; });
        }

        void fitStopCount(std::vector<GradientStop> &stops, bool pxOffsets) {
            if (stops.size() <= kMaxGradientStops) return;

            if (pxOffsets) {
                CREACT_LOG_WARN("creact: gradient with %zu color stops at px offsets keeps the first %zu", stops.size(),
                                kMaxGradientStops);
                stops.resize(kMaxGradientStops);

                return;
            }

            CREACT_LOG_WARN("creact: gradient with %zu color stops resampled to %zu", stops.size(), kMaxGradientStops);
            resolveStopOffsets(stops);
            std::array<GradientStop, kMaxGradientStops> fitted;
            resampleStops(stops, fitted);
            stops.assign(fitted.begin(), fitted.end());
        }

        void storeStops(std::vector<GradientStop> &stops, GradientSpec &spec) {
            const bool pxOffsets = anyPxOffset(stops);
            fitStopCount(stops, pxOffsets);
            if (!pxOffsets) resolveStopOffsets(stops);

            spec.stopCount = uint8_t(stops.size());
            for (size_t i = 0; i < stops.size(); ++i) {
                spec.stops[i] = stops[i].color;
                spec.offsets[i] = stops[i].offset;
                spec.offsetPx[i] = stops[i].offsetPx;
                spec.hasOffset[i] = stops[i].hasOffset;
            }
        }

        bool isColorStopList(std::string_view chunk, bool angular) {
            std::vector<GradientStop> ignored;

            return parseGradientStops(chunk, angular, ignored);
        }

        bool readStops(std::span<const std::string_view> chunks, bool angular, std::vector<GradientStop> &stops) {
            for (std::string_view chunk: chunks) {
                if (!parseGradientStops(chunk, angular, stops)) return false;
            }

            return stops.size() >= 2;
        }
    }

    std::optional<GradientSpec> parseGradient(std::string_view s, std::string_view *rest) {
        CssScanner c(s);
        const bool repeating = c.matchI("repeating-");
        const std::optional<GradientMode> mode = readMode(c);
        if (!mode) return std::nullopt;

        const std::optional<std::vector<std::string_view>> chunks = readArguments(c);
        if (!chunks) return std::nullopt;

        GradientSpec spec = defaultSpecFor(*mode, repeating);
        const bool angular = *mode == GradientMode::Conic;
        std::span<const std::string_view> stopChunks = *chunks;
        if (!isColorStopList(stopChunks.front(), angular)) {
            if (!applyGradientPrefix(stopChunks.front(), spec)) return std::nullopt;

            stopChunks = stopChunks.subspan(1);
        }

        std::vector<GradientStop> stops;
        if (!readStops(stopChunks, angular, stops)) return std::nullopt;

        storeStops(stops, spec);
        if (rest) *rest = trimAscii(s.substr(c.offset()));

        return spec;
    }
}
