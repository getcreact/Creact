Texture2D uImage : register(t0, space2);
SamplerState uSamp : register(s0, space2);

struct VSOut {
    float4 pos: SV_POSITION;
    float2 vUV: TEXCOORD0;
    float4 vTint: TEXCOORD1;
    float2 vWorld: TEXCOORD2;
    float vPremultiplied: TEXCOORD3;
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


float4 main(VSOut input) : SV_TARGET {
    float coverage = clipCoverage(input.vWorld);
    float4 c = uImage.Sample(uSamp, input.vUV);
    if (input.vPremultiplied < 0.5) {
        c.rgb *= c.a;
    }
    return c * input.vTint * coverage;
}
