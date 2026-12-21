#include "render/style/transform_parser.h"

#include "core/ascii.h"
#include "render/style/css_scan.h"
#include "render/style/transform_args.h"
#include "render/style/transform_function_parser.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

namespace creact {
    namespace {
        constexpr size_t kMaxArgs = 16;

        bool isUnitScaleArg(std::string_view a) {
            return transformScaleArg(a) == 1.0f;
        }

        bool isZeroAngleArg(std::string_view a) {
            return transformAngleArg(a) == 0.0f;
        }

        bool isNoneArg(std::string_view a) {
            return cssIEquals(a, "none");
        }

        struct IdentityFunction {
            std::string_view name;
            bool (*accepts)(std::string_view);
        };

        constexpr IdentityFunction kIdentityFunctions[] = {
            {"translateZ", isZeroLengthArg}, {"scaleZ", isUnitScaleArg}, {"rotateX", isZeroAngleArg},
            {"rotateY", isZeroAngleArg},     {"perspective", isNoneArg},
        };

        const IdentityFunction *findIdentityFunction(std::string_view name) {
            for (const IdentityFunction &f: kIdentityFunctions) {
                if (cssIEquals(name, f.name)) return &f;
            }

            return nullptr;
        }

        enum class Parsed : uint8_t { Function, Identity, Fail };

        Parsed parseAnyFunction(std::string_view name, TransformArgs args, TransformFunction *out) {
            if (const IdentityFunction *identity = findIdentityFunction(name)) {
                return args.size() == 1 && identity->accepts(args[0]) ? Parsed::Identity : Parsed::Fail;
            }

            const std::optional<TransformFunction> fn = parseTransformFunction(name, args);
            if (!fn) return Parsed::Fail;

            *out = *fn;

            return Parsed::Function;
        }

        bool isNameChar(char ch) {
            return isAsciiAlpha(ch) || isAsciiDigit(ch) || ch == '_';
        }

        std::string_view functionName(CssScanner &c) {
            const char *start = c.p;
            while (!c.eof() && isNameChar(*c.p)) ++c.p;

            return {start, size_t(c.p - start)};
        }

        std::optional<std::string_view> parenthesized(CssScanner &c) {
            if (!c.eat('(')) return std::nullopt;

            const char *start = c.p;
            int depth = 0;
            while (!c.eof()) {
                const char ch = *c.p++;
                if (ch == '(') ++depth;
                else if (ch == ')' && depth-- == 0) return std::string_view(start, size_t(c.p - 1 - start));
            }

            return std::nullopt;
        }

        Parsed parseNextFunction(CssScanner &c, TransformFunction *out) {
            const std::string_view name = functionName(c);
            const std::optional<std::string_view> inner = name.empty() ? std::nullopt : parenthesized(c);
            std::array<std::string_view, kMaxArgs> storage;
            const std::optional<TransformArgs> args = inner ? splitTransformArgs(*inner, storage) : std::nullopt;

            return args ? parseAnyFunction(name, *args, out) : Parsed::Fail;
        }

        void skipSeparators(CssScanner &c) {
            c.skipWS();
            while (c.eat(',')) {
            }
        }
    }

    std::optional<TransformList> parseTransformList(std::string_view s) {
        TransformList list;
        if (isNoneOrBlank(s)) return list;

        CssScanner c(s);
        for (skipSeparators(c); !c.eof(); skipSeparators(c)) {
            TransformFunction f;
            const Parsed parsed = parseNextFunction(c, &f);
            if (parsed == Parsed::Fail) return std::nullopt;

            if (parsed == Parsed::Function) list.push_back(f);
        }

        return list;
    }

    std::optional<TransformMatrix2x3> parseTransform(std::string_view s) {
        const std::optional<TransformList> list = parseTransformList(s);
        if (!list) return std::nullopt;

        return transformListMatrix(*list);
    }
}
