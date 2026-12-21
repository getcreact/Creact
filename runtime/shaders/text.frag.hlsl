Texture2D<float> uAtlas : register(t0, space2);
SamplerState uSamp : register(s0, space2);
Texture2D<float4> uColorAtlas : register(t1, space2);
SamplerState uColorSamp : register(s1, space2);

static const float kStemDarkeningGamma = 0.45;

struct VSOut {
    float4 pos: SV_POSITION;
    float2 vUV: TEXCOORD0;
    float4 vColor: TEXCOORD1;
    float4 vUVRect: TEXCOORD2;
    float4 vBlurStep: TEXCOORD3;
    float2 vWorld: TEXCOORD4;
};

cbuffer Clip : register(b0, space3) {
    float4 uClipInfo;
    float4 uClipMatrix[2];
    float4 uClipOffset[2];
    float4 uClipRadii[2];
};

float4 cornerAt(float2 p, float2 b, float4 rx, float4 ry) {
    float2 lo = b + p;
    float2 hi = b - p;
    if (lo.x < rx.x && lo.y < ry.x) return float4(lo.x, lo.y, rx.x, ry.x);
    if (hi.x < rx.y && lo.y < ry.y) return float4(hi.x, lo.y, rx.y, ry.y);
    if (hi.x < rx.z && hi.y < ry.z) return float4(hi.x, hi.y, rx.z, ry.z);
    if (lo.x < rx.w && hi.y < ry.w) return float4(lo.x, hi.y, rx.w, ry.w);
    return float4(0.0, 0.0, 0.0, 0.0);
}

float sdSharpBox(float2 p, float2 b) {
    float2 q = abs(p) - b;
    return min(max(q.x, q.y), 0.0) + length(max(q, float2(0.0, 0.0)));
}

float sdRoundedBoxPerCorner(float2 p, float2 b, float4 radii) {
    float box = sdSharpBox(p, b);
    float4 corner = cornerAt(p, b, radii, radii);
    if (corner.z <= 0.0) return box;
    float2 q = corner.zw - corner.xy;
    return max(box, min(max(q.x, q.y), 0.0) + length(max(q, float2(0.0, 0.0))) - corner.z);
}

float clipShapeCoverage(float2 world, float4 m, float4 o, float4 radii) {
    float2 p = float2(m.x * world.x + m.z * world.y, m.y * world.x + m.w * world.y) + o.xy;
    float d = sdRoundedBoxPerCorner(p, o.zw, radii);
    return saturate(0.5 - d / max(fwidth(d), 1e-4));
}

float clipCoverage(float2 world) {
    float coverage = 1.0;
    if (uClipInfo.x > 0.5) {
        coverage *= clipShapeCoverage(world, uClipMatrix[0], uClipOffset[0], uClipRadii[0]);
    }
    if (uClipInfo.x > 1.5) {
        coverage *= clipShapeCoverage(world, uClipMatrix[1], uClipOffset[1], uClipRadii[1]);
    }
    return coverage;
}


float glyphCoverage(float2 uv, float paint) {
    return paint > 0.5 ? uColorAtlas.SampleLevel(uColorSamp, uv, 0).a : uAtlas.SampleLevel(uSamp, uv, 0);
}

float4 main(VSOut input) : SV_TARGET {
    float coverage = clipCoverage(input.vWorld);
    float blur = input.vBlurStep.x;
    float paint = input.vBlurStep.w;

    if (blur <= 0.5) {
        if (paint > 0.5 && paint < 1.5) {
            return uColorAtlas.SampleLevel(uColorSamp, input.vUV, 0) * input.vColor * coverage;
        }
        float a = saturate(glyphCoverage(input.vUV, paint));
        float shaped = paint > 0.5 ? a : pow(a, kStemDarkeningGamma);
        return input.vColor * shaped * coverage;
    }

    float2 uvPerPx = input.vBlurStep.yz;
    float2 uvMin = input.vUVRect.xy;
    float2 uvMax = input.vUVRect.xy + input.vUVRect.zw;

    float sigma = max(blur * 0.5, 1.0);
    float twoSigma2 = 2.0 * sigma * sigma;
    float stepPx = max(blur * 0.25, 0.5);
    float2 stepUV = uvPerPx * stepPx;

    float accum = 0.0;
    float wsum = 0.0;
    for (int j = -6; j <= 6; ++j) {
        for (int i = -6; i <= 6; ++i) {
            float dx = float(i) * stepPx;
            float dy = float(j) * stepPx;
            float w = exp(-(dx * dx + dy * dy) / twoSigma2);
            float2 uv = input.vUV + float2(float(i), float(j)) * stepUV;
            float inside = (uv.x >= uvMin.x && uv.x <= uvMax.x &&
                            uv.y >= uvMin.y && uv.y <= uvMax.y)
                               ? 1.0
                               : 0.0;
            float ax = glyphCoverage(clamp(uv, uvMin, uvMax), paint) * inside;
            accum += ax * w;
            wsum += w;
        }
    }

    float a = (wsum > 0.0) ? (accum / wsum) : 0.0;
    return input.vColor * a * coverage;
}
