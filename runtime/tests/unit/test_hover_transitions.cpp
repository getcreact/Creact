#include "router_harness.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace {
        constexpr const char *kButton = R"("alignItems":"center","borderRadius":7,"borderWidth":1,)"
                                        R"("flexDirection":"row","paddingX":14,"paddingY":8,)"
                                        R"("transition":"opacity 120ms ease 0s, transform 120ms ease 0s")";
        constexpr const char *kChip = R"("borderRadius":999,"borderWidth":1,"flexDirection":"row",)"
                                      R"("gap":6,"paddingX":9,"paddingY":3,"transition":"transform 120ms ease 0s")";

        std::string styleOf(const std::string &base) {
            return "{" + base + "}";
        }

        std::string hoveredStyleOf(const std::string &base, const std::string &hover) {
            return "{" + base + "," + hover + "}";
        }

        void runTransitionsFrom(RouterTree &f, double startMs) {
            for (int frame = 0; frame <= 12; ++frame) f.layout.tickAnimations(startMs + frame * 20.0);
        }
    }

    TEST_CASE("hover transitions: a hover variant's opacity reaches the node's paint state") {
        RouterTree f;
        PrimitiveNode *button = f.add(f.root, styleOf(kButton));
        f.settle();

        f.props(button, hoveredStyleOf(kButton, R"("opacity":0.85)"));
        runTransitionsFrom(f, 1000.0);

        CHECK(button->paint.opacity == doctest::Approx(0.85f));
    }

    TEST_CASE("hover transitions: a hover variant's transform reaches the node's paint state") {
        RouterTree f;
        PrimitiveNode *chip = f.add(f.root, styleOf(kChip));
        f.settle();

        f.props(chip, hoveredStyleOf(kChip, R"J("transform":"scale(1.04, 1.04)")J"));
        runTransitionsFrom(f, 1000.0);

        CHECK(chip->paint.transform.a == doctest::Approx(1.04f));
        CHECK(chip->paint.transform.d == doctest::Approx(1.04f));
    }

    TEST_CASE("hover transitions: an absent prop leaves paint state alone and an explicit null clears it") {
        RouterTree f;
        PrimitiveNode *button = f.add(f.root, styleOf(kButton));
        f.settle();
        f.props(button, hoveredStyleOf(kButton, R"("opacity":0.85)"));
        runTransitionsFrom(f, 1000.0);
        REQUIRE(button->paint.opacity == doctest::Approx(0.85f));

        f.props(button, styleOf(kButton));
        runTransitionsFrom(f, 2000.0);
        CHECK(button->paint.opacity == doctest::Approx(0.85f));

        f.props(button, R"({"opacity":null})");
        runTransitionsFrom(f, 3000.0);
        CHECK(button->paint.opacity == doctest::Approx(1.0f));
    }
}
