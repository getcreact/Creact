#include "render/style/clip_path.h"

#include "core/ascii.h"
#include "render/style/css_parts.h"
#include "render/style/object_position.h"

#include <algorithm>
#include <cstddef>
#include <span>

namespace creact {
    namespace {
        constexpr ShapeRadius kClosestSide{ShapeRadiusKind::ClosestSide, {}};

        std::optional<ShapeRadius> shapeRadius(std::string_view word) {
            if (cssIs(word, "closest-side")) return kClosestSide;

            if (cssIs(word, "farthest-side")) return ShapeRadius{ShapeRadiusKind::FarthestSide, {}};

            const std::optional<LengthPercentage> length = parseLengthPercentage(word);
            if (!length) return std::nullopt;

            return ShapeRadius{ShapeRadiusKind::Length, *length};
        }

        bool parseInset(std::string_view args, ClipPathSpec *out) {
            std::vector<LengthPercentage> sides;
            std::vector<LengthPercentage> radii;
            bool inRound = false;
            for (std::string_view w: cssSplitTop(args)) {
                if (cssIs(w, "round") && !inRound) {
                    inRound = true;
                    continue;
                }

                const std::optional<LengthPercentage> v = w == "/" ? std::nullopt : parseLengthPercentage(w);
                if (!v) return false;

                (inRound ? radii : sides).push_back(*v);
            }

            if (sides.empty() || sides.size() > 4 || radii.size() > 4 || (inRound && radii.empty())) return false;

            expandSides<LengthPercentage>(sides, out->inset);
            if (!radii.empty()) expandSides<LengthPercentage>(radii, out->round);
            out->kind = ClipPathKind::Inset;

            return true;
        }

        bool parseRound(std::string_view args, bool ellipse, ClipPathSpec *out) {
            const std::vector<std::string_view> words = cssSplitTop(args);
            const auto at = std::find_if(words.begin(), words.end(), [](std::string_view w) { return cssIs(w, "at"); });
            const std::span<const std::string_view> radii(words.begin(), at);
            const size_t expected = ellipse ? 2u : 1u;
            if (!radii.empty() && radii.size() != expected) return false;

            const std::optional<ShapeRadius> rx = radii.empty() ? kClosestSide : shapeRadius(radii[0]);
            const std::optional<ShapeRadius> ry = ellipse && !radii.empty() ? shapeRadius(radii[1]) : kClosestSide;
            if (!rx || !ry) return false;

            out->rx = *rx;
            out->ry = *ry;
            if (at != words.end()) {
                const std::span<const std::string_view> center(at + 1, words.end());
                if (center.empty() || !parseObjectPosition(center, &out->cx, &out->cy)) return false;
            }

            out->kind = ellipse ? ClipPathKind::Ellipse : ClipPathKind::Circle;

            return true;
        }

        bool isFillRule(std::string_view word) {
            return cssIs(word, "evenodd") || cssIs(word, "nonzero");
        }

        bool parsePolygon(std::string_view args, ClipPathSpec *out) {
            const std::vector<std::string_view> parts = cssSplitTop(args, ',');
            const bool hasFillRule = !parts.empty() && isFillRule(parts[0]);
            out->evenOdd = hasFillRule && cssIs(parts[0], "evenodd");
            for (size_t i = hasFillRule ? 1 : 0; i < parts.size(); ++i) {
                const std::vector<std::string_view> xy = cssSplitTop(parts[i]);
                if (xy.size() != 2) return false;

                const std::optional<LengthPercentage> x = parseLengthPercentage(xy[0]);
                const std::optional<LengthPercentage> y = parseLengthPercentage(xy[1]);
                if (!x || !y) return false;

                out->points.push_back(*x);
                out->points.push_back(*y);
            }

            if (out->points.size() < 6) return false;

            out->kind = ClipPathKind::Polygon;

            return true;
        }

        bool parseShape(std::string_view name, std::string_view args, ClipPathSpec *out) {
            if (cssIs(name, "inset")) return parseInset(args, out);

            if (cssIs(name, "circle")) return parseRound(args, false, out);

            if (cssIs(name, "ellipse")) return parseRound(args, true, out);

            return cssIs(name, "polygon") && parsePolygon(args, out);
        }
    }

    std::optional<ClipPathSpec> parseClipPath(std::string_view value) {
        if (trimAscii(value).empty() || cssIs(value, "none")) return ClipPathSpec{};

        for (std::string_view part: cssSplitTop(value)) {
            if (part.find('(') == std::string_view::npos) continue;

            const std::optional<CssFunction> fn = cssFunction(part);
            ClipPathSpec spec;
            if (!fn || !parseShape(fn->name, fn->args, &spec)) return std::nullopt;

            return spec;
        }

        return std::nullopt;
    }
}
