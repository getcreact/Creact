#include "render/backend/text/font_family.h"

#include "core/ascii.h"

#include <algorithm>
#include <iterator>
#include <optional>

namespace creact {
    namespace {
        void trim(std::string &s) {
            s = std::string(trimAscii(s));
        }

        void stripOuterQuotes(std::string &s) {
            if (s.size() < 2) return;

            const char q = s.front();
            if ((q == '"' || q == '\'') && s.back() == q) s = s.substr(1, s.size() - 2);
        }

        void pushFamily(std::vector<std::string> &out, std::string &cur) {
            trim(cur);
            stripOuterQuotes(cur);
            trim(cur);
            if (!cur.empty()) out.push_back(cur);

            cur.clear();
        }

        bool sameToken(std::string_view a, std::string_view b) {
            return asciiIEquals(a, b);
        }

        bool stripSuffix(std::string &s, std::string_view suffix) {
            if (s.size() < suffix.size() || !sameToken(std::string_view(s).substr(s.size() - suffix.size()), suffix)) {
                return false;
            }

            s.resize(s.size() - suffix.size());

            return true;
        }

        struct WeightName {
            std::string_view name;
            int weight;
        };

        constexpr WeightName kWeightNames[] = {
            {"Thin", 100},
            {"ExtraLight", 200},
            {"UltraLight", 200},
            {"Light", 300},
            {"Regular", kFontWeightNormal},
            {"Normal", kFontWeightNormal},
            {"Book", kFontWeightNormal},
            {"Variable", kFontWeightNormal},
            {"Medium", 500},
            {"SemiBold", kFontWeightSemiBold},
            {"DemiBold", kFontWeightSemiBold},
            {"Demi", kFontWeightSemiBold},
            {"Bold", kFontWeightBold},
            {"ExtraBold", 800},
            {"UltraBold", 800},
            {"Black", 900},
            {"Heavy", 900},
        };

        std::optional<int> weightFromToken(std::string_view token) {
            const auto named = std::ranges::find_if(kWeightNames,
                                                    [&](const WeightName &w) { return sameToken(w.name, token); });

            return named == std::end(kWeightNames) ? std::nullopt : std::optional(named->weight);
        }
    }

    std::vector<std::string> parseFontFamilyList(std::string_view css) {
        std::vector<std::string> out;
        std::string cur;
        cur.reserve(css.size());

        char quote = 0;
        for (const char c: css) {
            if (quote) {
                cur.push_back(c);
                if (c == quote) quote = 0;

                continue;
            }

            if (c == '"' || c == '\'') {
                quote = c;
                cur.push_back(c);
                continue;
            }

            if (c == ',') {
                pushFamily(out, cur);
                continue;
            }

            cur.push_back(c);
        }
        pushFamily(out, cur);

        return out;
    }

    FontStem parseFontStem(std::string_view stem) {
        FontStem out;
        out.family = std::string(stem);

        const size_t lastDash = stem.find_last_of('-');
        if (lastDash == std::string_view::npos) return out;

        std::string suffix(stem.substr(lastDash + 1));
        const std::string_view family = stem.substr(0, lastDash);
        const bool italic = stripSuffix(suffix, "Italic");
        const std::optional<int> weight = weightFromToken(suffix);
        if (!weight && !italic) return out;

        out.family = std::string(family.empty() ? stem : family);
        out.weight = weight.value_or(kFontWeightNormal);
        out.italic = italic;

        return out;
    }
}
