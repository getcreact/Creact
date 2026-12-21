#include "render/style/transform_function_parser.h"

#include "render/style/css_scan.h"
#include "render/style/length_percentage.h"

#include <array>
#include <cstddef>

namespace creact {
    namespace {
        using MaybeFn = std::optional<TransformFunction>;
        using MaybeLength = std::optional<LengthPercentage>;

        constexpr MaybeLength kNoOffset = LengthPercentage{};

        bool arity(TransformArgs a, size_t min, size_t max) {
            return a.size() >= min && a.size() <= max;
        }

        MaybeFn translateOf(MaybeLength x, MaybeLength y) {
            if (!x || !y) return std::nullopt;

            return TransformFunction{.op = TransformOp::Translate, .x = *x, .y = *y};
        }

        MaybeFn scaleOf(std::optional<float> sx, std::optional<float> sy) {
            if (!sx || !sy) return std::nullopt;

            return TransformFunction{.op = TransformOp::Scale, .sx = *sx, .sy = *sy};
        }

        MaybeFn rotateOf(std::optional<float> radians) {
            if (!radians) return std::nullopt;

            return TransformFunction{.op = TransformOp::Rotate, .angle = *radians};
        }

        MaybeFn skewOf(std::optional<float> ax, std::optional<float> ay) {
            if (!ax || !ay) return std::nullopt;

            return TransformFunction{.op = TransformOp::Skew, .skewX = *ax, .skewY = *ay};
        }

        MaybeFn matrixOf(float a, float b, float c, float d, float tx, float ty) {
            return TransformFunction{
                .op = TransformOp::Matrix, .matrix = {.a = a, .b = b, .c = c, .d = d, .tx = tx, .ty = ty}
            };
        }

        template<size_t N>
        std::optional<std::array<float, N>> numbersOf(TransformArgs a) {
            if (a.size() != N) return std::nullopt;

            std::array<float, N> v{};
            for (size_t i = 0; i < N; ++i) {
                const std::optional<float> n = transformNumberArg(a[i]);
                if (!n) return std::nullopt;

                v[i] = *n;
            }

            return v;
        }

        std::optional<float> zAxisAngle(TransformArgs a) {
            const std::optional<float> x = transformNumberArg(a[0]);
            const std::optional<float> y = transformNumberArg(a[1]);
            const std::optional<float> z = transformNumberArg(a[2]);
            const std::optional<float> radians = transformAngleArg(a[3]);
            if (!x || !y || !z || !radians || *x != 0.0f || *y != 0.0f || *z == 0.0f) return std::nullopt;

            return *z < 0.0f ? -*radians : *radians;
        }

        MaybeFn translateFn(TransformArgs a) {
            if (!arity(a, 1, 2)) return std::nullopt;

            return translateOf(parseLengthPercentage(a[0]), a.size() == 2 ? parseLengthPercentage(a[1]) : kNoOffset);
        }

        MaybeFn translateXFn(TransformArgs a) {
            return a.size() == 1 ? translateOf(parseLengthPercentage(a[0]), kNoOffset) : std::nullopt;
        }

        MaybeFn translateYFn(TransformArgs a) {
            return a.size() == 1 ? translateOf(kNoOffset, parseLengthPercentage(a[0])) : std::nullopt;
        }

        MaybeFn translate3dFn(TransformArgs a) {
            if (a.size() != 3 || !isZeroLengthArg(a[2])) return std::nullopt;

            return translateOf(parseLengthPercentage(a[0]), parseLengthPercentage(a[1]));
        }

        MaybeFn scaleFn(TransformArgs a) {
            return arity(a, 1, 2) ? scaleOf(transformScaleArg(a.front()), transformScaleArg(a.back())) : std::nullopt;
        }

        MaybeFn scaleXFn(TransformArgs a) {
            return a.size() == 1 ? scaleOf(transformScaleArg(a[0]), 1.0f) : std::nullopt;
        }

        MaybeFn scaleYFn(TransformArgs a) {
            return a.size() == 1 ? scaleOf(1.0f, transformScaleArg(a[0])) : std::nullopt;
        }

        MaybeFn scale3dFn(TransformArgs a) {
            if (a.size() != 3 || transformScaleArg(a[2]) != 1.0f) return std::nullopt;

            return scaleOf(transformScaleArg(a[0]), transformScaleArg(a[1]));
        }

        MaybeFn rotateFn(TransformArgs a) {
            return a.size() == 1 ? rotateOf(transformAngleArg(a[0])) : std::nullopt;
        }

        MaybeFn rotate3dFn(TransformArgs a) {
            return a.size() == 4 ? rotateOf(zAxisAngle(a)) : std::nullopt;
        }

        MaybeFn skewFn(TransformArgs a) {
            if (!arity(a, 1, 2)) return std::nullopt;

            return skewOf(transformAngleArg(a[0]), a.size() == 2 ? transformAngleArg(a[1]) : 0.0f);
        }

        MaybeFn skewXFn(TransformArgs a) {
            return a.size() == 1 ? skewOf(transformAngleArg(a[0]), 0.0f) : std::nullopt;
        }

        MaybeFn skewYFn(TransformArgs a) {
            return a.size() == 1 ? skewOf(0.0f, transformAngleArg(a[0])) : std::nullopt;
        }

        MaybeFn matrixFn(TransformArgs a) {
            const auto v = numbersOf<6>(a);

            return v ? matrixOf((*v)[0], (*v)[1], (*v)[2], (*v)[3], (*v)[4], (*v)[5]) : std::nullopt;
        }

        MaybeFn matrix3dFn(TransformArgs a) {
            const auto v = numbersOf<16>(a);
            const bool flat = v && (*v)[2] == 0 && (*v)[3] == 0 && (*v)[6] == 0 && (*v)[7] == 0 && (*v)[8] == 0 &&
                              (*v)[9] == 0 && (*v)[10] == 1 && (*v)[11] == 0 && (*v)[14] == 0 && (*v)[15] == 1;

            return flat ? matrixOf((*v)[0], (*v)[1], (*v)[4], (*v)[5], (*v)[12], (*v)[13]) : std::nullopt;
        }

        struct NamedFunction {
            std::string_view name;
            MaybeFn (*parse)(TransformArgs);
        };

        constexpr NamedFunction kFunctions[] = {
            {"translate", translateFn},   {"translateX", translateXFn},
            {"translateY", translateYFn}, {"translate3d", translate3dFn},
            {"scale", scaleFn},           {"scaleX", scaleXFn},
            {"scaleY", scaleYFn},         {"scale3d", scale3dFn},
            {"rotate", rotateFn},         {"rotateZ", rotateFn},
            {"rotate3d", rotate3dFn},     {"skew", skewFn},
            {"skewX", skewXFn},           {"skewY", skewYFn},
            {"matrix", matrixFn},         {"matrix3d", matrix3dFn},
        };
    }

    std::optional<TransformFunction> parseTransformFunction(std::string_view name, TransformArgs args) {
        for (const NamedFunction &f: kFunctions) {
            if (cssIEquals(name, f.name)) return f.parse(args);
        }

        return std::nullopt;
    }
}
