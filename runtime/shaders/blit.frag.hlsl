Texture2D uSrc : register(t0, space2);
SamplerState uSamp : register(s0, space2);

struct VSOut {
    float4 pos: SV_POSITION;
    float2 vUV: TEXCOORD0;
};

float4 main(VSOut input) : SV_TARGET {
    return uSrc.Sample(uSamp, input.vUV);
}
