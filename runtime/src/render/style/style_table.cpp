#include "render/style/style_table.h"

#include "core/json_scan.h"

#include <algorithm>
#include <limits>
#include <string_view>
#include <utility>

namespace creact {
    namespace {
        constexpr std::string_view kRankKey = "_rank";
        constexpr std::string_view kImportantKey = "_important";
        constexpr std::string_view kAncestorConditionKey = "_when";
        constexpr char kMetadataPrefix = '_';
        constexpr std::string_view kCustomPropertyPrefix = "--";

        bool isSkippedKey(std::string_view key) {
            return key.starts_with(kMetadataPrefix) || key.starts_with(kCustomPropertyPrefix);
        }

        struct Parser : JsonScanner {
            using JsonScanner::JsonScanner;

            template<class OnMember>
            bool parseMembers(OnMember onMember) {
                if (!expect('{')) return false;

                while (!peek('}')) {
                    std::string key;
                    if (!parseString(&key) || !expect(':')) return false;

                    if (!onMember(std::move(key))) return false;

                    if (peek(',')) {
                        ++p;
                        continue;
                    }

                    if (!peek('}')) return fail("expected ',' or '}'");
                }
                ++p;

                return true;
            }

            bool parseRank(int *out) {
                double d = 0;
                skipWS();
                if (!parseNumber(&d)) return false;

                constexpr double kLowest = std::numeric_limits<int>::lowest();
                constexpr double kHighest = std::numeric_limits<int>::max();
                *out = static_cast<int>(std::clamp(d, kLowest, kHighest));

                return true;
            }

            bool parseRanks(StyleRule *out) {
                if (!peek('{')) return parseRank(&out->rank);

                return parseMembers([&](std::string key) { return parseRank(&out->propRanks[std::move(key)]); });
            }

            template<class OnElement>
            bool parseElements(OnElement onElement) {
                if (!expect('[')) return false;

                while (!peek(']')) {
                    if (!onElement()) return false;

                    if (peek(',')) ++p;
                    else if (!peek(']')) return fail("expected ',' or ']'");
                }
                ++p;

                return true;
            }

            bool skipValue() {
                if (peek('{')) return parseMembers([&](const std::string &) { return skipValue(); });

                if (peek('[')) return parseElements([&] { return skipValue(); });

                PropValue ignored;

                return parseScalar<PropValue, Color>(&ignored, nullptr, false);
            }

            bool parseImportant(StyleRule *out) {
                return parseElements([&] {
                    std::string key;
                    if (!parseString(&key)) return false;

                    out->important.push_back(std::move(key));

                    return true;
                });
            }

            bool parseProp(std::string key, StyleRule *out) {
                PropValue v;
                if (!parseScalar<PropValue, Color>(&v, nullptr, isColorKey(key))) return false;

                out->props.set(std::move(key), std::move(v));

                return true;
            }

            bool parseRule(StyleRule *out, bool *needsAncestors) {
                return parseMembers([&](std::string key) {
                    if (key == kRankKey) return parseRanks(out);

                    if (key == kImportantKey) return parseImportant(out);

                    if (key == kAncestorConditionKey) *needsAncestors = true;

                    if (isSkippedKey(key)) return skipValue();

                    return parseProp(std::move(key), out);
                });
            }

            bool parseRoot(std::unordered_map<std::string, StyleRule> *out) {
                return parseMembers([&](std::string key) {
                    StyleRule rule;
                    bool needsAncestors = false;
                    if (!parseRule(&rule, &needsAncestors)) return false;

                    if (!needsAncestors) (*out)[std::move(key)] = std::move(rule);

                    return true;
                });
            }
        };
    }

    int StyleRule::rankOf(const std::string &key) const {
        const auto it = propRanks.find(key);

        return it == propRanks.end() ? rank : it->second;
    }

    bool StyleRule::isImportant(const std::string &key) const {
        return std::find(important.begin(), important.end(), key) != important.end();
    }

    bool StyleTable::loadFromJSON(std::string_view json, std::string *error) {
        Parser parser(json.data(), json.size());
        std::unordered_map<std::string, StyleRule> next;
        if (!parser.parseRoot(&next)) {
            if (error) *error = parser.err.empty() ? "unknown parse error" : parser.err;

            return false;
        }

        entries_ = std::move(next);

        return true;
    }

    const StyleRule *StyleTable::lookup(const char *className, State state) const {
        const auto it = entries_.find(makeKey(className, state));
        if (it == entries_.end()) return nullptr;

        return &it->second;
    }

    std::string StyleTable::makeKey(const char *className, State state) {
        std::string k = className ? className : "";
        switch (state) {
            case State::Normal: break;
            case State::Hover: k += ":hover"; break;
            case State::Active: k += ":active"; break;
            case State::Focus: k += ":focus"; break;
        }

        return k;
    }
}
