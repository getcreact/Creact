struct VSOut {
    float4 pos: SV_POSITION;
    float2 vUV: TEXCOORD0;
    nointerpolation float4 vFill: COLOR0;
    nointerpolation float4 vBorder: COLOR1;
    nointerpolation float4 vParams: TEXCOORD1;
    nointerpolation float4 vGradDS: TEXCOORD2;
    nointerpolation float4 vGradS23: TEXCOORD3;
    nointerpolation float4 vGradC0: TEXCOORD4;
    nointerpolation float4 vGradC1: TEXCOORD5;
    nointerpolation float4 vGradC2: TEXCOORD6;
    nointerpolation float4 vGradC3: TEXCOORD7;
    nointerpolation float4 vBlur: TEXCOORD9;
    nointerpolation float4 vRadii: TEXCOORD10;
    float2 vWorld: TEXCOORD11;
    nointerpolation float2 vGradExtra: TEXCOORD12;
};

cbuffer Clip : register(b0, space3) {
    float4 uClipInfo;
    float4 uClipMatrix[2];
    float4 uClipOffset[2];
    float4 uClipRadii[2];
};

cbuffer Gradient : register(b1, space3) {
    float4 uGradInfo;
    float4 uGradColors[32];
    float4 uGradOffsets[8];
};

float boxModP(float a, float b) {
    return a - b * floor(a / b);
}

