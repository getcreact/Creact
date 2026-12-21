#include "render/style/filter_chain.h"

#include "core/ascii.h"
#include "diagnostics/log.h"
#include "render/style/css_parts.h"
#include "render/style/length_percentage.h"

#include <cmath>
#include <optional>
#include <string>

namespace creact {
    namespace {
        bool addDropShadow(std::string_view args, ShadowSpec *out) {
            if (out->present) {
                diag::warnOnce("filter-drop-shadows", "creact: filter: only the last drop-shadow() of a chain is "
                                                      "drawn");
            }

            const std::optional<ShadowSpec> shadow = parseShadow(args);
            if (!shadow) return false;

            *out = *shadow;

            return true;
        }

        bool addBlur(std::string_view args, float *blurSq) {
            const std::string_view a = trimAscii(args);
            if (a.empty()) return true;

            const std::optional<LengthPercentage> len = parseLengthPercentage(a);
            if (!len || len->percent != 0.0f || len->px < 0.0f) return false;

            *blurSq += len->px * len->px;

            return true;
        }

        bool addColorFunction(std::string_view name, std::string_view args, ColorMatrix *acc) {
            const std::optional<ColorMatrix> m = filterColorMatrix(name, args);
            if (!m) return false;

            *acc = composeColorMatrices(*acc, *m);

            return true;
        }

        bool addFunction(const CssFunction &fn, FilterChain *out, float *blurSq) {
            const std::string name = asciiLowered(std::string(fn.name));
            if (name == "drop-shadow") return addDropShadow(fn.args, &out->dropShadow);

            out->filtersShadow = out->dropShadow.present;
            if (name == "blur") return addBlur(fn.args, blurSq);

            return addColorFunction(name, fn.args, &out->filter.matrix);
        }
    }

    bool parseFilterChain(std::string_view value, FilterChain *out) {
        *out = FilterChain{};
        if (trimAscii(value).empty() || cssIs(value, "none")) return true;

        bool ok = true;
        float blurSq = 0.0f;
        for (std::string_view part: cssSplitTop(value)) {
            const std::optional<CssFunction> fn = cssFunction(part);
            ok = fn && addFunction(*fn, out, &blurSq) && ok;
        }

        FilterSpec &filter = out->filter;
        filter.blur = std::sqrt(blurSq);
        filter.hasMatrix = !isIdentityColorMatrix(filter.matrix);
        if (!filter.hasMatrix) filter.matrix = kIdentityColorMatrix;

        return ok;
    }

    bool parseFilterList(std::string_view value, FilterSpec *out) {
        FilterChain chain;
        const bool ok = parseFilterChain(value, &chain);
        *out = chain.filter;

        return ok;
    }
}
