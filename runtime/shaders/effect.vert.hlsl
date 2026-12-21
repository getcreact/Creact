struct VSIn {
    uint vid: SV_VertexID;
};

struct VSOut {
    float4 pos: SV_POSITION;
};

VSOut main(VSIn input) {
    VSOut o;
    float2 uv = float2((input.vid << 1) & 2, input.vid & 2);
    o.pos = float4(uv * 2.0 - 1.0, 0.0, 1.0);
    return o;
}
