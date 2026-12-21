#include "render/style/gradient/gradient_prefix.h"

#include "render/style/css_angle.h"
#include "render/style/css_parts.h"
#include "render/style/gradient/gradient_direction.h"
#include "render/style/length_percentage.h"
#include "render/style/object_position.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace creact {
    namespace {
        constexpr CssKeyword<RadialSize> kRadialSizes[] = {
            {"closest-side", RadialSize::ClosestSide},
            {"farthest-side", RadialSize::FarthestSide},
            {"closest-corner", RadialSize::ClosestCorner},
            {"farthest-corner", RadialSize::FarthestCorner},
        };

        struct RadialShape {
            std::optional<bool> circle;
            std::optional<RadialSize> size;
            std::array<LengthPercentage, 2> lengths;
            size_t lengthCount = 0;
        };

        bool applyLinearPrefix(std::string_view prefix, GradientSpec &spec) {
            const std::optional<LinearDirection> d = parseLinearDirection(prefix);
            if (!d) return false;

            spec.angleDeg = d->deg;
            spec.cornerX = d->cornerX;
            spec.cornerY = d->cornerY;
            const float r = d->deg * kPi / 180.0f;
            spec.directionX = std::sin(r);
            spec.directionY = -std::cos(r);

            return true;
        }

        bool applyCenter(std::span<const std::string_view> position, GradientSpec &spec) {
            return parseObjectPosition(position, &spec.centerX, &spec.centerY);
        }

        bool isShapeWord(std::string_view word) {
            return cssIs(word, "circle") || cssIs(word, "ellipse");
        }

        bool readRadialLength(std::string_view word, RadialShape &shape) {
            const std::optional<LengthPercentage> length = parseLengthPercentage(word);
            if (!length || length->px < 0.0f || length->percent < 0.0f) return false;

            if (shape.lengthCount == shape.lengths.size()) return false;

            shape.lengths[shape.lengthCount++] = *length;

            return true;
        }

        bool readRadialWord(std::string_view word, RadialShape &shape) {
            if (isShapeWord(word)) {
                if (shape.circle) return false;

                shape.circle = cssIs(word, "circle");

                return true;
            }

            if (const std::optional<RadialSize> size = cssKeyword<RadialSize>(word, kRadialSizes)) {
                if (shape.size) return false;

                shape.size = *size;

                return true;
            }

            return readRadialLength(word, shape);
        }

        bool fitsExplicitSize(const RadialShape &shape, bool circle) {
            if (circle) return shape.lengthCount == 1 && shape.lengths[0].percent == 0.0f;

            return shape.lengthCount == 2;
        }

        bool applyExplicitSize(const RadialShape &shape, GradientSpec &spec) {
            const bool circle = shape.circle.value_or(shape.lengthCount == 1);
            if (shape.size || !fitsExplicitSize(shape, circle)) return false;

            spec.circle = circle;
            spec.size = RadialSize::Explicit;
            spec.sizeX = shape.lengths[0];
            spec.sizeY = shape.lengths[shape.lengthCount - 1];

            return true;
        }

        bool applyRadialShape(std::span<const std::string_view> words, GradientSpec &spec) {
            RadialShape shape;
            for (std::string_view word: words) {
                if (!readRadialWord(word, shape)) return false;
            }

            if (shape.lengthCount > 0) return applyExplicitSize(shape, spec);

            spec.circle = shape.circle.value_or(false);
            spec.size = shape.size.value_or(RadialSize::FarthestCorner);

            return true;
        }

        std::optional<float> conicStartOf(std::span<const std::string_view> words) {
            if (words.empty()) return 0.0f;

            if (words.size() != 2 || !cssIs(words[0], "from")) return std::nullopt;

            return cssAngle(words[1]);
        }

        bool applyConicStart(std::span<const std::string_view> words, GradientSpec &spec) {
            const std::optional<float> start = conicStartOf(words);
            spec.angleDeg = start.value_or(0.0f);

            return start.has_value();
        }

        bool applyCenteredPrefix(std::string_view prefix, GradientSpec &spec) {
            const std::vector<std::string_view> words = cssSplitTop(prefix);
            const auto at = std::ranges::find_if(words, [](std::string_view w) { return cssIs(w, "at"); });
            if (at != words.end() && !applyCenter(std::span(at + 1, words.end()), spec)) return false;

            const std::span<const std::string_view> shape(words.begin(), at);

            return spec.mode == GradientMode::Radial ? applyRadialShape(shape, spec) : applyConicStart(shape, spec);
        }
    }

    bool applyGradientPrefix(std::string_view prefix, GradientSpec &spec) {
        if (spec.mode == GradientMode::Linear) return applyLinearPrefix(prefix, spec);

        return applyCenteredPrefix(prefix, spec);
    }
}
