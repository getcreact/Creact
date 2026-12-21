#ifndef CREACT_TESTS_UNIT_GL_PAINT_FIXTURE_H
#define CREACT_TESTS_UNIT_GL_PAINT_FIXTURE_H

#include "render/primitive_node.h"
#include "render/style/color.h"
#include "render/style/shadow_parser.h"

#include <array>

namespace creact::test {
    constexpr creact::Color kBackground{10 / 255.0f, 20 / 255.0f, 30 / 255.0f, 1.0f};
    constexpr creact::Color kRed{1.0f, 0.0f, 0.0f, 1.0f};
    constexpr creact::Color kGreen{0.0f, 1.0f, 0.0f, 1.0f};
    constexpr creact::Color kWhite{1.0f, 1.0f, 1.0f, 1.0f};

    constexpr std::array<int, 3> kBackgroundPixel{10, 20, 30};
    constexpr std::array<int, 3> kRedPixel{255, 0, 0};
    constexpr std::array<int, 3> kGreenPixel{0, 255, 0};
    constexpr std::array<int, 3> kBluePixel{0, 0, 255};
    constexpr std::array<int, 3> kWhitePixel{255, 255, 255};
    constexpr std::array<int, 3> kBlackPixel{0, 0, 0};

    inline void addBlackShadow(creact::PrimitiveNode &node, float blur, float spread, bool inset) {
        creact::ShadowSpec &shadow = node.paint.editDecor().boxShadow[0];
        shadow.present = true;
        shadow.inset = inset;
        shadow.blur = blur;
        shadow.spread = spread;
        shadow.r = shadow.g = shadow.b = 0.0f;
        shadow.a = 1.0f;
    }
}

#endif
