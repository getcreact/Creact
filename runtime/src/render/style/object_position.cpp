#include "render/style/object_position.h"

#include "render/style/css_parts.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <utility>

namespace creact {
    namespace {
        enum class PositionAxis : uint8_t { Horizontal, Vertical, Either };

        struct PositionPart {
            PositionAxis axis = PositionAxis::Either;
            LengthPercentage value;
            bool keyword = false;
        };

        std::optional<PositionPart> positionPart(std::string_view word) {
            static constexpr CssKeyword<PositionAxis> kAxes[] = {
                {"left", PositionAxis::Horizontal}, {"right", PositionAxis::Horizontal},
                {"top", PositionAxis::Vertical},    {"bottom", PositionAxis::Vertical},
                {"center", PositionAxis::Either},
            };
            if (const std::optional<PositionAxis> axis = cssKeyword<PositionAxis>(word, kAxes)) {
                const bool far = cssIs(word, "right") || cssIs(word, "bottom");
                const float percent = *axis == PositionAxis::Either ? 50.0f : (far ? 100.0f : 0.0f);

                return PositionPart{*axis, LengthPercentage{percent, 0.0f}, true};
            }

            const std::optional<LengthPercentage> length = parseLengthPercentage(word);
            if (!length) return std::nullopt;

            return PositionPart{PositionAxis::Either, *length, false};
        }

        bool fitsAxis(const PositionPart &part, PositionAxis axis) {
            return part.axis == PositionAxis::Either || part.axis == axis;
        }

        bool onePosition(const PositionPart &part, LengthPercentage *x, LengthPercentage *y) {
            *x = kCenterPosition;
            *y = kCenterPosition;
            *(part.axis == PositionAxis::Vertical ? y : x) = part.value;

            return true;
        }

        bool twoPositions(PositionPart first, PositionPart second, LengthPercentage *x, LengthPercentage *y) {
            const bool keywords = first.keyword && second.keyword;
            if (keywords && (first.axis == PositionAxis::Vertical || second.axis == PositionAxis::Horizontal)) {
                std::swap(first, second);
            }

            if (!fitsAxis(first, PositionAxis::Horizontal) || !fitsAxis(second, PositionAxis::Vertical)) return false;

            *x = first.value;
            *y = second.value;

            return true;
        }

        LengthPercentage offsetFromEdge(const PositionPart &edge, const LengthPercentage &offset) {
            if (edge.value.percent == 0.0f) return offset;

            return LengthPercentage{edge.value.percent - offset.percent, -offset.px};
        }

        bool fourPositions(std::span<const PositionPart> parts, LengthPercentage *x, LengthPercentage *y) {
            const PositionPart &firstEdge = parts[0];
            const PositionPart &secondEdge = parts[2];
            const bool edgesThenOffsets = firstEdge.keyword && !parts[1].keyword && secondEdge.keyword &&
                                          !parts[3].keyword;
            const bool crossAxes = firstEdge.axis != PositionAxis::Either && secondEdge.axis != PositionAxis::Either &&
                                   firstEdge.axis != secondEdge.axis;
            if (!edgesThenOffsets || !crossAxes) return false;

            const bool horizontalFirst = firstEdge.axis == PositionAxis::Horizontal;
            *x = offsetFromEdge(parts[horizontalFirst ? 0 : 2], parts[horizontalFirst ? 1 : 3].value);
            *y = offsetFromEdge(parts[horizontalFirst ? 2 : 0], parts[horizontalFirst ? 3 : 1].value);

            return true;
        }

        float fitScale(ObjectFit fit, float scaleX, float scaleY) {
            switch (fit) {
                case ObjectFit::Contain: return std::min(scaleX, scaleY);
                case ObjectFit::Cover: return std::max(scaleX, scaleY);
                case ObjectFit::ScaleDown: return std::min(1.0f, std::min(scaleX, scaleY));
                case ObjectFit::None:
                case ObjectFit::Fill: break;
            }

            return 1.0f;
        }
    }

    bool parseObjectPosition(std::span<const std::string_view> words, LengthPercentage *x, LengthPercentage *y) {
        std::array<PositionPart, 4> parts;
        if (words.size() > parts.size()) return false;

        for (size_t i = 0; i < words.size(); ++i) {
            const std::optional<PositionPart> part = positionPart(words[i]);
            if (!part) return false;

            parts[i] = *part;
        }

        switch (words.size()) {
            case 1: return onePosition(parts[0], x, y);
            case 2: return twoPositions(parts[0], parts[1], x, y);
            case 4: return fourPositions(parts, x, y);
            default: return false;
        }
    }

    bool parseObjectPosition(std::string_view value, LengthPercentage *x, LengthPercentage *y) {
        return parseObjectPosition(cssSplitTop(value), x, y);
    }

    FittedRect fitObject(ObjectFit fit, LengthPercentage posX, LengthPercentage posY, float boxW, float boxH,
                         float naturalW, float naturalH) {
        FittedRect r{0.0f, 0.0f, boxW, boxH};
        if (fit == ObjectFit::Fill || !(naturalW > 0.0f) || !(naturalH > 0.0f) || !(boxW > 0.0f) || !(boxH > 0.0f)) {
            return r;
        }

        const float scale = fitScale(fit, boxW / naturalW, boxH / naturalH);
        r.w = naturalW * scale;
        r.h = naturalH * scale;
        r.x = (boxW - r.w) * posX.percent / 100.0f + posX.px;
        r.y = (boxH - r.h) * posY.percent / 100.0f + posY.px;

        return r;
    }
}
