#include "layout/yoga/length_parse.h"

#include "core/ascii.h"
#include "core/strtod.h"
#include "layout/yoga/length_math.h"
#include "layout/yoga/length_units.h"
#include "render/style/css_scan.h"

#include <cmath>
#include <cstring>
#include <limits>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        constexpr int kMaxDepth = 32;
        constexpr size_t kMaxNumberChars = 63;

        std::optional<float> numberFromText(std::string_view text) {
            if (text.size() > kMaxNumberChars) return std::nullopt;

            char terminated[kMaxNumberChars + 1];
            std::memcpy(terminated, text.data(), text.size());
            terminated[text.size()] = '\0';
            const double n = parseDecimal(terminated, nullptr);
            if (!(std::fabs(n) <= std::numeric_limits<float>::max())) return std::nullopt;

            return float(n);
        }

        class Parser {
        public:
            explicit Parser(std::string_view s) : text_(s) {}

            std::optional<LengthExpr> parse() {
                std::optional<CalcValue> v = parseSum(0);
                skipSpaces();
                if (!v || pos_ != text_.size()) return std::nullopt;

                if (v->isNumber) return linearExpr(LengthTerms{.px = v->number});

                return std::move(v->expr);
            }

        private:
            std::string_view text_;
            size_t pos_ = 0;

            bool spaceAt(size_t i) const { return i < text_.size() && isAsciiSpace(text_[i]); }

            void skipSpaces() {
                while (spaceAt(pos_)) ++pos_;
            }

            bool consume(char c) {
                skipSpaces();
                if (pos_ >= text_.size() || text_[pos_] != c) return false;

                ++pos_;

                return true;
            }

            bool consumeFunctionStart(std::string_view name) {
                const size_t n = name.size();
                if (text_.size() - pos_ <= n) return false;

                if (!cssIEquals(text_.substr(pos_, n), name) || text_[pos_ + n] != '(') return false;

                pos_ += n + 1;

                return true;
            }

            std::optional<float> readAddOperator() {
                skipSpaces();
                if (pos_ == 0 || !spaceAt(pos_ - 1) || !spaceAt(pos_ + 1)) return std::nullopt;

                const char op = text_[pos_];
                if (op != '+' && op != '-') return std::nullopt;

                ++pos_;

                return op == '-' ? -1.0f : 1.0f;
            }

            std::optional<char> readMultiplyOperator() {
                skipSpaces();
                if (pos_ >= text_.size() || (text_[pos_] != '*' && text_[pos_] != '/')) return std::nullopt;

                return text_[pos_++];
            }

            std::optional<float> readNumber() {
                const char *begin = text_.data() + pos_;
                const char *end = numberSpanEnd(begin, text_.data() + text_.size(), true);
                if (end == begin) return std::nullopt;

                const size_t length = size_t(end - begin);
                pos_ += length;

                return numberFromText({begin, length});
            }

            std::string_view readUnit() {
                const size_t start = pos_;
                if (pos_ < text_.size() && text_[pos_] == '%') {
                    ++pos_;
                } else {
                    while (pos_ < text_.size() && isAsciiAlpha(text_[pos_])) ++pos_;
                }

                return text_.substr(start, pos_ - start);
            }

            std::optional<CalcValue> parseSum(int depth) {
                if (depth > kMaxDepth) return std::nullopt;

                std::optional<CalcValue> left = parseProduct(depth);
                while (left) {
                    const std::optional<float> sign = readAddOperator();
                    if (!sign) return left;

                    std::optional<CalcValue> right = parseProduct(depth);
                    if (!right) return std::nullopt;

                    left = addValues(std::move(*left), std::move(*right), *sign);
                }

                return std::nullopt;
            }

            std::optional<CalcValue> parseProduct(int depth) {
                std::optional<CalcValue> left = parseUnary(depth);
                while (left) {
                    const std::optional<char> op = readMultiplyOperator();
                    if (!op) return left;

                    std::optional<CalcValue> right = parseUnary(depth);
                    if (!right) return std::nullopt;

                    left = *op == '*' ? multiplyValues(std::move(*left), std::move(*right))
                                      : divideValues(std::move(*left), std::move(*right));
                }

                return std::nullopt;
            }

            std::optional<CalcValue> parseUnary(int depth) {
                if (consume('(') || consumeFunctionStart("calc")) return parseGroup(depth);

                if (consumeFunctionStart("min")) return parseComparison(LengthExpr::Kind::Min, depth);

                if (consumeFunctionStart("max")) return parseComparison(LengthExpr::Kind::Max, depth);

                if (consumeFunctionStart("clamp")) return parseComparison(LengthExpr::Kind::Clamp, depth);

                return parseDimension();
            }

            std::optional<CalcValue> parseGroup(int depth) {
                std::optional<CalcValue> v = parseSum(depth + 1);
                if (!v || !consume(')')) return std::nullopt;

                return v;
            }

            std::optional<std::vector<LengthExpr>> parseArgs(int depth) {
                std::vector<LengthExpr> args;
                for (;;) {
                    std::optional<CalcValue> v = parseSum(depth + 1);
                    if (!v) return std::nullopt;

                    std::optional<LengthExpr> e = asLength(std::move(*v));
                    if (!e) return std::nullopt;

                    args.push_back(std::move(*e));
                    if (consume(')')) return args;

                    if (!consume(',')) return std::nullopt;
                }
            }

            std::optional<CalcValue> parseComparison(LengthExpr::Kind kind, int depth) {
                std::optional<std::vector<LengthExpr>> args = parseArgs(depth);
                if (!args) return std::nullopt;

                if (kind == LengthExpr::Kind::Clamp && args->size() != 3) return std::nullopt;

                if (args->size() == 1) return lengthValue(std::move(args->front()));

                return lengthValue(LengthExpr{.kind = kind, .args = std::move(*args)});
            }

            std::optional<CalcValue> parseDimension() {
                const std::optional<float> n = readNumber();
                if (!n) return std::nullopt;

                const std::string_view unitName = readUnit();
                if (unitName.empty()) return numberValue(*n);

                const CssLengthUnit *unit = findLengthUnit(unitName);
                if (!unit) return std::nullopt;

                return dimensionValue(*n, *unit);
            }
        };
    }

    std::optional<LengthExpr> parseLengthExpr(std::string_view s) {
        return Parser(s).parse();
    }
}
