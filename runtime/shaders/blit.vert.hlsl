cbuffer BlitRect : register(b0, space1) {
    float4 uRect;
};

struct VSIn {
    uint vid: SV_VertexID;
};

struct VSOut {
    float4 pos: SV_POSITION;
    float2 vUV: TEXCOORD0;
};

VSOut main(VSIn input) {
    VSOut o;
    float2 uv = float2((input.vid << 1) & 2, input.vid & 2);
    o.vUV = uRect.xy + uv * uRect.zw;
    o.pos = float4(uv * 2.0 - 1.0, 0.0, 1.0);
    o.pos.y = -o.pos.y;
    return o;
}
