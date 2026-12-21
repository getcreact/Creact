#include "render/style/shadow_parser.h"

#include "diagnostics/log.h"
#include "render/style/color.h"
#include "render/style/css_scan.h"
#include "render/style/length_percentage.h"

#include <optional>

namespace creact {
    namespace {
        constexpr size_t kMaxShadowLengths = 4;

        struct ShadowTokens {
            float lengths[kMaxShadowLengths] = {0, 0, 0, 0};
            size_t lengthCount = 0;
            std::optional<Color> color;
            bool inset = false;
        };

        std::optional<ShadowSpec> fail(std::string *error, const char *message) {
            if (error) *error = message;

            return std::nullopt;
        }

        std::optional<float> pxLength(std::string_view token) {
            const std::optional<LengthPercentage> length = parseLengthPercentage(token);
            if (!length || length->percent != 0.0f) return std::nullopt;

            return length->px;
        }

        bool absorbInset(ShadowTokens &t) {
            if (t.inset) return false;

            t.inset = true;

            return true;
        }

        bool absorbLength(std::string_view token, ShadowTokens &t) {
            const std::optional<float> length = t.lengthCount < kMaxShadowLengths ? pxLength(token) : std::nullopt;
            if (!length) return false;

            t.lengths[t.lengthCount++] = *length;

            return true;
        }

        bool absorbColor(std::string_view token, ShadowTokens &t) {
            if (t.color) return false;

            t.color = Color::parseCSS(token);

            return t.color.has_value();
        }

        bool absorbToken(std::string_view token, ShadowTokens &t) {
            if (cssIEquals(token, "inset")) return absorbInset(t);

            return absorbLength(token, t) || absorbColor(token, t);
        }

        ShadowSpec toShadowSpec(const ShadowTokens &t) {
            const Color color = t.color.value_or(Color{0, 0, 0, 1});
            ShadowSpec spec;
            spec.inset = t.inset;
            spec.offsetX = t.lengths[0];
            spec.offsetY = t.lengths[1];
            spec.blur = t.lengths[2];
            spec.spread = t.lengths[3];
            spec.r = color.r * color.a;
            spec.g = color.g * color.a;
            spec.b = color.b * color.a;
            spec.a = color.a;
            spec.present = true;

            return spec;
        }

        std::optional<ShadowSpec> parseSegment(std::string_view segment, std::string *error) {
            CssScanner scanner(segment);
            ShadowTokens tokens;
            bool sawToken = false;
            CssToken token;
            while (scanner.nextToken(&token)) {
                sawToken = true;
                if (!absorbToken({token.begin, token.size()}, tokens)) return fail(error, "unrecognised shadow token");
            }

            if (!sawToken) return fail(error, "empty shadow");

            if (tokens.lengthCount < 2) return fail(error, "shadow needs at least <offset-x> <offset-y>");

            if (tokens.lengths[2] < 0.0f) return fail(error, "shadow blur is negative");

            return toShadowSpec(tokens);
        }

        std::string_view untilTopComma(std::string_view text) {
            const char *end = text.data() + text.size();

            return {text.data(), size_t(cssFindTopComma(text.data(), end) - text.data())};
        }
    }

    std::optional<ShadowSpec> parseShadow(std::string_view s, std::string *error) {
        return parseSegment(untilTopComma(s), error);
    }

    size_t parseShadowList(std::string_view s, std::span<ShadowSpec> out) {
        if (out.empty() || cssIEquals(trimAscii(s), "none")) return 0;

        size_t written = 0;
        std::string_view rest = s;
        while (!rest.empty() && written < out.size()) {
            const std::string_view segment = untilTopComma(rest);
            std::string error;
            if (const std::optional<ShadowSpec> spec = parseSegment(segment, &error)) {
                out[written++] = *spec;
            } else {
                CREACT_LOG_WARN("shadow_parser: %s", error.c_str());
            }

            rest.remove_prefix(segment.size() == rest.size() ? rest.size() : segment.size() + 1);
        }

        if (!rest.empty()) {
            CREACT_LOG_WARN("shadow_parser: more than %zu shadows, the rest are dropped", out.size());
        }

        return written;
    }
}
