#include <doctest/doctest.h>

#include "effect_uniforms_fixture.h"

#include "render/backend/effect_uniforms.h"

namespace creact::test {
    TEST_CASE("effect blur uniforms: a blur under a quarter device pixel is skipped, on the larger scale") {
        CHECK_FALSE(effectBlurs(blurOf(0.2f), kFrame));
        CHECK(effectBlurs(blurOf(0.25f), kFrame));
        CHECK(effectBlurs(blurOf(0.2f), scaled(1.0f, 1.5f)));
    }

    TEST_CASE("effect blur uniforms: large blurs halve the resolution until the kernel reads every texel") {
        CHECK(blurDownsampleLevels(kFrame, 10.0f) == 0);
        CHECK(blurDownsampleLevels(kFrame, 11.0f) == 1);
        CHECK(blurDownsampleLevels(kFrame, 30.0f) == 2);
        CHECK(blurDownsampleLevels(scaled(2.0f, 1.0f), 20.0f) == 2);
        CHECK(blurDownsampleLevels(kFrame, 1e6f) == 6);
    }

    TEST_CASE("effect blur uniforms: blurReach covers every tap plus one texel for filtering, per axis") {
        const BlurReach small = blurReach(scaled(1.0f, 2.0f), 2.0f);
        CHECK(small.x == 7);
        CHECK(small.y == 13);
        CHECK(blurReach(kFrame, 100.0f).x == 301);
    }

    TEST_CASE("effect blur uniforms: a large blur on the downsampled frame steps at most one texel per tap") {
        for (const float sigma: {11.0f, 30.0f, 200.0f}) {
            CAPTURE(sigma);
            const int levels = blurDownsampleLevels(kFrame, sigma);
            REQUIRE(levels > 0);
            const EffectFrame reduced = downsampledFrame(kFrame, levels);
            const ScissorRect region = downsampledRegion(ScissorRect{0, 0, 100, 50}, levels);
            const EffectUniforms across = blurPassUniforms(reduced, region, BlurAxis::Horizontal, sigma);
            const EffectUniforms down = blurPassUniforms(reduced, region, BlurAxis::Vertical, sigma);
            CHECK(across.blur[0] * float(reduced.width) == doctest::Approx(1.0f));
            CHECK(down.blur[1] * float(reduced.height) == doctest::Approx(1.0f));
        }
    }

    TEST_CASE("effect blur uniforms: a small blur steps one texel per tap") {
        const EffectUniforms u = blurPassUniforms(kFrame, ScissorRect{0, 0, 100, 50}, BlurAxis::Horizontal, 2.0f);
        CHECK(u.info[0] == kEffectModeBlur);
        CHECK(u.blur[0] == doctest::Approx(1.0f / 100.0f));
        CHECK(u.blur[1] == 0.0f);
        CHECK(u.blur[2] == doctest::Approx(1.0f / 8.0f));
        CHECK(u.blur[3] == 6.0f);
    }

    TEST_CASE("effect blur uniforms: a large blur spreads the tap budget over three sigmas") {
        const EffectUniforms u = blurPassUniforms(kFrame, ScissorRect{0, 0, 100, 50}, BlurAxis::Horizontal, 100.0f);
        CHECK(u.blur[3] == float(kEffectBlurTapBudget));
        CHECK(u.blur[0] * 100.0f * u.blur[3] == doctest::Approx(300.0f));
    }

    TEST_CASE("effect blur uniforms: a vertical pass steps in rows only") {
        const EffectUniforms u = blurPassUniforms(kFrame, ScissorRect{0, 0, 100, 50}, BlurAxis::Vertical, 2.0f);
        CHECK(u.blur[0] == 0.0f);
        CHECK(u.blur[1] == doctest::Approx(1.0f / 50.0f));
    }

    TEST_CASE("effect blur uniforms: blur samples are clamped half a texel inside the region") {
        const ScissorRect region{10, 5, 30, 10};
        const EffectUniforms top = blurPassUniforms(kFrame, region, BlurAxis::Horizontal, 2.0f);
        CHECK(top.clampRect[0] == doctest::Approx(10.5f / 100.0f));
        CHECK(top.clampRect[1] == doctest::Approx(5.5f / 50.0f));
        CHECK(top.clampRect[2] == doctest::Approx(39.5f / 100.0f));
        CHECK(top.clampRect[3] == doctest::Approx(14.5f / 50.0f));

        const EffectUniforms flipped = blurPassUniforms(EffectFrame{100, 50, 1.0f, 1.0f, true}, region,
                                                        BlurAxis::Horizontal, 2.0f);
        CHECK(flipped.clampRect[1] == doctest::Approx(35.5f / 50.0f));
        CHECK(flipped.clampRect[3] == doctest::Approx(44.5f / 50.0f));
    }

    TEST_CASE("effect blur uniforms: a zero-size region keeps the clamp rect ordered") {
        const EffectUniforms u = blurPassUniforms(kFrame, ScissorRect{10, 10, 0, 0}, BlurAxis::Vertical, 2.0f);
        CHECK(u.clampRect[2] >= u.clampRect[0]);
        CHECK(u.clampRect[3] >= u.clampRect[1]);
    }

    TEST_CASE("effect blur uniforms: a downsampled blur reads an aligned work rect and samples only inside it") {
        const ScissorRect region{3, 5, 50, 30};
        const ScissorRect draw{10, 10, 20, 10};
        const DownsampledBlur plan = planDownsampledBlur(kFrame, region, draw, 30.0f, 2);
        CHECK(plan.work.x % 4 == 0);
        CHECK(plan.work.y % 4 == 0);
        CHECK(plan.work.x + plan.work.w <= kFrame.width);
        CHECK(plan.reduced.width == 50);
        CHECK(plan.reduced.scaleX == doctest::Approx(0.25f));
        CHECK(plan.visible == downsampledRegion(draw, 2));
        CHECK(intersect(plan.region, downsampledRegion(plan.work, 2)) == plan.region);
        CHECK(blurRows(kFrame, region, draw, 2.0f) == ScissorRect{10, 5, 20, 22});
    }
}
