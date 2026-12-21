Texture2D uSrc : register(t0, space2);
SamplerState uSrcSampler : register(s0, space2);
Texture2D uBackdrop : register(t1, space2);
SamplerState uBackdropSampler : register(s1, space2);

cbuffer Effect : register(b0, space3) {
    float4 uInfo;
    float4 uFrame;
    float4 uOffset;
    float4 uParams;
    float4 uBlur;
    float4 uClamp;
    float4 uMatrix[5];
    float4 uMaskMatrix;
    float4 uMaskOffset;
    float4 uMaskRadii;
    float4 uPoints[16];
    float4 uShadowColor;
    float4 uShadowOffset;
    float4 uClipInfo;
    float4 uClipMatrix[2];
    float4 uClipOffset[2];
    float4 uClipRadii[2];
};

struct VSOut {
    float4 pos: SV_POSITION;
};

static const int kMaxBlurTaps = 32;
static const int kMaxPoints = 32;

float4 sampleSrc(float2 uv) {
    return uSrc.SampleLevel(uSrcSampler, uv, 0.0);
}

float4 blurPass(float2 uv) {
    float4 acc = sampleSrc(clamp(uv, uClamp.xy, uClamp.zw));
    float total = 1.0;
    int taps = int(uBlur.w + 0.5);
    [loop]
    for (int i = 1; i <= kMaxBlurTaps; ++i) {
        if (i > taps) break;
        float w = exp(-float(i * i) * uBlur.z);
        float2 o = uBlur.xy * float(i);
        acc += w * sampleSrc(clamp(uv + o, uClamp.xy, uClamp.zw));
        acc += w * sampleSrc(clamp(uv - o, uClamp.xy, uClamp.zw));
        total += 2.0 * w;
    }
    return acc / total;
}

float4 applyColorMatrix(float4 c) {
    float4 u = float4(c.a > 0.0 ? c.rgb / c.a : float3(0.0, 0.0, 0.0), c.a);
    float4 r = float4(dot(uMatrix[0], u), dot(uMatrix[1], u), dot(uMatrix[2], u), dot(uMatrix[3], u))
               + uMatrix[4];
    r = saturate(r);
    return float4(r.rgb * r.a, r.a);
}

float4 shadowPass(float2 uv) {
    float2 at = clamp(uv - uShadowOffset.xy, uClamp.xy, uClamp.zw);
    float4 src = sampleSrc(at);
    bool colorMatrix = uParams.w > 0.5;
    bool filtersShadow = uShadowOffset.z > 0.5;
    if (colorMatrix && !filtersShadow) src = applyColorMatrix(src);
    float4 shadow = uShadowColor * src.a;
    return colorMatrix && filtersShadow ? applyColorMatrix(shadow) : shadow;
}

float2 maskPoint(int i) {
    float4 pair = uPoints[i >> 1];
    return ((i & 1) == 0) ? pair.xy : pair.zw;
}

float polygonCoverage(float2 p) {
    int n = int(uInfo.w + 0.5);
    float dist = 1e20;
    int winding = 0;
    int crossings = 0;
    float2 a = maskPoint(n - 1);
    [loop]
    for (int i = 0; i < kMaxPoints; ++i) {
        if (i >= n) break;
        float2 b = maskPoint(i);
        float2 e = b - a;
        float2 w = p - a;
        float t = saturate(dot(w, e) / max(dot(e, e), 1e-12));
        dist = min(dist, length(w - e * t));
        float side = e.x * w.y - e.y * w.x;
        if (a.y <= p.y) {
            if (b.y > p.y && side > 0.0) { winding += 1; crossings += 1; }
        } else {
            if (b.y <= p.y && side < 0.0) { winding -= 1; crossings += 1; }
        }
        a = b;
    }
    bool inside = uInfo.z > 3.5 ? ((crossings & 1) == 1) : (winding != 0);
    float2 fw = fwidth(p);
    float aa = max(length(fw) * 0.7071, 1e-4);
    float sd = inside ? dist : -dist;
    return n < 3 ? 0.0 : saturate(0.5 + sd / aa);
}

float2 toShapeSpace(float2 world, float4 m, float2 offset) {
    return float2(m.x * world.x + m.z * world.y, m.y * world.x + m.w * world.y) + offset;
}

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

float roundedRectCoverage(float2 p, float2 h, float4 radii) {
    float d = sdRoundedBoxPerCorner(p, h, radii);
    return saturate(0.5 - d / max(fwidth(d), 1e-4));
}

float clipCoverage(float2 world) {
    float coverage = 1.0;
    if (uClipInfo.x > 0.5) {
        float2 p = toShapeSpace(world, uClipMatrix[0], uClipOffset[0].xy);
        coverage *= roundedRectCoverage(p, uClipOffset[0].zw, uClipRadii[0]);
    }
    if (uClipInfo.x > 1.5) {
        float2 p = toShapeSpace(world, uClipMatrix[1], uClipOffset[1].xy);
        coverage *= roundedRectCoverage(p, uClipOffset[1].zw, uClipRadii[1]);
    }
    return coverage;
}

