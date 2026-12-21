#include "layout/yoga/length_units.h"

#include "render/style/css_scan.h"

namespace creact {
    namespace {
        constexpr float kRemPx = 16.0f;
        constexpr float kPxPerInch = 96.0f;

        constexpr CssLengthUnit kUnits[] = {
            {"px", &LengthTerms::px, 1.0f},
            {"%", &LengthTerms::percent, 1.0f},
            {"vw", &LengthTerms::vw, 1.0f},
            {"vh", &LengthTerms::vh, 1.0f},
            {"vmin", &LengthTerms::vmin, 1.0f},
            {"vmax", &LengthTerms::vmax, 1.0f},
            {"dvw", &LengthTerms::vw, 1.0f},
            {"dvh", &LengthTerms::vh, 1.0f},
            {"svw", &LengthTerms::vw, 1.0f},
            {"svh", &LengthTerms::vh, 1.0f},
            {"lvw", &LengthTerms::vw, 1.0f},
            {"lvh", &LengthTerms::vh, 1.0f},
            {"dvmin", &LengthTerms::vmin, 1.0f},
            {"dvmax", &LengthTerms::vmax, 1.0f},
            {"svmin", &LengthTerms::vmin, 1.0f},
            {"svmax", &LengthTerms::vmax, 1.0f},
            {"lvmin", &LengthTerms::vmin, 1.0f},
            {"lvmax", &LengthTerms::vmax, 1.0f},
            {"vi", &LengthTerms::vw, 1.0f},
            {"vb", &LengthTerms::vh, 1.0f},
            {"rem", &LengthTerms::px, kRemPx},
            {"em", &LengthTerms::px, kRemPx},
            {"pt", &LengthTerms::px, kPxPerInch / 72.0f},
            {"pc", &LengthTerms::px, kPxPerInch / 6.0f},
            {"in", &LengthTerms::px, kPxPerInch},
            {"cm", &LengthTerms::px, kPxPerInch / 2.54f},
            {"mm", &LengthTerms::px, kPxPerInch / 25.4f},
            {"q", &LengthTerms::px, kPxPerInch / 101.6f},
        };
    }

    const CssLengthUnit *findLengthUnit(std::string_view name) {
        for (const CssLengthUnit &unit: kUnits) {
            if (cssIEquals(name, unit.name)) return &unit;
        }

        return nullptr;
    }
}
