#include "render/style/transform_properties.h"

#include "core/ascii.h"
#include "render/style/css_scan.h"
#include "render/style/transform_args.h"
#include "render/style/transform_function_parser.h"

#include <array>
#include <cstdint>
#include <optional>

namespace creact {
    namespace {
        TransformMatrix2x3 originShift(const TransformParts &p, float sign) {
            return {
                .tx = sign * p.originX.px,
                .ty = sign * p.originY.px,
                .txPerWidth = sign * (p.originX.percent / 100.0f - 0.5f),
                .tyPerHeight = sign * (p.originY.percent / 100.0f - 0.5f)
            };
        }

        std::optional<TransformFunction> rotateAboutZ(TransformArgs a) {
            const bool zFirst = cssIEquals(a[0], "z");
            if (zFirst == cssIEquals(a[1], "z")) return std::nullopt;

            return parseTransformFunction("rotate", a.subspan(zFirst ? 1 : 0, 1));
        }

        std::optional<TransformFunction> rotateFunction(TransformArgs a) {
            switch (a.size()) {
                case 2: return rotateAboutZ(a);
                case 4: return parseTransformFunction("rotate3d", a);
                default: return parseTransformFunction("rotate", a);
            }
        }

        enum class OriginAxis : uint8_t { X, Y, Either };

        struct OriginPart {
            LengthPercentage value;
            OriginAxis axis;
            bool keyword;
        };

        struct OriginKeyword {
            std::string_view name;
            float percent;
            OriginAxis axis;
        };

        constexpr OriginKeyword kOriginKeywords[] = {
            {"left", 0, OriginAxis::X},     {"right", 100, OriginAxis::X},      {"top", 0, OriginAxis::Y},
            {"bottom", 100, OriginAxis::Y}, {"center", 50, OriginAxis::Either},
        };

        std::optional<OriginPart> originPart(std::string_view a, OriginAxis lengthAxis) {
            for (const OriginKeyword &k: kOriginKeywords) {
                if (cssIEquals(a, k.name)) return OriginPart{{k.percent, 0.0f}, k.axis, true};
            }

            const std::optional<LengthPercentage> length = parseLengthPercentage(a);
            if (!length) return std::nullopt;

            return OriginPart{*length, lengthAxis, false};
        }

        bool isOriginDepth(std::string_view a) {
            const std::optional<LengthPercentage> depth = parseLengthPercentage(a);

            return depth && depth->percent == 0.0f;
        }

        TransformOrigin singleOrigin(const OriginPart &part) {
            const bool vertical = part.axis == OriginAxis::Y;

            return TransformOrigin{vertical ? kCenterPosition : part.value, vertical ? part.value : kCenterPosition};
        }

        std::optional<TransformOrigin> originPair(const OriginPart &first, const OriginPart &second) {
            const bool swap = first.axis == OriginAxis::Y || second.axis == OriginAxis::X;
            const bool swappable = first.axis != OriginAxis::X && second.axis != OriginAxis::Y && first.keyword &&
                                   second.keyword;
            if (swap && !swappable) return std::nullopt;

            return swap ? TransformOrigin{second.value, first.value} : TransformOrigin{first.value, second.value};
        }
    }

    TransformMatrix2x3 composeTransformParts(const TransformParts &p) {
        TransformMatrix2x3 m;
        if (p.hasTranslate) m = multiply(m, translationMatrix(p.translateX, p.translateY));

        if (p.hasRotate) m = multiply(m, rotationMatrix(p.rotate));

        if (p.hasScale) m = multiply(m, scaleMatrix(p.scaleX, p.scaleY));

        if (!p.transform.empty()) m = multiply(m, transformListMatrix(p.transform));

        if (m.isIdentity()) return m;

        return multiply(multiply(originShift(p, 1.0f), m), originShift(p, -1.0f));
    }

    std::optional<TranslateProperty> parseTranslateProperty(std::string_view s) {
        if (isNoneOrBlank(s)) return TranslateProperty{};

        std::array<std::string_view, 3> storage;
        const std::optional<TransformArgs> a = splitTransformArgs(s, storage);
        const std::optional<TransformFunction> f =
            a ? parseTransformFunction(a->size() == 3 ? "translate3d" : "translate", *a) : std::nullopt;
        if (!f) return std::nullopt;

        return TranslateProperty{true, f->x, f->y};
    }

    std::optional<RotateProperty> parseRotateProperty(std::string_view s) {
        if (isNoneOrBlank(s)) return RotateProperty{};

        std::array<std::string_view, 4> storage;
        const std::optional<TransformArgs> a = splitTransformArgs(s, storage);
        const std::optional<TransformFunction> f = a ? rotateFunction(*a) : std::nullopt;
        if (!f) return std::nullopt;

        return RotateProperty{true, f->angle};
    }

    std::optional<ScaleProperty> parseScaleProperty(std::string_view s) {
        if (isNoneOrBlank(s)) return ScaleProperty{};

        std::array<std::string_view, 3> storage;
        const std::optional<TransformArgs> a = splitTransformArgs(s, storage);
        const std::optional<TransformFunction> f = a ? parseTransformFunction(a->size() == 3 ? "scale3d" : "scale", *a)
                                                     : std::nullopt;
        if (!f) return std::nullopt;

        return ScaleProperty{true, f->sx, f->sy};
    }

    std::optional<TransformOrigin> parseTransformOrigin(std::string_view s) {
        if (trimAscii(s).empty()) return TransformOrigin{kCenterPosition, kCenterPosition};

        std::array<std::string_view, 3> storage;
        const std::optional<TransformArgs> a = splitTransformArgs(s, storage);
        if (!a || a->empty() || (a->size() == 3 && !isOriginDepth((*a)[2]))) return std::nullopt;

        const std::optional<OriginPart> first = originPart((*a)[0], OriginAxis::X);
        if (!first) return std::nullopt;

        if (a->size() == 1) return singleOrigin(*first);

        const std::optional<OriginPart> second = originPart((*a)[1], OriginAxis::Y);
        if (!second) return std::nullopt;

        return originPair(*first, *second);
    }
}