float maskCoverage(float2 world) {
    float kind = uInfo.z;
    float coverage = 1.0;
    float2 p = toShapeSpace(world, uMaskMatrix, uMaskOffset.xy);
    [branch] if (kind < 0.5) {
        coverage = 1.0;
    } else if (kind < 1.5) {
        coverage = roundedRectCoverage(p, uMaskOffset.zw, uMaskRadii);
    } else if (kind < 2.5) {
        float2 q = p / max(uMaskOffset.zw, float2(1e-4, 1e-4));
        float f = dot(q, q) - 1.0;
        coverage = saturate(0.5 - f / max(fwidth(f), 1e-4));
    } else {
        coverage = polygonCoverage(p);
    }
    return coverage;
}

float lum(float3 c) {
    return dot(c, float3(0.3, 0.59, 0.11));
}

float3 clipColor(float3 c) {
    float l = lum(c);
    float n = min(c.r, min(c.g, c.b));
    float x = max(c.r, max(c.g, c.b));
    if (n < 0.0) c = l + (c - l) * l / max(l - n, 1e-6);
    if (x > 1.0) c = l + (c - l) * (1.0 - l) / max(x - l, 1e-6);
    return c;
}

float3 setLum(float3 c, float l) {
    return clipColor(c + (l - lum(c)));
}

float sat(float3 c) {
    return max(c.r, max(c.g, c.b)) - min(c.r, min(c.g, c.b));
}

float3 setSat(float3 c, float s) {
    float mn = min(c.r, min(c.g, c.b));
    float range = max(c.r, max(c.g, c.b)) - mn;
    return range > 0.0 ? (c - mn) * s / range : float3(0.0, 0.0, 0.0);
}

float3 hardLight(float3 b, float3 s) {
    float3 m = b * 2.0 * s;
    float3 sc = b + (2.0 * s - 1.0) - b * (2.0 * s - 1.0);
    return lerp(m, sc, (float3)(s > 0.5));
}

float dodge(float b, float s) {
    float v = s >= 1.0 ? 1.0 : min(1.0, b / max(1.0 - s, 1e-6));
    return b <= 0.0 ? 0.0 : v;
}

float burn(float b, float s) {
    float v = s <= 0.0 ? 0.0 : 1.0 - min(1.0, (1.0 - b) / max(s, 1e-6));
    return b >= 1.0 ? 1.0 : v;
}

float softLight(float b, float s) {
    float d = b <= 0.25 ? ((16.0 * b - 12.0) * b + 4.0) * b : sqrt(b);
    float low = b - (1.0 - 2.0 * s) * b * (1.0 - b);
    float high = b + (2.0 * s - 1.0) * (d - b);
    return s <= 0.5 ? low : high;
}

float3 blendColor(float3 b, float3 s, int mode) {
    float3 r = s;
    [branch] switch (mode) {
        case 1: r = b + s - b * s; break;
        case 2: r = b * s; break;
        case 3: r = min(b + s, float3(1.0, 1.0, 1.0)); break;
        case 4: r = hardLight(s, b); break;
        case 5: r = min(b, s); break;
        case 6: r = max(b, s); break;
        case 7: r = float3(dodge(b.r, s.r), dodge(b.g, s.g), dodge(b.b, s.b)); break;
        case 8: r = float3(burn(b.r, s.r), burn(b.g, s.g), burn(b.b, s.b)); break;
        case 9: r = hardLight(b, s); break;
        case 10: r = float3(softLight(b.r, s.r), softLight(b.g, s.g), softLight(b.b, s.b)); break;
        case 11: r = abs(b - s); break;
        case 12: r = b + s - 2.0 * b * s; break;
        case 13: r = setLum(setSat(s, sat(b)), lum(b)); break;
        case 14: r = setLum(setSat(b, sat(s)), lum(b)); break;
        case 15: r = setLum(s, lum(b)); break;
        case 16: r = setLum(b, lum(s)); break;
        default: break;
    }
    return r;
}

float4 blendOver(float4 src, float4 dst, int mode) {
    float as = src.a;
    float ab = dst.a;
    float3 cs = as > 0.0 ? src.rgb / as : float3(0.0, 0.0, 0.0);
    float3 cb = ab > 0.0 ? dst.rgb / ab : float3(0.0, 0.0, 0.0);
    float3 mixed = saturate(blendColor(cb, cs, mode));
    float3 rgb = src.rgb * (1.0 - ab) + dst.rgb * (1.0 - as) + as * ab * mixed;
    return float4(rgb, as + ab - as * ab);
}

float4 main(VSOut input) : SV_TARGET {
    float2 uv = (input.pos.xy + uOffset.xy) * uFrame.xy;
    if (uInfo.x < 0.5) {
        return blurPass(uv);
    }

    float2 device = input.pos.xy;
    if (uFrame.w > 0.5) device.y = uFrame.z - device.y;
    device += uOffset.zw;
    float2 world = device * uParams.xy;
    float coverage = maskCoverage(world) * clipCoverage(world);
    if (uInfo.x > 1.5) {
        return shadowPass(uv) * coverage * uParams.z;
    }

    float4 src = sampleSrc(uv);
    if (uParams.w > 0.5) src = applyColorMatrix(src);
    src *= coverage * uParams.z;

    int mode = int(uInfo.y + 0.5);
    if (mode == 0) {
        return src;
    }

    return blendOver(src, uBackdrop.SampleLevel(uBackdropSampler, uv, 0.0), mode);
}
