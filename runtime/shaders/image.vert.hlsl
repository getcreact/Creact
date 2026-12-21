cbuffer Globals : register(b0, space1) {
    float2 uViewport;
    float2 uOrigin;
};

struct VSIn {
    float2 corner: TEXCOORD0;
    float4 instRect: TEXCOORD1;
    float4 instUV: TEXCOORD2;
    float4 instTint: TEXCOORD3;
    float4 instTfm2x2: TEXCOORD4;
    float4 instTfmTrans: TEXCOORD5;
};

struct VSOut {
    float4 pos: SV_POSITION;
    float2 vUV: TEXCOORD0;
    float4 vTint: TEXCOORD1;
    float2 vWorld: TEXCOORD2;
    float vPremultiplied: TEXCOORD3;
};

VSOut main(VSIn input) {
    VSOut o;
    float2 local = input.corner * input.instRect.zw;
    float2 pos = input.instRect.xy + local;
    float2 px = float2(input.instTfm2x2.x * pos.x + input.instTfm2x2.y * pos.y,
                       input.instTfm2x2.z * pos.x + input.instTfm2x2.w * pos.y) + input.instTfmTrans.xy;
    float2 ndc;
    ndc.x = ((px.x - uOrigin.x) / uViewport.x) * 2.0 - 1.0;
    ndc.y = 1.0 - ((px.y - uOrigin.y) / uViewport.y) * 2.0;
    o.pos = float4(ndc, 0.0, 1.0);
    o.vUV = input.instUV.xy + input.corner * input.instUV.zw;
    o.vTint = input.instTint;
    o.vWorld = px;
    o.vPremultiplied = input.instTfmTrans.z;
    return o;
}
