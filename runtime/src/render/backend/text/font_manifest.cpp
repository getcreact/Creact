#include "render/backend/text/font_manifest.h"

#include "core/ascii.h"
#include "core/json_tree.h"
#include "render/font_weight.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace creact {
    namespace {
        constexpr double kMaxCodepoint = 0x10FFFF;

        int clampWeight(double w) {
            return std::isfinite(w) ? std::clamp(static_cast<int>(std::lround(w)), 1, 1000) : kFontWeightNormal;
        }

        uint32_t clampCodepoint(double v) {
            return std::isfinite(v) && v >= 0 ? static_cast<uint32_t>(std::min(v, kMaxCodepoint)) : 0;
        }

        std::optional<std::pair<double, double>> orderedRange(const JsonNode &node) {
            if (node.is(JsonNode::Kind::Number)) return std::pair{node.number, node.number};

            if (!node.is(JsonNode::Kind::Array) || node.items.empty()) return std::nullopt;

            const JsonNode &a = node.items.front();
            const JsonNode &b = node.items.size() > 1 ? node.items[1] : a;
            if (!a.is(JsonNode::Kind::Number) || !b.is(JsonNode::Kind::Number)) return std::nullopt;

            return std::minmax(a.number, b.number);
        }

        const std::string *stringField(const JsonNode &node, std::string_view name) {
            const JsonNode *field = node.field(name);

            return field && field->is(JsonNode::Kind::String) ? &field->text : nullptr;
        }

        const std::vector<JsonNode> &arrayField(const JsonNode &node, std::string_view name) {
            static const std::vector<JsonNode> kNone;
            const JsonNode *field = node.field(name);

            return field && field->is(JsonNode::Kind::Array) ? field->items : kNone;
        }

        void readWeight(const JsonNode *node, FontFaceRule &rule) {
            if (!node) return;

            if (const auto range = orderedRange(*node)) {
                rule.weightMin = clampWeight(range->first);
                rule.weightMax = clampWeight(range->second);
            }
        }

        FontSlant readStyle(const std::string *style) {
            const std::string s = style ? asciiLowered(*style) : std::string();
            if (s.starts_with("italic")) return FontSlant::Italic;

            return s.starts_with("oblique") ? FontSlant::Oblique : FontSlant::Normal;
        }

        void readUnicodeRange(const JsonNode &face, FontFaceRule &rule) {
            for (const JsonNode &item: arrayField(face, "unicodeRange")) {
                if (const auto range = orderedRange(item)) {
                    rule.unicodeRange.push_back(
                        UnicodeRange{clampCodepoint(range->first), clampCodepoint(range->second)});
                }
            }
        }

        std::string unquoted(std::string_view s) {
            s = trimAscii(s);
            if (s.size() >= 2 && (s.front() == '"' || s.front() == '\'') && s.back() == s.front()) {
                s = s.substr(1, s.size() - 2);
            }

            return std::string(s);
        }

        std::optional<FontFaceSource> readSource(const JsonNode &item) {
            FontFaceSource src;
            if (item.is(JsonNode::Kind::String)) {
                src.url = item.text;
            } else if (const std::string *url = stringField(item, "url")) {
                src.url = *url;
            } else if (const std::string *local = stringField(item, "local")) {
                src.local = unquoted(*local);
            }

            if (src.url.empty() && src.local.empty()) return std::nullopt;

            return src;
        }

        void readSources(const JsonNode &face, FontFaceRule &rule) {
            for (const JsonNode &item: arrayField(face, "src")) {
                if (auto src = readSource(item)) rule.src.push_back(std::move(*src));
            }
        }

        std::optional<FontFaceRule> readFace(const JsonNode &face) {
            const std::string *family = stringField(face, "family");
            if (!family) return std::nullopt;

            FontFaceRule rule;
            rule.family = unquoted(*family);
            readWeight(face.field("weight"), rule);
            rule.style = readStyle(stringField(face, "style"));
            readSources(face, rule);
            readUnicodeRange(face, rule);
            if (rule.family.empty() || rule.src.empty()) return std::nullopt;

            return rule;
        }

        std::optional<char> percentEscapeAt(std::string_view s, size_t i) {
            if (s[i] != '%' || i + 2 >= s.size()) return std::nullopt;

            const int high = hexDigitValue(s[i + 1]);
            const int low = hexDigitValue(s[i + 2]);
            if (high < 0 || low < 0) return std::nullopt;

            return static_cast<char>(high * 16 + low);
        }

        std::string percentDecoded(std::string_view s) {
            std::string out;
            out.reserve(s.size());
            for (size_t i = 0; i < s.size(); ++i) {
                if (const auto byte = percentEscapeAt(s, i)) {
                    out.push_back(*byte);
                    i += 2;
                } else {
                    out.push_back(s[i]);
                }
            }

            return out;
        }

        void stripLeadingDotsAndSlashes(std::string &path) {
            for (;;) {
                if (path.starts_with("./")) path.erase(0, 2);
                else if (path.starts_with('/')) path.erase(0, 1);
                else break;
            }
        }
    }

    std::optional<std::vector<FontFaceRule>> parseFontManifest(std::string_view json, std::string *error) {
        const std::optional<JsonNode> root = parseJsonTree(json, error);
        if (!root) return std::nullopt;

        std::vector<FontFaceRule> rules;
        for (const JsonNode &face: arrayField(*root, "faces")) {
            if (auto rule = readFace(face)) rules.push_back(std::move(*rule));
        }

        return rules;
    }

    std::string fontUrlToAssetPath(std::string_view url) {
        std::string path = percentDecoded(url.substr(0, url.find_first_of("?#")));
        std::ranges::replace(path, '\\', '/');
        stripLeadingDotsAndSlashes(path);

        return path;
    }

    bool isUnsupportedFontFormat(std::string_view path) {
        const std::string lower = asciiLowered(fontUrlToAssetPath(path));

        return lower.ends_with(".woff") || lower.ends_with(".woff2");
    }

    bool unicodeRangeCovers(const std::vector<UnicodeRange> &ranges, uint32_t cp) {
        return ranges.empty() ||
               std::ranges::any_of(ranges, [cp](const UnicodeRange &r) { return cp >= r.first && cp <= r.last; });
    }
}
