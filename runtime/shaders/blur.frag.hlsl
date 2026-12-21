Texture2D uSrc : register(t0, space2);
SamplerState uSamp : register(s0, space2);

cbuffer BlurParams : register(b0, space3) {
    float2 uTexel;
    float2 uDir;
    float  uStepPx;
    float  uPad0;
    float  uPad1;
    float  uPad2;
};

struct VSOut {
    float4 pos: SV_POSITION;
    float2 vUV: TEXCOORD0;
};

static const float kW0 = 0.122581;
static const float kW1 = 0.117215;
static const float kW2 = 0.102060;
static const float kW3 = 0.080840;
static const float kW4 = 0.058318;
static const float kW5 = 0.038380;
static const float kW6 = 0.022980;
static const float kW7 = 0.012529;
static const float kW8 = 0.006236;

float4 main(VSOut input) : SV_TARGET {
    float2 stepUV = uDir * uTexel * uStepPx;
    float4 acc = uSrc.Sample(uSamp, input.vUV) * kW0;
    acc += uSrc.Sample(uSamp, input.vUV + stepUV * 1.0) * kW1;
    acc += uSrc.Sample(uSamp, input.vUV - stepUV * 1.0) * kW1;
    acc += uSrc.Sample(uSamp, input.vUV + stepUV * 2.0) * kW2;
    acc += uSrc.Sample(uSamp, input.vUV - stepUV * 2.0) * kW2;
    acc += uSrc.Sample(uSamp, input.vUV + stepUV * 3.0) * kW3;
    acc += uSrc.Sample(uSamp, input.vUV - stepUV * 3.0) * kW3;
    acc += uSrc.Sample(uSamp, input.vUV + stepUV * 4.0) * kW4;
    acc += uSrc.Sample(uSamp, input.vUV - stepUV * 4.0) * kW4;
    acc += uSrc.Sample(uSamp, input.vUV + stepUV * 5.0) * kW5;
    acc += uSrc.Sample(uSamp, input.vUV - stepUV * 5.0) * kW5;
    acc += uSrc.Sample(uSamp, input.vUV + stepUV * 6.0) * kW6;
    acc += uSrc.Sample(uSamp, input.vUV - stepUV * 6.0) * kW6;
    acc += uSrc.Sample(uSamp, input.vUV + stepUV * 7.0) * kW7;
    acc += uSrc.Sample(uSamp, input.vUV - stepUV * 7.0) * kW7;
    acc += uSrc.Sample(uSamp, input.vUV + stepUV * 8.0) * kW8;
    acc += uSrc.Sample(uSamp, input.vUV - stepUV * 8.0) * kW8;
    return acc;
}
