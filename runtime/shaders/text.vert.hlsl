cbuffer Globals : register(b0, space1) {
    float2 uViewport;
    float2 uOrigin;
};

struct VSIn {
    float2 corner: TEXCOORD0;
    float4 instRect: TEXCOORD1;
    float4 instUV: TEXCOORD2;
    float4 instColor: TEXCOORD3;
    float4 instBlur: TEXCOORD4;
    float4 instTfm2x2: TEXCOORD5;
    float4 instTfmTrans: TEXCOORD6;
};

struct VSOut {
    float4 pos: SV_POSITION;
    float2 vUV: TEXCOORD0;
    float4 vColor: TEXCOORD1;
    float4 vUVRect: TEXCOORD2;
    float4 vBlurStep: TEXCOORD3;
    float2 vWorld: TEXCOORD4;
};

VSOut main(VSIn input) {
    VSOut o;

    float blur = max(input.instBlur.x, 0.0);
    float expandPx = blur * 1.5;
    float2 expand = float2(expandPx, expandPx);

    float2 rectXY = input.instRect.xy - expand;
    float2 rectWH = input.instRect.zw + 2.0 * expand;

    float2 uvPerPx = float2(0.0, 0.0);
    if (input.instRect.z > 0.0 && input.instRect.w > 0.0) {
        uvPerPx = float2(input.instUV.z / input.instRect.z,
                         input.instUV.w / input.instRect.w);
    }
    float2 uvXY = input.instUV.xy - expand * uvPerPx;
    float2 uvWH = input.instUV.zw + 2.0 * expand * uvPerPx;

    float2 local = input.corner * rectWH;
    float2 pos = rectXY + local;
    float2 px = float2(input.instTfm2x2.x * pos.x + input.instTfm2x2.y * pos.y,
                       input.instTfm2x2.z * pos.x + input.instTfm2x2.w * pos.y) + input.instTfmTrans.xy;

    float2 ndc;
    ndc.x = ((px.x - uOrigin.x) / uViewport.x) * 2.0 - 1.0;
    ndc.y = 1.0 - ((px.y - uOrigin.y) / uViewport.y) * 2.0;
    o.pos = float4(ndc, 0.0, 1.0);
    o.vUV = uvXY + input.corner * uvWH;
    o.vColor = input.instColor;
    o.vUVRect = input.instUV;
    o.vBlurStep = float4(blur, uvPerPx.x, uvPerPx.y, input.instBlur.y);
    o.vWorld = px;
    return o;
}
