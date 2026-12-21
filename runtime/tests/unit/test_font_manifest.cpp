#include "render/backend/text/font_manifest.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    namespace {
        FontFaceRule onlyRule(const std::string &faceJson) {
            const auto rules = parseFontManifest(R"({"faces":[)" + faceJson + "]}");
            REQUIRE(rules);
            REQUIRE(rules->size() == 1);

            return rules->front();
        }

        size_t ruleCount(const std::string &json) {
            const auto rules = parseFontManifest(json);
            REQUIRE(rules);

            return rules->size();
        }
    }

    TEST_CASE("font manifest: @font-face rules parse into families, weights, styles, sources and ranges") {
        const std::string json = R"({"faces":[
        {"family":"Brand","weight":[400,700],"style":"italic",
         "src":[{"url":"/fonts/Brand.ttf"},{"local":"Segoe UI Bold"}],"unicodeRange":[[32,126],[160,255]]},
        {"family":"'Quoted Name'","weight":300,"style":"oblique 10deg","src":["fonts/Q.otf"]},
        {"family":"NoSrc","src":[]},
        {"src":[{"url":"x.ttf"}]},
        {"family":"Reversed","weight":[900,100],"src":[{"url":"r.ttf"}],"unicodeRange":[[90,65],1234]}
    ],"other":{"ignored":[1,2,{"x":null}]}})";
        std::string error;
        const std::optional<std::vector<FontFaceRule>> parsed = parseFontManifest(json, &error);
        REQUIRE(parsed);
        const std::vector<FontFaceRule> &rules = *parsed;
        REQUIRE(rules.size() == 3);

        CHECK(rules[0].family == "Brand");
        CHECK(rules[0].weightMin == 400);
        CHECK(rules[0].weightMax == 700);
        CHECK(rules[0].style == FontSlant::Italic);
        REQUIRE(rules[0].src.size() == 2);
        CHECK(rules[0].src[0].url == "/fonts/Brand.ttf");
        CHECK(rules[0].src[1].local == "Segoe UI Bold");
        REQUIRE(rules[0].unicodeRange.size() == 2);
        CHECK(rules[0].unicodeRange[1].first == 160);
        CHECK(rules[0].unicodeRange[1].last == 255);

        CHECK(rules[1].family == "Quoted Name");
        CHECK(rules[1].weightMin == 300);
        CHECK(rules[1].weightMax == 300);
        CHECK(rules[1].style == FontSlant::Oblique);
        CHECK(rules[1].src[0].url == "fonts/Q.otf");

        CHECK(rules[2].weightMin == 100);
        CHECK(rules[2].weightMax == 900);
        REQUIRE(rules[2].unicodeRange.size() == 2);
        CHECK(rules[2].unicodeRange[0].first == 65);
        CHECK(rules[2].unicodeRange[0].last == 90);
        CHECK(rules[2].unicodeRange[1].first == 1234);

        CHECK(unicodeRangeCovers(rules[0].unicodeRange, 'A'));
        CHECK_FALSE(unicodeRangeCovers(rules[0].unicodeRange, 0x100));
        CHECK(unicodeRangeCovers({}, 0x10FFFF));

        CHECK_FALSE(parseFontManifest(R"({"faces":[{"family":"A",)", &error));
        CHECK_FALSE(error.empty());
    }

    TEST_CASE("font manifest: weights are clamped, single and malformed weights fall back") {
        const auto weight = [](const std::string &value) {
            const FontFaceRule rule = onlyRule(R"({"family":"F","src":["f.ttf"],"weight":)" + value + "}");

            return std::pair{rule.weightMin, rule.weightMax};
        };
        CHECK(weight("0") == std::pair{1, 1});
        CHECK(weight("5000") == std::pair{1000, 1000});
        CHECK(weight("[400]") == std::pair{400, 400});
        CHECK(weight(R"("bold")") == std::pair{400, 400});
        CHECK(weight("[]") == std::pair{400, 400});
    }

    TEST_CASE("font manifest: styles are case insensitive") {
        CHECK(onlyRule(R"({"family":"F","src":["f.ttf"],"style":"ITALIC"})").style == FontSlant::Italic);
        CHECK(onlyRule(R"({"family":"F","src":["f.ttf"],"style":"oblique"})").style == FontSlant::Oblique);
        CHECK(onlyRule(R"({"family":"F","src":["f.ttf"],"style":true})").style == FontSlant::Normal);
    }

    TEST_CASE("font manifest: unicode ranges clamp to the codepoint space and skip non numbers") {
        const FontFaceRule rule = onlyRule(R"({"family":"F","src":["f.ttf"],"unicodeRange":[[-5,1200000],"x",null]})");
        REQUIRE(rule.unicodeRange.size() == 1);
        CHECK(rule.unicodeRange[0].first == 0);
        CHECK(rule.unicodeRange[0].last == 0x10FFFF);
        CHECK(unicodeRangeCovers({UnicodeRange{10, 20}}, 10));
        CHECK(unicodeRangeCovers({UnicodeRange{10, 20}}, 20));
        CHECK_FALSE(unicodeRangeCovers({UnicodeRange{10, 20}}, 21));
    }

    TEST_CASE("font manifest: src items without a usable url or local name are dropped") {
        const FontFaceRule rule = onlyRule(
            R"({"family":"F","src":[{},{"url":5},{"local":"'Quoted'"},{"url":"a.ttf","local":"X"},null]})");
        REQUIRE(rule.src.size() == 2);
        CHECK(rule.src[0].local == "Quoted");
        CHECK(rule.src[1].url == "a.ttf");
        CHECK(rule.src[1].local.empty());
    }

    TEST_CASE("font manifest: other top level shapes are valid and hold no rules") {
        CHECK(ruleCount("[]") == 0);
        CHECK(ruleCount("{}") == 0);
        CHECK(ruleCount(R"({"faces":5})") == 0);
        CHECK(ruleCount(R"({"faces":[true,false,null,1]})") == 0);
    }

    TEST_CASE("font manifest: deep nesting and trailing data fail") {
        std::string error;
        CHECK_FALSE(parseFontManifest(R"({"faces":)" + std::string(40, '[') + std::string(40, ']') + "}", &error));
        CHECK(error == "nested too deep");
        CHECK_FALSE(parseFontManifest(R"({"faces":[]} garbage)", &error));
        CHECK_FALSE(parseFontManifest(R"({"faces":[]}{"faces":[]})", &error));
    }

    TEST_CASE("font manifest: urls resolve to asset paths") {
        CHECK(fontUrlToAssetPath("/fonts/Brand-Bold.ttf") == "fonts/Brand-Bold.ttf");
        CHECK(fontUrlToAssetPath("./fonts/a.otf?v=3#frag") == "fonts/a.otf");
        CHECK(fontUrlToAssetPath("fonts/b.ttf#x") == "fonts/b.ttf");
        CHECK(fontUrlToAssetPath("//fonts\\c.ttf") == "fonts/c.ttf");
        CHECK(isUnsupportedFontFormat("/fonts/a.woff2?v=1"));
        CHECK(isUnsupportedFontFormat("fonts/A.WOFF"));
        CHECK_FALSE(isUnsupportedFontFormat("fonts/a.ttf"));
        CHECK_FALSE(isUnsupportedFontFormat("a.woff.ttf"));
    }

    TEST_CASE("font manifest: percent escapes in urls are decoded") {
        CHECK(fontUrlToAssetPath("/fonts/My%20Font.ttf") == "fonts/My Font.ttf");
        CHECK(fontUrlToAssetPath("fonts/%e4%b8%ad.ttf") == "fonts/\xe4\xb8\xad.ttf");
        CHECK(fontUrlToAssetPath("a%2") == "a%2");
        CHECK(fontUrlToAssetPath("a%zz.ttf") == "a%zz.ttf");
        CHECK(fontUrlToAssetPath("") == "");
        CHECK(fontUrlToAssetPath("?v=1") == "");
    }
}
