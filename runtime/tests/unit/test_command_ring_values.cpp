#include <doctest/doctest.h>

#include "skipped_cases.h"

#include "ring_twin_fixture.h"
#include "scoped_numeric_locale.h"

#include "diagnostics/log.h"
#include "protocol/command_ring.h"

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        void checkSameTrees(RingTwins &twins) {
            twins.settle();
            const Diff diff = twins.diff();
            CHECK_MESSAGE(diff.same, "at " << diff.path << ": " << diff.what);
        }

        std::string longText() {
            std::string text;
            for (int i = 0; i < 40; ++i) text += "long text " + std::to_string(i) + " ";

            return text;
        }

        std::vector<double> quarterSteps(int count) {
            std::vector<double> numbers;
            for (int i = 0; i < count; ++i) numbers.push_back(i * 0.25);

            return numbers;
        }

        std::string jsonNumbers(const std::vector<double> &numbers) {
            std::string json;
            for (const double n: numbers) json += (json.empty() ? "" : ",") + std::to_string(n);

            return json;
        }
    }

    TEST_CASE("command ring: value type tags decode to the same PropValues as JSON") {
        RingTwins twins;
        RingEncoder e;
        e.beginProps(1);
        e.i32(twins.key("width"), 120);
        e.f64(twins.key("opacity"), 0.35);
        e.strId(twins.key("flexDirection"), valueId(twins.decoder, "row"));
        e.utf8(twins.key("backgroundColor"), "#3b82f6");
        e.boolean(twins.key("focused"), true);
        e.utf8(twins.key("text"), "hello \xC3\xA9\xC3\xBC world");
        e.numArr(twins.key("uv"), {0.0, 0.0, 0.5, 0.25});
        e.f32(twins.key("zIndex"), 2.5f);
        e.endProps();
        REQUIRE(twins.decode(e));

        twins.setJson("{\"width\":120,\"opacity\":0.35,\"flexDirection\":\"row\","
                      "\"backgroundColor\":\"#3b82f6\",\"focused\":true,"
                      "\"text\":\"hello \xC3\xA9\xC3\xBC world\","
                      "\"uv\":[0,0,0.5,0.25],\"zIndex\":2.5}");

        checkSameTrees(twins);
        CHECK(twins.decoded()->layout.w == doctest::Approx(120.0f));
    }

    TEST_CASE("command ring: a list on a prop that takes none is ignored with a warning") {
        diag::resetWarnOnce("ring-list:");
        RingTwins twins;
        RingEncoder e;
        e.beginProps(1);
        e.numArr(twins.key("opacity"), {0.5});
        e.strArr(twins.key("flexDirection"), {valueId(twins.decoder, "row")});
        e.endProps();
        REQUIRE(twins.decode(e));

        CHECK(diag::warnOnceCount("ring-list:") == 2);
        diag::resetWarnOnce("ring-list:");
    }

    TEST_CASE("command ring: null entries are dropped exactly like JSON nulls") {
        RingTwins twins;
        RingEncoder e;
        e.beginProps(1);
        e.i32(twins.key("width"), 64);
        e.null(twins.key("height"));
        e.endProps();
        REQUIRE(twins.decode(e));
        twins.setJson("{\"width\":64,\"height\":null}");

        checkSameTrees(twins);
        CHECK(twins.decoded()->layout.w == doctest::Approx(64.0f));
    }

    TEST_CASE("command ring: DEFINE_KEY interns keys and values the static table lacks") {
        RingTwins twins;
        const uint32_t key = ring::kDynamicKeyBase;
        const uint32_t value = ring::kDynamicValueBase;

        RingEncoder e;
        e.define(ring::DefineKind::PropKey, key, "aVeryUnusualPropertyName");
        e.define(ring::DefineKind::Value, value, "some-computed-keyword");
        e.beginProps(1);
        e.strId(uint16_t(key), value);
        e.endProps();

        ring::DecodeStats st;
        REQUIRE(twins.decode(e, &st));
        CHECK(st.defineKeys == 2);
        CHECK(twins.decoder.keyName(key) == "aVeryUnusualPropertyName");
        CHECK(twins.decoder.valueText(value) == "some-computed-keyword");

        twins.setJson("{\"aVeryUnusualPropertyName\":\"some-computed-keyword\"}");
        checkSameTrees(twins);

        RingEncoder reuse;
        reuse.beginProps(1);
        reuse.strId(uint16_t(key), value);
        reuse.endProps();
        ring::DecodeStats reuseStats;
        REQUIRE(twins.decode(reuse, &reuseStats));
        CHECK(reuseStats.defineKeys == 0);
        CHECK(reuse.buf.size() == 16);
    }

    TEST_CASE("command ring: a CSS colour name on a non-colour key stays a string") {
        RingTwins twins("text");
        const uint32_t tanValue = ring::kDynamicValueBase;

        RingEncoder e;
        e.define(ring::DefineKind::Value, tanValue, "Tan");
        e.beginProps(1);
        e.strId(twins.key("fontFamily"), tanValue);
        e.utf8(twins.key("text"), "Plum");
        e.utf8(twins.key("color"), "Tan");
        e.endProps();
        REQUIRE(twins.decode(e));
        twins.setJson("{\"fontFamily\":\"Tan\",\"text\":\"Plum\",\"color\":\"Tan\"}");

        const Color tan = Color::parseCSS("tan").value();
        for (const PrimitiveNode *n: {twins.decoded(), twins.parsed()}) {
            CHECK(n->paint.fontFamily == "Tan");
            CHECK(n->paint.textValue == "Plum");
            CHECK(n->paint.textColor.r == doctest::Approx(tan.r));
        }

        checkSameTrees(twins);
    }

    TEST_CASE("command ring: long-form entries decode like their JSON twins") {
        RingTwins twins("text");
        const std::string text = longText();
        REQUIRE(text.size() > 255);
        const std::vector<double> numbers = quarterSteps(300);

        std::vector<uint32_t> classIds;
        std::string classesJSON;
        RingEncoder e;
        for (uint32_t i = 0; i < 260; ++i) {
            const std::string name = "c" + std::to_string(i);
            e.define(ring::DefineKind::Value, ring::kDynamicValueBase + i, name);
            classIds.push_back(ring::kDynamicValueBase + i);
            classesJSON += std::string(i ? "," : "") + "\"" + name + "\"";
        }
        e.beginProps(1);
        e.utf8(twins.key("text"), text);
        e.utf8(twins.key("placeholder"), "");
        e.numArr(twins.key("uv"), numbers);
        e.strArr(twins.key("class"), classIds);
        e.endProps();
        ring::DecodeStats st;
        REQUIRE_MESSAGE(twins.decode(e, &st), st.error);

        twins.setJson("{\"text\":\"" + text + "\",\"placeholder\":\"\",\"uv\":[" + jsonNumbers(numbers) +
                      "],\"class\":[" + classesJSON + "]}");

        CHECK(twins.decoded()->paint.textValue == text);
        CHECK(twins.decoded()->media().uvW == doctest::Approx(0.5f));
        checkSameTrees(twins);
    }

    TEST_CASE("command ring: number arrays pack the same text under a comma-decimal C locale") {
        ScopedNumericLocale commaDecimals;
        if (!commaDecimals.active()) {
            CREACT_SKIP_CASE(Locale, "no comma-decimal locale installed");
        }

        RingTwins twins("image");
        RingEncoder e;
        e.beginProps(1);
        e.numArr(twins.key("uv"), {0.0, 0.0, 0.5, 0.25});
        e.endProps();
        REQUIRE(twins.decode(e));

        CHECK(twins.decoded()->media().uvW == doctest::Approx(0.5f));
        CHECK(twins.decoded()->media().uvH == doctest::Approx(0.25f));
    }
}
