#include <doctest/doctest.h>

#include "effect_uniforms_fixture.h"

#include "render/backend/effect_uniforms.h"

namespace creact::test {
    TEST_CASE("effect uniforms: the blend mode goes to the shader only when it blends there") {
        LayerEffect e;
        e.blend = BlendMode::Multiply;
        CHECK(compositeUniforms(kFrame, e, kWhole, kWhole, false, ClipUniforms{}).info[1] == 0.0f);
        CHECK(compositeUniforms(kFrame, e, kWhole, kWhole, true, ClipUniforms{}).info[1] ==
              float(static_cast<int>(BlendMode::Multiply)));
        CHECK(compositeUniforms(kFrame, e, kWhole, kWhole, false, ClipUniforms{}).info[0] == kEffectModeComposite);
    }

    TEST_CASE("effect uniforms: opacity is clamped and a zero scale inverts to one") {
        LayerEffect e;
        e.opacity = 1.5f;
        const EffectUniforms u = compositeUniforms(EffectFrame{100, 50, 0.0f, 2.0f, false}, e, kWhole, kWhole, false,
                                                   ClipUniforms{});
        CHECK(u.params[2] == 1.0f);
        CHECK(u.params[0] == 1.0f);
        CHECK(u.params[1] == 0.5f);
    }

