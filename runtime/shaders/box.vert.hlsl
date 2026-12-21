cbuffer Globals : register(b0, space1) {
    float2 uViewport;
    float2 uOrigin;
};

struct VSIn {
    float2 corner: TEXCOORD0;
    float4 instRect: TEXCOORD1;
    float4 instFill: TEXCOORD2;
    float4 instBorder: TEXCOORD3;
    float4 instParams: TEXCOORD4;
    float4 instGradDirStops: TEXCOORD5;
    float4 instGradStops23: TEXCOORD6;
    float4 instGradColor0: TEXCOORD7;
    float4 instGradColor1: TEXCOORD8;
    float4 instGradColor2: TEXCOORD9;
    float4 instGradColor3: TEXCOORD10;
    float4 instTfm2x2: TEXCOORD11;
    float4 instTfmTrans: TEXCOORD12;
    float4 instBlur: TEXCOORD13;
    float4 instRadii: TEXCOORD14;
};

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

VSOut main(VSIn input) {
    VSOut o;
    float blur = max(input.instBlur.x, 0.0);
    float2 expand = float2(1.5 * blur, 1.5 * blur);

    float2 expWH = input.instRect.zw + 2.0 * expand;

    float2 localExp = input.corner * expWH;
    float2 local = localExp - expand;

    float2 pos = input.instRect.xy + local;
    float2 px = float2(input.instTfm2x2.x * pos.x + input.instTfm2x2.y * pos.y,
                       input.instTfm2x2.z * pos.x + input.instTfm2x2.w * pos.y) + input.instTfmTrans.xy;

    float2 ndc;
    ndc.x = ((px.x - uOrigin.x) / uViewport.x) * 2.0 - 1.0;
    ndc.y = 1.0 - ((px.y - uOrigin.y) / uViewport.y) * 2.0;
    o.pos = float4(ndc, 0.0, 1.0);

    o.vUV = local;
    o.vFill = input.instFill;
    o.vBorder = input.instBorder;
    o.vParams = float4(input.instParams.x, input.instParams.y,
                       input.instRect.z, input.instRect.w);
    o.vGradDS = float4(input.instParams.z, input.instParams.w,
                       input.instGradDirStops.x, input.instGradDirStops.y);
    o.vGradS23 = float4(input.instGradDirStops.z, input.instGradDirStops.w,
                        input.instGradStops23.x, input.instGradStops23.y);
    o.vGradC0 = input.instGradColor0;
    o.vGradC1 = input.instGradColor1;
    o.vGradC2 = input.instGradColor2;
    o.vGradC3 = input.instGradColor3;
    o.vBlur = float4(blur, 0.0, 0.0, 0.0);
    o.vRadii = input.instRadii;
    o.vWorld = px;
    o.vGradExtra = input.instGradStops23.zw;
    return o;
}
