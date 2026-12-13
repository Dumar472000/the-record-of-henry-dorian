// Pass 1: Crisp Oblique Pixel-Art Sprite Batch Vertex Shader (480x270 integer pixel grid)
// Uses TEXCOORD0..3 per SDL_GPU D3D12 semantic convention.

cbuffer SpriteUniforms : register(b0, space1) {
    float4 uViewport; // xy = (480.0, 270.0), zw = unused
};

struct VSIn {
    float2 pos_px     : TEXCOORD0;
    float2 uv         : TEXCOORD1;
    float4 color      : TEXCOORD2;
    float  effect_tag : TEXCOORD3;
};

struct VSOut {
    float4 pos        : SV_Position;
    float2 uv         : TEXCOORD0;
    float4 color      : TEXCOORD1;
    float  effect_tag : TEXCOORD2;
};

VSOut main(VSIn input) {
    VSOut o;
    float2 ndc;
    ndc.x = (input.pos_px.x / uViewport.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (input.pos_px.y / uViewport.y) * 2.0;
    o.pos = float4(ndc, 0.0, 1.0);
    o.uv = input.uv;
    o.color = input.color;
    o.effect_tag = input.effect_tag;
    return o;
}