    TEST_CASE("effect uniforms: colour matrix rows land in matrix[0..3], the offset column in matrix[4]") {
        LayerEffect e;
        e.colorMatrix = true;
        for (int i = 0; i < 20; ++i) e.matrix[i] = float(i);
        const EffectUniforms u = compositeUniforms(kFrame, e, kWhole, kWhole, false, ClipUniforms{});
        CHECK(u.params[3] == 1.0f);
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) CHECK(u.matrix[row][col] == float(row * 5 + col));
            CHECK(u.matrix[4][row] == float(row * 5 + 4));
        }
    }

    TEST_CASE("effect uniforms: mask points are capped and packed two per vec4") {
        LayerEffect e;
        e.mask.kind = MaskKind::PolygonEvenOdd;
        e.mask.pointCount = 40;
        for (int i = 0; i < kMaxMaskPoints; ++i) {
            e.mask.points[i][0] = float(i);
            e.mask.points[i][1] = float(100 + i);
        }
        const EffectUniforms u = compositeUniforms(kFrame, e, kWhole, kWhole, false, ClipUniforms{});
        CHECK(u.info[2] == float(static_cast<int>(MaskKind::PolygonEvenOdd)));
        CHECK(u.info[3] == float(kMaxMaskPoints));
        CHECK(u.points[0][0] == 0.0f);
        CHECK(u.points[0][1] == 100.0f);
        CHECK(u.points[0][2] == 1.0f);
        CHECK(u.points[0][3] == 101.0f);
        CHECK(u.points[kMaxMaskPoints / 2 - 1][3] == float(100 + kMaxMaskPoints - 1));
    }

    TEST_CASE("effect uniforms: the composite carries the shaped clips of its ancestors") {
        ClipUniforms clip;
        clip.info[0] = 1.0f;
        clip.offset[0][2] = 40.0f;
        clip.radii[0][3] = 12.0f;
        const EffectUniforms u = compositeUniforms(kFrame, LayerEffect{}, kWhole, kWhole, false, clip);
        CHECK(u.clip.info[0] == 1.0f);
        CHECK(u.clip.offset[0][2] == 40.0f);
        CHECK(u.clip.radii[0][3] == 12.0f);
        CHECK(blurPassUniforms(kFrame, ScissorRect{0, 0, 10, 10}, BlurAxis::Horizontal, 2.0f).clip.info[0] == 0.0f);
    }

    TEST_CASE("effect uniforms: a layer shadow samples its offset in texels, flipped for a bottom-up frame") {
        const LayerEffect e = shadowOf(10.0f, 5.0f, 0.0f);
        const EffectUniforms down = shadowUniforms(scaled(2.0f, 2.0f), e, kWhole, kWhole, ScissorRect{0, 0, 100, 50},
                                                   ClipUniforms{});
        CHECK(down.info[0] == kEffectModeShadow);
        CHECK(down.shadowOffset[0] == doctest::Approx(20.0f / 100.0f));
        CHECK(down.shadowOffset[1] == doctest::Approx(10.0f / 50.0f));
        CHECK(down.shadowColor[2] == doctest::Approx(1.0f));

        const EffectUniforms up = shadowUniforms(EffectFrame{100, 50, 2.0f, 2.0f, true}, e, kWhole, kWhole,
                                                 ScissorRect{0, 0, 100, 50}, ClipUniforms{});
        CHECK(up.shadowOffset[1] == doctest::Approx(-10.0f / 50.0f));
        CHECK(up.shadowOffset[2] == 0.0f);

        LayerEffect filtered = e;
        filtered.shadow.filtered = true;
        CHECK(shadowUniforms(kFrame, filtered, kWhole, kWhole, ScissorRect{0, 0, 100, 50}, ClipUniforms{})
                  .shadowOffset[2] == 1.0f);
    }

    TEST_CASE("effect uniforms: a layer shadow blurs the pixels its offset reads, inside the region") {
        const ScissorRect source = shadowSource(ScissorRect{40, 20, 10, 10}, ScissorRect{0, 0, 100, 50}, kFrame,
                                                shadowOf(10.0f, 5.0f, 2.0f).shadow);
        CHECK(source == ScissorRect{29, 14, 12, 12});
        CHECK(shadowSource(ScissorRect{0, 0, 10, 10}, ScissorRect{0, 0, 100, 50}, kFrame,
                           shadowOf(30.0f, 0.0f, 2.0f).shadow)
                  .empty());
    }

    TEST_CASE("effect uniforms: a layer shadow blurs only when it has one and its sigma reaches the device") {
        CHECK(shadowBlurs(shadowOf(0.0f, 0.0f, 2.0f), kFrame));
        CHECK_FALSE(shadowBlurs(shadowOf(0.0f, 0.0f, 0.1f), kFrame));
        CHECK_FALSE(shadowBlurs(blurOf(2.0f), kFrame));
    }

    TEST_CASE("effect uniforms: a composite maps destination pixels onto a source target with another origin") {
        const EffectTarget layer{20, 10, 64, 64};
        const EffectTarget parent{4, 2, 128, 64};
        const EffectUniforms top = compositeUniforms(kFrame, LayerEffect{}, layer, parent, false, ClipUniforms{});
        CHECK(top.frame[0] == doctest::Approx(1.0f / 64.0f));
        CHECK(top.frame[1] == doctest::Approx(1.0f / 64.0f));
        CHECK(top.offset[0] == -16.0f);
        CHECK(top.offset[1] == -8.0f);
        CHECK(top.offset[2] == 4.0f);
        CHECK(top.offset[3] == 2.0f);

        const EffectUniforms bottomUp = compositeUniforms(EffectFrame{100, 50, 1.0f, 1.0f, true}, LayerEffect{}, layer,
                                                          parent, false, ClipUniforms{});
        CHECK(bottomUp.offset[0] == -16.0f);
        CHECK(bottomUp.offset[1] == float((10 + 64) - (2 + 64)));
        CHECK(bottomUp.frame[2] == 64.0f);
        CHECK(bottomUp.frame[3] == 1.0f);
    }

    TEST_CASE("effect uniforms: a layer shadow on an offset target clamps and steps in that target's texels") {
        const EffectTarget layer{20, 10, 64, 32};
        const EffectUniforms u = shadowUniforms(kFrame, shadowOf(8.0f, 4.0f, 0.0f), layer, kWhole,
                                                ScissorRect{20, 10, 64, 32}, ClipUniforms{});
        CHECK(u.shadowOffset[0] == doctest::Approx(8.0f / 64.0f));
        CHECK(u.shadowOffset[1] == doctest::Approx(4.0f / 32.0f));
        CHECK(u.clampRect[0] == doctest::Approx(0.5f / 64.0f));
        CHECK(u.clampRect[1] == doctest::Approx(0.5f / 32.0f));
        CHECK(u.clampRect[2] == doctest::Approx(63.5f / 64.0f));
        CHECK(u.clampRect[3] == doctest::Approx(31.5f / 32.0f));
    }
}