float cornerRadius(float2 p, float4 radii) {
    return (p.x > 0.0) ? ((p.y > 0.0) ? radii.z : radii.y) : ((p.y > 0.0) ? radii.w : radii.x);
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

float sdEllipticBox(float2 p, float2 b, float4 rx, float4 ry) {
    float4 corner = cornerAt(p, b, rx, ry);
    float2 c = corner.zw - corner.xy;
    if (c.x > 0.0 && c.y > 0.0 && corner.z > 0.0 && corner.w > 0.0) {
        float k = length(c / corner.zw);
        return (k - 1.0) * min(corner.z, corner.w);
    }
    return sdSharpBox(p, b);
}

float4 cssScaledRadii(float4 radii, float2 size) {
    float4 r = max(radii, float4(0.0, 0.0, 0.0, 0.0));
    float4 sums = max(float4(r.x + r.y, r.y + r.z, r.z + r.w, r.w + r.x), float4(1e-6, 1e-6, 1e-6, 1e-6));
    float4 fits = float4(size.x, size.y, size.x, size.y) / sums;
    return r * min(1.0, min(min(fits.x, fits.y), min(fits.z, fits.w)));
}

float coverageOf(float d) {
    return clamp(0.5 - d / max(fwidth(d), 1e-4), 0.0, 1.0);
}

float clipShapeCoverage(float2 world, float4 m, float4 o, float4 radii) {
    float2 p = float2(m.x * world.x + m.z * world.y, m.y * world.x + m.w * world.y) + o.xy;
    return coverageOf(sdRoundedBoxPerCorner(p, o.zw, radii));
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

float4 sampleStops4(float t, float4 stops, int count, float4 c0, float4 c1, float4 c2, float4 c3) {
    float4 from = c0;
    float4 to = c1;
    float start = stops.x;
    float end = stops.y;
    if (count >= 3 && t > stops.y) {
        from = c1;
        to = c2;
        start = stops.y;
        end = stops.z;
    }
    if (count >= 4 && t > stops.z) {
        from = c2;
        to = c3;
        start = stops.z;
        end = stops.w;
    }
    float u = clamp((t - start) / max(end - start, 1e-6), 0.0, 1.0);
    return lerp(from, to, u);
}

float gradOffsetN(int i) {
    float4 o = uGradOffsets[i / 4];
    int k = i - (i / 4) * 4;
    return (k == 0) ? o.x : ((k == 1) ? o.y : ((k == 2) ? o.z : o.w));
}

float4 sampleStopsN(float t, int count) {
    float4 color = uGradColors[0];
    float lastStop = gradOffsetN(0);
    float4 prevColor = uGradColors[0];
    for (int i = 1; i < 32; i++) {
        if (i >= count) {
            break;
        }
        float off = gradOffsetN(i);
        float4 c = uGradColors[i];
        if (t > lastStop) {
            float u = clamp((t - lastStop) / max(off - lastStop, 1e-6), 0.0, 1.0);
            color = lerp(prevColor, c, u);
        }
        lastStop = off;
        prevColor = c;
    }
    return color;
}

float4 gradientColor(float2 p, float mode, float countSigned, float2 dir, float2 extra, float4 stops,
                   float4 c0, float4 c1, float4 c2, float4 c3) {
    float t = 0.0;
    if (mode > 2.5) {
        float2 q = p - extra;
        float a = atan2(q.x, -q.y) - dir.x;
        t = boxModP(a, 6.28318530718) / 6.28318530718;
    } else if (mode > 1.5) {
        t = length((p - extra) * dir);
    } else {
        t = dot(p, dir) + 0.5;
    }
    int count = int(abs(countSigned) + 0.5);
    bool table = count > 4;
    float first = table ? gradOffsetN(0) : stops.x;
    float last = table ? gradOffsetN(count - 1)
                       : ((count >= 4) ? stops.w : ((count == 3) ? stops.z : stops.y));
    if (countSigned < 0.0 && last - first > 1e-5) {
        t = first + boxModP(t - first, last - first);
    }
    if (table) {
        return sampleStopsN(t, count) * c0;
    }
    return sampleStops4(t, stops, count, c0, c1, c2, c3);
}

float2 boxErf2(float2 x) {
    float2 s = sign(x);
    float2 a = abs(x);
    float2 r = float2(1.0, 1.0) + (float2(0.278393, 0.278393) + (float2(0.230389, 0.230389) + 0.078108 * (a * a)) * a) * a;
    r = r * r;
    return s - s / (r * r);
}

float boxGaussian(float x, float sigma) {
    return exp(-(x * x) / (2.0 * sigma * sigma)) / (2.50662827463 * sigma);
}

float boxShadowX(float x, float y, float sigma, float corner, float2 halfSize) {
    float delta = min(halfSize.y - corner - abs(y), 0.0);
    float curved = halfSize.x - corner + sqrt(max(0.0, corner * corner - delta * delta));
    float2 integral = float2(0.5, 0.5) + 0.5 * boxErf2((float2(x, x) + float2(-curved, curved)) * (0.70710678 / sigma));
    return integral.y - integral.x;
}

float blurredBox(float2 p, float2 center, float2 halfSize, float sigma, float4 radii) {
    float2 q = p - center;
    float corner = min(cornerRadius(q, radii), min(halfSize.x, halfSize.y));
    float low = q.y - halfSize.y;
    float high = q.y + halfSize.y;
    float start = clamp(-3.0 * sigma, low, high);
    float end = clamp(3.0 * sigma, low, high);
    float stepY = (end - start) / 4.0;
    float y = start + stepY * 0.5;
    float value = 0.0;
    for (int i = 0; i < 4; i++) {
        value += boxShadowX(q.x, q.y - y, sigma, corner, halfSize) * boxGaussian(y, sigma) * stepY;
        y += stepY;
    }
    return clamp(value, 0.0, 1.0);
}

int borderStyleOf(float styles, int side) {
    float shifted = floor(styles / ((side == 0) ? 1.0 : ((side == 1) ? 16.0 : ((side == 2) ? 256.0 : 4096.0))));
    return int(shifted - 16.0 * floor(shifted / 16.0) + 0.5);
}

float dashCoverage(float2 pt, float2 hs, float rl, float rr, float w, float u, bool dotted) {
    float xa = -hs.x + rl;
    float xb = hs.x - rr;
    float rml = max(rl - 0.5 * w, 0.0);
    float rmr = max(rr - 0.5 * w, 0.0);
    float s = pt.x;
    if (pt.x < xa && rl > 0.0) {
        float phi = atan2(xa - pt.x, (-hs.y + rl) - pt.y);
        s = xa - phi * rml;
    } else if (pt.x > xb && rr > 0.0) {
        float phi = atan2(pt.x - xb, (-hs.y + rr) - pt.y);
        s = xb + phi * rmr;
    }
    float sStart = (rl > 0.0) ? xa - 0.78539816 * rml : -hs.x;
    float sEnd = (rr > 0.0) ? xb + 0.78539816 * rmr : hs.x;
    float len = max(sEnd - sStart, 1e-3);
    float period = dotted ? 2.0 * w : 6.0 * w;
    float n = max(1.0, floor(len / period + 0.5));
    float P = len / n;
    float phase = (s - sStart) / P;
    float aa = max(fwidth(s), 1e-3);
    if (dotted) {
        float along = (frac(phase + 0.5) - 0.5) * P;
        float across = (u - 0.5) * w;
        float d = length(float2(along, across)) - 0.5 * w;
        return clamp(0.5 - d / aa, 0.0, 1.0);
    }
    float f = frac(phase);
    float edge = min(abs(f - 0.25), abs(f - 0.75)) * P;
    float inside = (f < 0.25 || f > 0.75) ? 1.0 : -1.0;
    return clamp(0.5 + inside * edge / aa, 0.0, 1.0);
}

float4 styledBorder(float2 p, float2 hs, float4 radii, float4 widths, float packedStyles,
                  float4 cTop, float4 cRight, float4 cBottom, float4 cLeft) {
    float dOuter = sdRoundedBoxPerCorner(p, hs, radii);
    float2 innerMin = float2(-hs.x + widths.w, -hs.y + widths.x);
    float2 innerMax = float2(hs.x - widths.y, hs.y - widths.z);
    float2 ic = (innerMin + innerMax) * 0.5;
    float2 ih = max((innerMax - innerMin) * 0.5, float2(0.0, 0.0));
    float4 irx = max(radii - float4(widths.w, widths.y, widths.y, widths.w), float4(0.0, 0.0, 0.0, 0.0));
    float4 iry = max(radii - float4(widths.x, widths.x, widths.z, widths.z), float4(0.0, 0.0, 0.0, 0.0));
    float dInner = sdEllipticBox(p - ic, ih, irx, iry);
    float ring = coverageOf(dOuter) * (1.0 - coverageOf(dInner));
    if (ring <= 0.0) {
        return float4(0.0, 0.0, 0.0, 0.0);
    }

    float big = 1e9;
    float nt = (widths.x > 0.0) ? (p.y + hs.y) / widths.x : big;
    float nr = (widths.y > 0.0) ? (hs.x - p.x) / widths.y : big;
    float nb = (widths.z > 0.0) ? (hs.y - p.y) / widths.z : big;
    float nl = (widths.w > 0.0) ? (p.x + hs.x) / widths.w : big;
    int side = 0;
    float best = nt;
    if (nr < best) { side = 1; best = nr; }
    if (nb < best) { side = 2; best = nb; }
    if (nl < best) { side = 3; best = nl; }

    float4 color = (side == 0) ? cTop : ((side == 1) ? cRight : ((side == 2) ? cBottom : cLeft));
    float w = (side == 0) ? widths.x : ((side == 1) ? widths.y : ((side == 2) ? widths.z : widths.w));
    int style = borderStyleOf(packedStyles, side);
    float u = clamp(-dOuter / max(w, 1e-4), 0.0, 1.0);
    float cov = ring;

    if (style == 2 || style == 3) {
        float2 pt = p;
        float2 hsr = hs;
        float rl = radii.x;
        float rr = radii.y;
        if (side == 1) { pt = float2(p.y, -p.x); hsr = float2(hs.y, hs.x); rl = radii.y; rr = radii.z; }
        if (side == 2) { pt = float2(-p.x, -p.y); rl = radii.z; rr = radii.w; }
        if (side == 3) { pt = float2(-p.y, p.x); hsr = float2(hs.y, hs.x); rl = radii.w; rr = radii.x; }
        cov *= dashCoverage(pt, hsr, rl, rr, w, u, style == 3);
    } else if (style == 4 && w >= 3.0) {
        float aa = max(fwidth(dOuter), 1e-4) / max(w, 1e-4);
        float outerBand = clamp((1.0 / 3.0 - u) / aa + 0.5, 0.0, 1.0);
        float innerBand = clamp((u - 2.0 / 3.0) / aa + 0.5, 0.0, 1.0);
        cov *= max(outerBand, innerBand);
    } else if (style >= 5) {
        bool topLeft = side == 0 || side == 3;
        bool outerHalf = u < 0.5;
        bool dark = false;
        if (style == 7) dark = topLeft;
        if (style == 8) dark = !topLeft;
        if (style == 5) dark = outerHalf ? topLeft : !topLeft;
        if (style == 6) dark = outerHalf ? !topLeft : topLeft;
        if (dark) {
            color = float4(color.rgb * 0.5, color.a);
        }
    }
    return color * cov;
}

float ditherOffset(float2 fragCoord) {
    return frac(sin(dot(fragCoord, float2(12.9898, 78.233))) * 43758.5453) - 0.5;
}

float waveCoverage(float2 local, float2 size, float amplitude, float wavelength, float thickness) {
    float k = 6.28318530718 / max(wavelength, 1e-4);
    float phase = k * local.x;
    float slope = amplitude * k * cos(phase);
    float fromCurve = local.y - (0.5 * size.y + amplitude * sin(phase));
    float across = abs(fromCurve) / sqrt(1.0 + slope * slope) - 0.5 * thickness;
    float along = abs(local.x - 0.5 * size.x) - 0.5 * size.x;
    return coverageOf(across) * coverageOf(along);
}

float4 shadeBox(float2 local, float2 size, float4 fill, float4 border, float borderWidth, float4 gradDS, float4 gradS23,
              float4 c0, float4 c1, float4 c2, float4 c3, float2 extra, float blur, float4 radiiIn, float2 fragCoord) {
    float2 halfSize = size * 0.5;
    float2 p = local - halfSize;
    float4 radii = cssScaledRadii(radiiIn, size);
    float mode = gradDS.x;

    if (mode > 12.5) {
        return fill * waveCoverage(local, size, gradDS.z, gradDS.w, gradS23.x);
    }

    if (mode > 11.5) {
        return styledBorder(p, halfSize, radii, gradS23, gradDS.z, c0, c1, c2, c3);
    }

    if (mode > 10.5) {
        float inside = coverageOf(sdRoundedBoxPerCorner(p, halfSize, radii));
        float spread = gradS23.x;
        float sigma = 0.5 * gradS23.y;
        float2 holeHalf = max(halfSize - float2(spread, spread), float2(0.0, 0.0));
        float4 holeRadii = max(radii - float4(spread, spread, spread, spread), float4(0.0, 0.0, 0.0, 0.0));
        float hole = 0.0;
        if (holeHalf.x > 0.0 && holeHalf.y > 0.0) {
            hole = (sigma > 0.25) ? blurredBox(p, gradDS.zw, holeHalf, sigma, holeRadii)
                                  : coverageOf(sdRoundedBoxPerCorner(p - gradDS.zw, holeHalf, holeRadii));
        }
        return fill * inside * (1.0 - hole);
    }

    if (mode > 9.5) {
        if (blur > 0.5) {
            return fill * blurredBox(p, float2(0.0, 0.0), halfSize, 0.5 * blur, radii);
        }
        return fill * coverageOf(sdRoundedBoxPerCorner(p, halfSize, radii));
    }

    float d = sdRoundedBoxPerCorner(p, halfSize, radii);
    float aa = max(fwidth(d), 1e-4);
    float fillMix = clamp(0.5 - d / aa, 0.0, 1.0);
    float4 fillColor = fill;
    if (mode > 0.5) {
        float4 g = gradientColor(p, mode, gradDS.y, gradDS.zw, extra, gradS23, c0, c1, c2, c3);
        fillColor = g + fill * (1.0 - g.a);
        float dither = ditherOffset(fragCoord);
        fillColor.rgb += float3(dither, dither, dither) / 255.0;
    }

    float4 color = fillColor;
    float bw = max(borderWidth, 0.0);
    if (bw > 0.0) {
        float borderMix = clamp(0.5 + (d + bw) / aa, 0.0, 1.0);
        color = border * borderMix + fillColor * (1.0 - borderMix * border.a);
    }
    color *= fillMix;
    return color;
}

float4 main(VSOut input) : SV_TARGET {
    float coverage = clipCoverage(input.vWorld);
    return shadeBox(input.vUV, input.vParams.zw, input.vFill, input.vBorder, input.vParams.y, input.vGradDS,
                    input.vGradS23, input.vGradC0, input.vGradC1, input.vGradC2, input.vGradC3,
                    input.vGradExtra, input.vBlur.x, input.vRadii, input.pos.xy) * coverage;
}
